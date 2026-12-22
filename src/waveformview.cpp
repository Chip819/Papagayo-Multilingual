#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QMenu>
#include <QtMath>

#include "waveformview.h"
#include <QGuiApplication>
#include "theme.h"
#include <QMessageBox>
#include <QCheckBox>
#include <QSettings>
#include <QCryptographicHash>
#include <QFileInfo>
#include <QDir>
#include <QToolTip>
#include <QApplication>
#include <climits>

#include "breakdowndialog.h"
#include "personaldictionary.h"

static const double	kDefaultFrameWidth = 8.0;	// pixels per frame at "100%" (the original zoom)
static const double	kMaxFrameWidth = 64.0;
static const int	kAmpRate = 200;				// waveform envelope resolution: values per second
static const int	kMarkerGrab = 5;			// pixels: how close to an In/Out marker a click must be
static const int	kTickMs = 15;				// playback cursor refresh
static const int	kEdgeZone = 24;				// pixels: dragging this close to the edge scrolls the view
static const int	kZoomMargin = 24;			// pixels left on each side by "zoom to selection"

WaveformView::WaveformView(QWidget *parent) :
	QWidget(parent)
{
	setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Minimum);
	setMouseTracking(true); // to show a resize cursor over the In/Out markers
	fHoverPhrase = NULL;
	fHoverWord = NULL;
	fHoverZone = -1;
	fViewFps = 24;

	fScrollArea = NULL;
	fDoc = NULL;
	fFrameWidth = kDefaultFrameWidth;
	fFitMode = false;
	fRulerTime = false;
	fDragging = false;
	fDoubleClick = false;
	fCurFrame = 0;
	fOldFrame = 0;
	fScrubFrame = 0;
	fScrubStart = -1;
	fAudioStopFrame = -1;
	fSegmentStart = -1;
	fSegmentEnd = -1;
	fRulerDrag = RulerNone;
	fRulerAnchor = 0;
	fRulerMoved = false;
	fState = Stopped;
	fUserPaused = false;
	fPlayFrame = -1;
	fPlayMs = 0;
	fLoop = false;
	fSpeed = 1.0;
	fPendingSeekMs = -1;
	fPendingTicks = 0;
	fPlayTimer = new QTimer(this);
	fPlayTimer->setInterval(kTickMs);
	connect(fPlayTimer, SIGNAL(timeout()), this, SLOT(onPlaybackTick()));
	fAutoScrollTimer = new QTimer(this);
	fAutoScrollTimer->setInterval(25);
	connect(fAutoScrollTimer, SIGNAL(timeout()), this, SLOT(onAutoScroll()));
	fLastDragModifiers = Qt::NoModifier;
	fSelectedPhrase = NULL;
	fSelectedWord = NULL;
	fSelectedPhoneme = NULL;
	CancelDrag(); // also initializes fDraggingEnd and the parent pointers
}

WaveformView::~WaveformView()
{
}

QSize WaveformView::sizeHint() const
{
	if (fDoc && !fAmp.isEmpty())
		return QSize(FrameToX(PG_MAX(1, fDoc->Duration())) + 1, 100);
	else if (fScrollArea) // empty view: fill the window, so the message is centered
		return QSize(fScrollArea->viewport()->width(), 100);
	else
		return QSize(400, 100);
}

void WaveformView::SetScrollArea(QScrollArea *scrollArea)
{
	fScrollArea = scrollArea;
	if (fScrollArea)
		fScrollArea->viewport()->installEventFilter(this); // to follow the window size in "whole waveform" mode
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Document and waveform

void WaveformView::SetDocument(LipsyncDoc *doc)
{
	if (fDoc && doc != fDoc)
		SaveView(); // remember the zoom and position for the next time this song is opened
	bool opening = (fDoc == NULL && doc);
	if (opening)
	{ // a newly opened document: the view saved last time, or the whole waveform
		fFrameWidth = kDefaultFrameWidth;
		fFitMode = true;
	}
	CancelDrag();
	fPlayTimer->stop();
	fState = Stopped;
	fUserPaused = false;
	fPlayFrame = -1;
	fPlayMs = 0;
	fRulerDrag = RulerNone;
	fDoc = doc;
	if (fDoc == NULL && fScrollArea)
	{ // empty view: back to the window size, scrolled to the start
		updateGeometry();
		resize(fScrollArea->viewport()->size());
		fScrollArea->horizontalScrollBar()->setValue(0);
	}
	if (fDoc)
		fViewFps = fDoc->Fps();
	ComputeAmplitudes();
	ApplySpeed();
	if (fFitMode)
		fFrameWidth = FitFrameWidth();

	updateGeometry();
	if (opening && fDoc && fScrollArea && !RestoreView())
	{ // never opened before: whole waveform, the view takes the width of the window
		SetFrameWidth(FitFrameWidth(), 0);
		fScrollArea->horizontalScrollBar()->setValue(0);
	}
	update();
	emit playStateChanged();
}

void WaveformView::ComputeAmplitudes()
{
	fAmp.clear();
	if (!fDoc || !fDoc->GetAudioExtractor())
		return;

	// RMS envelope at a fixed resolution; it is scaled to the zoom when painting
	AudioExtractor *extractor = fDoc->GetAudioExtractor();
	real duration = extractor->Duration();
	int count = PG_MAX(1, (int)qCeil(duration * kAmpRate));
	fAmp.resize(count);
	real maxAmp = 0.0f;
	for (int i = 0; i < count; i++)
	{
		fAmp[i] = extractor->GetRMSAmplitude((real)i / kAmpRate, 1.0f / kAmpRate);
		maxAmp = PG_MAX(maxAmp, fAmp[i]);
	}
	if (maxAmp > 0.0f)
	{ // normalize (a silent file stays flat instead of dividing by zero)
		real scale = 0.95f / maxAmp;
		for (int i = 0; i < count; i++)
			fAmp[i] *= scale;
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Zoom

int WaveformView::FrameToX(int32 frame) const
{
	return qRound(frame * fFrameWidth);
}

int32 WaveformView::XToFrame(int x) const
{
	return (int32)qFloor(x / fFrameWidth);
}

int WaveformView::RulerHeight() const
{
	return fontMetrics().height() + 4;
}

double WaveformView::FitFrameWidth() const
{
	if (!fDoc)
		return kDefaultFrameWidth;
	int available = fScrollArea ? fScrollArea->viewport()->width() : width();
	double w = (double)(available - 2) / (double)PG_MAX(1, fDoc->Duration());
	return qBound(0.01, w, kMaxFrameWidth);
}

// Changes the zoom while keeping the frame under anchorX (a position in the
// visible part of the view; -1 = its middle) at the same place on the screen.
void WaveformView::SetFrameWidth(double frameWidth, int anchorX)
{
	QScrollBar *bar = fScrollArea ? fScrollArea->horizontalScrollBar() : NULL;
	int scroll = bar ? bar->value() : 0;
	int visible = fScrollArea ? fScrollArea->viewport()->width() : width();
	if (anchorX < 0)
		anchorX = visible / 2;
	double anchorFrame = (scroll + anchorX) / fFrameWidth;

	fFrameWidth = frameWidth;
	updateGeometry();
	resize(sizeHint().width(), height());
	if (bar)
		bar->setValue(qRound(anchorFrame * fFrameWidth) - anchorX);
	update();
}

void WaveformView::onZoomIn()
{
	if (!fDoc)
		return;
	fFitMode = false;
	SetFrameWidth(qMin(fFrameWidth * 2.0, kMaxFrameWidth));
}

void WaveformView::onZoomOut()
{
	if (!fDoc)
		return;
	double w = fFrameWidth / 2.0;
	if (w <= FitFrameWidth())
		onZoomFit(); // zooming out stops at the whole waveform
	else
	{
		fFitMode = false;
		SetFrameWidth(w);
	}
}

void WaveformView::onAutoZoom()
{
	if (!fDoc)
		return;
	fFitMode = false;
	SetFrameWidth(kDefaultFrameWidth);
}

void WaveformView::onZoomFit()
{
	if (!fDoc)
		return;
	fFitMode = true;
	SetFrameWidth(FitFrameWidth(), 0);
	if (fScrollArea)
		fScrollArea->horizontalScrollBar()->setValue(0);
}

void WaveformView::onZoomSelection()
{
	if (!fDoc)
		return;
	int32 in = fDoc->fInFrame, out = fDoc->fOutFrame;
	if (in < 0 && out < 0)
		return; // no selection: nothing to zoom on (the button is greyed out)
	if (in < 0)
		in = 0;
	if (out < 0)
		out = LastFrame(); // only an In point: up to the end
	int32 frames = PG_MAX(1, out - in + 1);
	int visible = fScrollArea ? fScrollArea->viewport()->width() : width();
	double w = (double)(visible - 2 * kZoomMargin) / (double)frames;
	w = qBound(FitFrameWidth(), w, kMaxFrameWidth);
	fFitMode = false;
	SetFrameWidth(w, 0);
	if (fScrollArea)
		fScrollArea->horizontalScrollBar()->setValue(PG_MAX(0, FrameToX(in) - kZoomMargin));
	update();
}

void WaveformView::wheelEvent(QWheelEvent *event)
{
	if (fDoc && (event->modifiers() & Qt::ControlModifier))
	{ // Ctrl + mouse wheel: zoom around the mouse
		int anchor = qRound(event->position().x()) - (fScrollArea ? fScrollArea->horizontalScrollBar()->value() : 0);
		if (event->angleDelta().y() > 0)
		{
			fFitMode = false;
			SetFrameWidth(qMin(fFrameWidth * 1.5, kMaxFrameWidth), anchor);
		}
		else if (event->angleDelta().y() < 0)
		{
			double w = fFrameWidth / 1.5;
			if (w <= FitFrameWidth())
				onZoomFit();
			else
			{
				fFitMode = false;
				SetFrameWidth(w, anchor);
			}
		}
		event->accept();
		return;
	}
	// the wheel alone: the timeline moves to the right or to the left (the cursor stays
	// on its frame); a horizontal wheel or a touchpad does the same
	if (fScrollArea)
	{
		QScrollBar *bar = fScrollArea->horizontalScrollBar();
		int dy = event->angleDelta().y(), dx = event->angleDelta().x();
		int delta = qAbs(dx) > qAbs(dy) ? dx : dy;	// (120 = one notch)
		if (delta != 0)
		{
			int step = qMax(20, fScrollArea->viewport()->width() / 8);
			bar->setValue(bar->value() - delta * step / 120);
		}
		event->accept();
		return;
	}
	event->ignore();
}

bool WaveformView::eventFilter(QObject *watched, QEvent *event)
{
	if (fScrollArea && watched == fScrollArea->viewport() && event->type() == QEvent::Resize && fFitMode && fDoc)
		SetFrameWidth(FitFrameWidth(), 0);
	if (fScrollArea && watched == fScrollArea->viewport() && event->type() == QEvent::Resize && !fDoc)
	{
		updateGeometry();
		resize(fScrollArea->viewport()->size());
	}
	return QWidget::eventFilter(watched, event);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Playback

int32 WaveformView::LastFrame() const
{
	return fDoc ? PG_MAX(0, fDoc->Duration() - 1) : 0;
}

int32 WaveformView::RegionStart() const
{
	return (fDoc && fDoc->fInFrame >= 0) ? fDoc->fInFrame : 0;
}

int32 WaveformView::RegionEnd() const
{
	return (fDoc && fDoc->fOutFrame >= 0) ? fDoc->fOutFrame : LastFrame();
}

static qint64 FrameToMs(int32 frame, int32 fps)
{
	return (qint64)qRound64((double)frame * 1000.0 / (double)fps);
}

void WaveformView::ApplySpeed()
{
	QMediaPlayer *player = fDoc ? fDoc->GetAudioPlayer() : NULL;
	if (!player)
		return;
	player->setPlaybackRate(fSpeed);
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
	// keep the normal pitch when slowed down (Qt 6.10+, where the platform allows it)
	if (player->pitchCompensationAvailability() == QMediaPlayer::PitchCompensationAvailability::Available)
		player->setPitchCompensation(true);
#endif
}

void WaveformView::StartAt(int32 frame)
{
	QMediaPlayer *player = fDoc ? fDoc->GetAudioPlayer() : NULL;
	if (!player)
		return;
	fAudioStopFrame = -1;
	fPastOut = false;
	fSegmentEnd = -1; // normal playback (PlaySegment sets it again)
	fStillCursor = false;
	ApplySpeed();
	fPlayMs = FrameToMs(frame, fDoc->Fps());
	SeekPlayer(fPlayMs);
	player->play();
	fState = Playing;
	fUserPaused = false;
	SetPlayFrame(frame, true);
	fPlayTimer->start();
	emit playStateChanged();
}

void WaveformView::SeekPlayer(qint64 ms)
{
	QMediaPlayer *player = fDoc ? fDoc->GetAudioPlayer() : NULL;
	if (!player)
		return;
	player->setPosition(ms);
	fPendingSeekMs = ms;
	fPendingTicks = 60; // give up after ~1 second
}

void WaveformView::Play()
{
	if (!fDoc || fState == Playing)
		return;
	// the cursor placed after the In/Out selection: play from it to the end of the sound
	// (as before the selection: playback starts at the cursor), unless looping the selection
	bool afterSelection = fState == Paused && fPlayFrame >= 0 && fDoc->fOutFrame >= 0
						  && fPlayFrame > RegionEnd() && !fLoop;
	if (fState == Paused && fPlayFrame >= 0 && (fPlayFrame < RegionEnd() || afterSelection))
	{ // resume exactly where it was paused
		QMediaPlayer *player = fDoc->GetAudioPlayer();
		if (!player)
			return;
		ApplySpeed();
		SeekPlayer(fPlayMs);
		player->play();
		fState = Playing;
		fUserPaused = false;
		// paused while an arrow key played one frame: go on as normal playback; a double-clicked
		// phrase or word goes on to its end (and Stop still brings the cursor back to its start)
		if (fStillCursor)
			fSegmentEnd = -1;
		fStillCursor = false;
		fPastOut = afterSelection;
		fPlayTimer->start();
		emit playStateChanged();
		update();
		return;
	}
	StartAt(RegionStart());
}

void WaveformView::Pause()
{
	if (!fDoc || fState != Playing)
		return;
	QMediaPlayer *player = fDoc->GetAudioPlayer();
	if (player)
	{
		player->pause();
		fPlayMs = player->position();
	}
	fPlayTimer->stop();
	fState = Paused;
	fUserPaused = true; // paused with the Pause button: pressing it again resumes
	emit playStateChanged();
	update();
}

void WaveformView::Stop()
{
	if (!fDoc)
		return;
	fPastOut = false;
	if (fState == Playing)
	{
		QMediaPlayer *player = fDoc->GetAudioPlayer();
		if (player)
		{
			player->pause(); // (stop() would also move the player back to the start)
			fPlayMs = player->position();
		}
	}
	fPlayTimer->stop();
	fState = Stopped;
	fUserPaused = false;
	if (fSegmentEnd >= 0)
	{ // stopping a double-clicked phrase or word: the cursor goes back to its start
		fPlayMs = FrameToMs(fSegmentStart, fDoc->Fps());
		SetPlayFrame(fSegmentStart, true);
	}
	fSegmentEnd = -1;
	fStillCursor = false;
	emit playStateChanged();
	update();
}

// double-click on a phrase, word or phoneme: plays just that part, as normal
// playback (the cursor moves, Pause / Stop / space bar work), then stops at its end
void WaveformView::PlaySegment(int32 startFrame, int32 endFrame)
{
	if (!fDoc || !fDoc->GetAudioPlayer())
		return;
	fSegmentStart = qBound(0, startFrame, LastFrame());
	StartAt(fSegmentStart);
	fSegmentEnd = qBound(fSegmentStart, endFrame, LastFrame());
}

// Left / Right arrows: the cursor moves by a frame (Shift: by a second), and the sound
// of that frame is heard (pressing quickly plays the song frame by frame)
void WaveformView::StepFrames(int32 frames)
{
	if (!fDoc || !fDoc->GetAudioPlayer())
		return;
	bool inStep = fState == Playing && fSegmentEnd >= 0;	// (the sound of a previous step)
	if (fState == Playing && !inStep)
		Pause();
	int32 from = inStep ? fSegmentStart : PG_MAX(0, fPlayFrame);
	int32 frame = qBound(0, from + frames, LastFrame());
	PlaySegment(frame, frame);	// just the sound of that frame (it stops past it)
	fStillCursor = true;		// while it is heard, the cursor stays on that frame
}

void WaveformView::TogglePlay()
{
	// the space bar works like the Pause button: it pauses, and starts again where
	// the cursor stopped (or from a clicked place, or from the In point when stopped)
	if (fState == Playing)
		Pause();
	else
		Play();
}

void WaveformView::GoToStart()
{
	if (!fDoc)
		return;
	if (fState == Playing)
	{
		StartAt(0);
		return;
	}
	fPlayMs = 0;
	SetPlayFrame(0, true);
	fState = Paused; // Play continues from here
	fUserPaused = false;
	emit playStateChanged();
}

void WaveformView::GoToEnd()
{
	if (!fDoc)
		return;
	if (fState == Playing)
		Stop();
	fPlayMs = FrameToMs(LastFrame(), fDoc->Fps());
	SetPlayFrame(LastFrame(), true);
	fState = Paused;
	fUserPaused = false;
	emit playStateChanged();
}

void WaveformView::GoToIn()
{
	if (!fDoc || fDoc->fInFrame < 0)
		return;
	if (fState == Playing)
	{
		StartAt(fDoc->fInFrame);
		return;
	}
	fPlayMs = FrameToMs(fDoc->fInFrame, fDoc->Fps());
	SetPlayFrame(fDoc->fInFrame, true);
	fState = Paused; // Play continues from here
	fUserPaused = false;
	emit playStateChanged();
}

void WaveformView::GoToOut()
{
	if (!fDoc || fDoc->fOutFrame < 0)
		return;
	if (fState == Playing)
		Stop();
	fPlayMs = FrameToMs(fDoc->fOutFrame, fDoc->Fps());
	SetPlayFrame(fDoc->fOutFrame, true);
	fState = Paused;
	fUserPaused = false;
	emit playStateChanged();
}

void WaveformView::SetLoop(bool loop)
{
	fLoop = loop;
}

// The Loop button switched on: with an In/Out selection, the selection is played right
// away (from In), unless it is already playing inside it. Without a selection the
// button is only switched on.
void WaveformView::PlaySelectionLoop()
{
	if (!fDoc || !fDoc->GetAudioPlayer() || (fDoc->fInFrame < 0 && fDoc->fOutFrame < 0))
		return;
	if (fState == Playing && fSegmentEnd < 0 && fPlayFrame >= RegionStart() && fPlayFrame < RegionEnd())
		return;
	if (fState == Playing)
		Stop();
	StartAt(RegionStart());
}

void WaveformView::SetSpeed(double speed)
{
	fSpeed = qBound(0.1, speed, 4.0);
	ApplySpeed();
}

void WaveformView::onPlaybackTick()
{
	QMediaPlayer *player = fDoc ? fDoc->GetAudioPlayer() : NULL;
	if (!player || fState != Playing)
	{
		fPlayTimer->stop();
		return;
	}

	int32 fps = fDoc->Fps();
	qint64 ms = player->position();

	if (fPendingSeekMs >= 0)
	{ // after a jump the player may still report its old position, or may have
	  // ignored the jump if the audio was still loading: ask again until it is done
		if (qAbs(ms - fPendingSeekMs) > 150 && fPendingTicks-- > 0)
		{
			if (fPendingTicks % 4 == 0)
				player->setPosition(fPendingSeekMs);
			return;
		}
		fPendingSeekMs = -1;
	}
	int32 frame = (int32)qFloor((double)ms * fps / 1000.0);
	bool segment = (fSegmentEnd >= 0);
	int32 end = segment ? fSegmentEnd : (fPastOut ? LastFrame() : RegionEnd());
	bool endOfAudio = (player->mediaStatus() == QMediaPlayer::EndOfMedia);
	bool atEnd = (frame > end) || endOfAudio; // past the Out point, or the end of the audio

	if (atEnd)
	{
		int32 start = RegionStart();
		if (fLoop && !segment)
		{ // loop: back to the In point
			fPlayMs = FrameToMs(start, fps);
			SeekPlayer(fPlayMs);
			if (!fDoc->IsPlaying())
				player->play();
			SetPlayFrame(start, true);
			return;
		}
		player->pause();
		int32 rest = segment ? fSegmentStart : end; // after a double-click: back to the start of the phrase or word
		fPlayMs = FrameToMs(rest, fps);
		SetPlayFrame(rest, true);
		fPlayTimer->stop();
		fState = Stopped;
		fUserPaused = false;
		fSegmentEnd = -1;
		fPastOut = false;
		fStillCursor = false;	// (the next playback moves the cursor again)
		emit playStateChanged();
		return;
	}

	fPlayMs = ms;
	// (the cursor stays only while the sound of a frame is heard: arrows)
	if (frame != fPlayFrame && !(fStillCursor && fSegmentEnd >= 0))
		SetPlayFrame(frame, true);
}

void WaveformView::SetPlayFrame(int32 frame, bool scrollToIt)
{
	fPlayFrame = frame;
	emit frameChanged(frame);

	if (scrollToIt && fScrollArea)
	{ // keep the cursor visible
		QScrollBar *bar = fScrollArea->horizontalScrollBar();
		int x = FrameToX(frame);
		int visible = fScrollArea->viewport()->width();
		if (x - bar->value() > visible - 4)
			bar->setValue(x - visible / 6);
		else if (x < bar->value())
			bar->setValue(PG_MAX(0, x - visible / 6));
	}
	update();
}

// Position reports of the player: used for scrubbing with the mouse and for
// playing a phrase/word with a double-click (normal playback uses the timer).
void WaveformView::positionChanged(qint64 milliseconds)
{
	if (!fDoc || fState == Playing)
		return;

	real f = ((real)milliseconds / 1000.0f) * fDoc->Fps();
	int32 frame = PG_FLOOR(f);
	if (frame == fCurFrame)
		return;

	if (fAudioStopFrame >= 0)
	{
		if (frame > fAudioStopFrame)
		{
			if (fDoc->GetAudioPlayer())
				fDoc->GetAudioPlayer()->pause();
			fAudioStopFrame = -1;
		}
		else
		{
			fCurFrame = frame;
			emit(frameChanged(fCurFrame));
		}
		update();
	}
	else if (fDragging)
	{
		if (frame > fCurFrame + 1)
		{
			if (fDoc->GetAudioPlayer())
				fDoc->GetAudioPlayer()->pause();
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Timeline (ruler): In/Out points

void WaveformView::SetPlayRegion(int32 inFrame, int32 outFrame)
{
	if (!fDoc)
		return;
	int32 last = LastFrame();
	if (inFrame >= 0)
		inFrame = qBound(0, inFrame, last);
	if (outFrame >= 0)
		outFrame = qBound(0, outFrame, last);
	if (inFrame >= 0 && outFrame >= 0 && outFrame < inFrame)
		outFrame = -1;
	if (inFrame == fDoc->fInFrame && outFrame == fDoc->fOutFrame)
		return;
	fDoc->fInFrame = inFrame;
	fDoc->fOutFrame = outFrame;
	emit playRegionChanged();
	update();
}

void WaveformView::ClearPlayRegion()
{
	RegionEditBegin();
	SetPlayRegion(-1, -1);
	RegionEditEnd(tr("Clear Selection"));
}

void WaveformView::RegionEditBegin()
{
	if (fDoc && fRegionBefore.isEmpty())
		fRegionBefore = fDoc->SaveState();
}

void WaveformView::RegionEditEnd(const QString &actionName)
{
	if (fRegionBefore.isEmpty())
		return;
	QString before = fRegionBefore;
	fRegionBefore.clear();
	emit documentEdited(before, actionName); // (nothing is recorded if nothing changed)
}

void WaveformView::RulerPress(QMouseEvent *event, int32 frame)
{
	RegionEditBegin(); // one undo step for the whole click / drag (recorded on release)
	int x = event->pos().x();
	int inX = (fDoc->fInFrame >= 0) ? FrameToX(fDoc->fInFrame) : -1000;
	int outX = (fDoc->fOutFrame >= 0) ? FrameToX(fDoc->fOutFrame + 1) : -1000;

	fRulerMoved = false;
	if (qAbs(x - outX) <= kMarkerGrab && (qAbs(x - outX) < qAbs(x - inX) || x > inX))
		fRulerDrag = RulerOut;				// drag the Out marker
	else if (qAbs(x - inX) <= kMarkerGrab)
		fRulerDrag = RulerIn;				// drag the In marker
	else if (event->modifiers() & Qt::ShiftModifier)
	{ // Shift+click: set the Out point
		SetPlayRegion(fDoc->fInFrame, frame);
		fRulerDrag = RulerOut;
	}
	else if (fDoc->fInFrame >= 0 && fDoc->fOutFrame >= 0)
	{ // a selection is in place (In and Out): a click does not undo it by mistake. Its markers can
	  // be dragged; right-click → Clear Selection to start again.
		fRulerDrag = RulerIgnored; // (the release ends it, nothing recorded)
		QToolTip::showText(mapToGlobal(event->pos()),
						   tr("The selection is set: drag its In or Out marker, or right-click → Clear Selection."), this);
	}
	else if (fDoc->fInFrame >= 0 && frame > fDoc->fInFrame)
	{ // only an In point: a click to its right places the Out point there
		SetPlayRegion(fDoc->fInFrame, frame);
		fRulerDrag = RulerOut;
	}
	else
	{ // click: In point (the selection goes to the end; an Out point after it is kept); click and
	  // drag: new region
		fRulerDrag = RulerNewRegion;
		fRulerAnchor = frame;
		SetPlayRegion(frame, (fDoc->fOutFrame > frame) ? fDoc->fOutFrame : -1);
	}
}

void WaveformView::RulerContextMenu(QMouseEvent *event, int32 frame)
{
	QMenu menu(this);
	QAction *setIn = menu.addAction(tr("Set In Point Here"));
	QAction *setOut = menu.addAction(tr("Set Out Point Here"));
	menu.addSeparator();
	QAction *removeIn = menu.addAction(tr("Remove In Point"));
	QAction *removeOut = menu.addAction(tr("Remove Out Point"));
	QAction *clear = menu.addAction(tr("Clear Selection"));
	setOut->setEnabled(fDoc->fInFrame < 0 || frame >= fDoc->fInFrame);
	removeIn->setEnabled(fDoc->fInFrame >= 0);
	removeOut->setEnabled(fDoc->fOutFrame >= 0);
	clear->setEnabled(fDoc->fInFrame >= 0 || fDoc->fOutFrame >= 0);

	QAction *chosen = menu.exec(mapToGlobal(event->pos()));
	RegionEditBegin();
	if (chosen == setIn)
		SetPlayRegion(frame, (fDoc->fOutFrame >= frame) ? fDoc->fOutFrame : -1);
	else if (chosen == setOut)
		SetPlayRegion(fDoc->fInFrame, frame);
	else if (chosen == removeIn)
		SetPlayRegion(-1, fDoc->fOutFrame);
	else if (chosen == removeOut)
		SetPlayRegion(fDoc->fInFrame, -1);
	else if (chosen == clear)
		SetPlayRegion(-1, -1);
	RegionEditEnd(chosen ? chosen->text() : QString());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Auto-scroll while dragging

void WaveformView::UpdateAutoScroll(const QPoint &pos, Qt::KeyboardModifiers modifiers)
{
	fLastDragPos = pos;
	fLastDragModifiers = modifiers;
	if (!fScrollArea)
		return;
	int x = pos.x() - fScrollArea->horizontalScrollBar()->value(); // position in the visible part
	int visible = fScrollArea->viewport()->width();
	if (x < kEdgeZone || x > visible - kEdgeZone)
	{
		if (!fAutoScrollTimer->isActive())
			fAutoScrollTimer->start();
	}
	else
		fAutoScrollTimer->stop();
}

void WaveformView::StopAutoScroll()
{
	fAutoScrollTimer->stop();
}

void WaveformView::onAutoScroll()
{
	if (!fScrollArea || (!fDragging && fRulerDrag == RulerNone))
	{
		StopAutoScroll();
		return;
	}
	QScrollBar *bar = fScrollArea->horizontalScrollBar();
	int x = fLastDragPos.x() - bar->value();
	int visible = fScrollArea->viewport()->width();
	// faster the further the mouse is into the edge zone (or beyond the window)
	int speed = 0;
	if (x < kEdgeZone)
		speed = -qMin(80, 2 + (kEdgeZone - x) / 2);
	else if (x > visible - kEdgeZone)
		speed = qMin(80, 2 + (x - (visible - kEdgeZone)) / 2);
	int old = bar->value();
	bar->setValue(old + speed);
	int moved = bar->value() - old;
	if (moved == 0)
	{ // already at the start or the end
		StopAutoScroll();
		return;
	}
	// the mouse stays still on the screen, so it is now over another frame: continue the drag there
	QPoint pos = fLastDragPos + QPoint(moved, 0);
	QMouseEvent move(QEvent::MouseMove, pos, mapToGlobal(pos), Qt::NoButton, Qt::LeftButton, fLastDragModifiers);
	mouseMoveEvent(&move);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Mouse

void WaveformView::mousePressEvent(QMouseEvent *event)
{
	int32	mouseY = event->pos().y();
	int32	frame = XToFrame(event->pos().x());

	if (fDoc && mouseY < RulerHeight())
	{ // the timeline at the top: In/Out points
		frame = qBound(0, frame, LastFrame());
		if (event->button() == Qt::RightButton)
			RulerContextMenu(event, frame);
		else if (event->button() == Qt::LeftButton)
			RulerPress(event, frame);
		return;
	}

	// working in the waveform interrupts normal playback (the cursor stays)
	if (fState == Playing)
		Stop();

	if (fDoc)
		fUndoBefore = fDoc->SaveState(); // for undo

	fScrubFrame = -1;
	fCurFrame = -1;
	fOldFrame = frame;
	fDragging = false;
	fDraggingEnd = -1;
	fSelectedPhrase = fParentPhrase = NULL;
	fSelectedWord = fParentWord = NULL;
	fSelectedPhoneme = NULL;
	fFollowIn = fFollowOut = false;

	if (fDoc && fDoc->GetAudioPlayer())
	{
		fDragging = true;

		if (fDoc->fCurrentVoice)
		{ // test to see if the user clicked on a phrase, word, or phoneme
			// first, find the phrase that was clicked on
			for (int32 i = 0; i < fDoc->fCurrentVoice->fPhrases.size(); i++)
			{
				if (frame >= fDoc->fCurrentVoice->fPhrases[i]->fStartFrame && frame <= fDoc->fCurrentVoice->fPhrases[i]->fEndFrame)
				{
					fSelectedPhrase = fDoc->fCurrentVoice->fPhrases[i];
					break;
				}
			}
			// next, find the word that was clicked on
			if (fSelectedPhrase)
			{
				for (int32 i = 0; i < fSelectedPhrase->fWords.size(); i++)
				{
					if (frame >= fSelectedPhrase->fWords[i]->fStartFrame && frame <= fSelectedPhrase->fWords[i]->fEndFrame)
					{
						fSelectedWord = fSelectedPhrase->fWords[i];
						break;
					}
				}
			}
			// finally, find the phoneme that was clicked on
			if (fSelectedWord)
			{
				for (int32 i = 0; i < fSelectedWord->fPhonemes.size(); i++)
				{
					if (frame == fSelectedWord->fPhonemes[i]->fFrame)
					{
						fSelectedPhoneme = fSelectedWord->fPhonemes[i];
						break;
					}
				}
			}

			fParentPhrase = fSelectedPhrase;
			fParentWord = fSelectedWord;
			fWordMouthsAtPress.clear(); // (where its mouths were: a stretched word keeps them there)
			fWordEndAtPress = fSelectedWord ? fSelectedWord->fEndFrame : 0;
			fPhraseStartAtPress = fParentPhrase ? fParentPhrase->fStartFrame : 0;
			fPhraseEndAtPress = fParentPhrase ? fParentPhrase->fEndFrame : 0;
			fPhraseAtPress.clear(); // (a phrase stretched by an edge works from where its words were)
			if (fSelectedPhrase)
				fPhraseAtPress = LipsyncVoice::Snapshot(fSelectedPhrase);
			fSnapLine = -1;
			if (fSelectedWord)
				for (LipsyncPhoneme *p : fSelectedWord->fPhonemes)
					fWordMouthsAtPress << p->fFrame;

			// now, test if the click was within the vertical range of one of these objects
			if (fSelectedPhrase && mouseY >= fSelectedPhrase->fTop && mouseY <= fSelectedPhrase->fBottom)
			{
				fSelectedWord = NULL;
				fSelectedPhoneme = NULL;
				fDraggingEnd = GrabZone(fSelectedPhrase->fStartFrame, fSelectedPhrase->fEndFrame, frame); // beginning, end or middle
			}
			else if (fSelectedWord && mouseY >= fSelectedWord->fTop && mouseY <= fSelectedWord->fBottom)
			{
				fSelectedPhrase = NULL;
				fSelectedPhoneme = NULL;
				fDraggingEnd = GrabZone(fSelectedWord->fStartFrame, fSelectedWord->fEndFrame, frame); // beginning, end or middle
				// a word of two frames (or less) has no middle: its upper half moves it
				if (fSelectedWord->fEndFrame - fSelectedWord->fStartFrame + 1 <= 2
						&& InMoveBand(mouseY, fSelectedWord->fTop, fSelectedWord->fBottom))
					fDraggingEnd = 2;
			}
			else if (fSelectedPhoneme && mouseY >= fSelectedPhoneme->fTop && mouseY <= fSelectedPhoneme->fBottom)
			{
				fSelectedPhrase = NULL;
				fSelectedWord = NULL;
				fDraggingEnd = 0;
			}
			else
			{
				fSelectedPhrase = fParentPhrase = NULL;
				fSelectedWord = fParentWord = NULL;
				fSelectedPhoneme = NULL;
			}

			// a locked phrase: nothing in it moves (a click there just places the cursor);
			// a double-click still plays it, a right-click still gives its menu
			if (fParentPhrase && fParentPhrase->fLocked && (fSelectedPhrase || fSelectedWord || fSelectedPhoneme)
					&& event->button() == Qt::LeftButton && !fDoubleClick)
			{
				QToolTip::showText(mapToGlobal(event->pos()), tr("This phrase is locked (right-click on it to unlock it)."), this);
				fSelectedPhrase = fParentPhrase = NULL;
				fSelectedWord = fParentWord = NULL;
				fSelectedPhoneme = NULL;
				fDraggingEnd = -1;
			}
			// the In/Out selection sits exactly on the edge being stretched: it will follow it
			if (fDoc && event->button() == Qt::LeftButton && (fSelectedPhrase || fSelectedWord))
			{
				// (the first or last word of a phrase takes its phrase along: the selection of the phrase follows)
				fFollowPhrase = fSelectedWord && fParentPhrase
								&& ((fDraggingEnd == 0 && fParentPhrase->fWords.first() == fSelectedWord)
									|| (fDraggingEnd == 1 && fParentPhrase->fWords.last() == fSelectedWord));
				LipsyncPhrase *box = fSelectedPhrase ? fSelectedPhrase : (fFollowPhrase ? fParentPhrase : NULL);
				int32 start = box ? box->fStartFrame : fSelectedWord->fStartFrame;
				int32 end = box ? box->fEndFrame : fSelectedWord->fEndFrame;
				bool onIn = fDoc->fInFrame >= 0 && (fDoc->fInFrame == start
													|| (fFollowPhrase && fDoc->fInFrame == fSelectedWord->fStartFrame));
				bool onOut = fDoc->fOutFrame >= 0 && (fDoc->fOutFrame == end
													  || (fFollowPhrase && fDoc->fOutFrame == fSelectedWord->fEndFrame));
				fFollowIn = fDraggingEnd == 0 && onIn;
				fFollowOut = fDraggingEnd == 1 && onOut;
				if (fDraggingEnd == 2 && onIn && onOut) // the selection is exactly the box moved: it moves with it
					fFollowIn = fFollowOut = true;
			}
			if ((fSelectedPhrase || fSelectedWord) && fDraggingEnd == 2 && event->button() == Qt::LeftButton)
				setCursor(Qt::ClosedHandCursor); // moving the whole phrase or word
			if ((fSelectedPhrase || fSelectedWord) && fDraggingEnd >= 0 && event->button() == Qt::LeftButton)
				update(); // (its guide lines show right away, before the mouse moves)
			if (fSelectedPhrase == NULL && fSelectedWord == NULL && fSelectedPhoneme == NULL)
			{
				// a click in the waveform: the cursor will stay where it was clicked,
				// even after dragging to listen elsewhere
				if (event->button() == Qt::LeftButton && !fDoubleClick)
					fScrubStart = qBound(0, frame, LastFrame());
				mouseMoveEvent(event);
			}
			if (event->button() == Qt::RightButton && (fSelectedWord || fSelectedPhrase))
			{
				fDragging = false; // (a right-click edits the word, or opens the menu of the phrase)
			}
			else if (fDoubleClick)
			{ // double-click: play this phrase, word or phoneme
				// (played by the normal transport: Pause, Stop and the space bar work during it)
				fAudioStopFrame = -1;
				if (fSelectedPhrase)
					PlaySegment(fSelectedPhrase->fStartFrame, fSelectedPhrase->fEndFrame);
				else if (fSelectedWord)
					PlaySegment(fSelectedWord->fStartFrame, fSelectedWord->fEndFrame);
				else if (fSelectedPhoneme)
					PlaySegment(fSelectedPhoneme->fFrame, fSelectedPhoneme->fFrame + 1);
				fDragging = false;
				fDraggingEnd = -1;
				fSelectedPhrase = NULL;
				fSelectedWord = NULL;
				fSelectedPhoneme = NULL;
			}
		}
	}
}

// is there a phrase, word or mouth box of the current voice at this point of the waveform?
bool WaveformView::OnBox(const QPoint &pos) const
{
	if (!fDoc || !fDoc->fCurrentVoice)
		return false;
	int32 frame = XToFrame(pos.x());
	for (LipsyncPhrase *phrase : fDoc->fCurrentVoice->fPhrases)
	{
		if (frame < phrase->fStartFrame || frame > phrase->fEndFrame)
			continue;
		if (pos.y() >= phrase->fTop && pos.y() <= phrase->fBottom)
			return true;
		for (LipsyncWord *word : phrase->fWords)
		{
			if (frame < word->fStartFrame || frame > word->fEndFrame)
				continue;
			if (pos.y() >= word->fTop && pos.y() <= word->fBottom)
				return true;
			for (LipsyncPhoneme *phoneme : word->fPhonemes)
				if (phoneme->fFrame == frame && pos.y() >= phoneme->fTop && pos.y() <= phoneme->fBottom)
					return true;
		}
	}
	return false;
}

void WaveformView::mouseDoubleClickEvent(QMouseEvent *event)
{
	// a double-click inside the In/Out selection (in the ruler, or in the waveform away from the
	// boxes, which keep their own double-click: play) zooms on the selection
	if (fDoc && event->button() == Qt::LeftButton && (fDoc->fInFrame >= 0 || fDoc->fOutFrame >= 0)
			&& (event->pos().y() < RulerHeight() || !OnBox(event->pos())))
	{
		int32 frame = XToFrame(event->pos().x());
		int32 in = qMax(0, fDoc->fInFrame), out = (fDoc->fOutFrame >= 0) ? fDoc->fOutFrame : LastFrame();
		if (frame >= in && frame <= out)
		{
			fRulerDrag = RulerIgnored; // (the release that follows does nothing more)
			onZoomSelection();
			return;
		}
	}
	fDoubleClick = true;
	mousePressEvent(event);
	fDoubleClick = false;
}

// The magnet: an edge line (the start of a frame) close to In, Out or the play cursor, within
// a few pixels, goes onto it. Alt held: no magnet for this drag. fSnapLine shows where it stuck.
// The magnet for the In and Out markers: they stick to the start or the end of a phrase
// (of the current voice) within a few pixels of the mouse.
int32 WaveformView::SnapToPhrases(int32 line, int mouseX)
{
	if (!fMagnet || !fDoc || !fDoc->fCurrentVoice || fNoMagnet)
		return line;
	const int kReach = 8; // pixels
	int best = kReach + 1;
	int32 result = line;
	for (LipsyncPhrase *p : fDoc->fCurrentVoice->fPhrases)
		for (int32 t : {p->fStartFrame, p->fEndFrame + 1})
		{
			int d = qMin(qAbs(FrameToX(t) - mouseX), qAbs(FrameToX(t) - FrameToX(line)));
			if (d < best)
			{
				best = d;
				result = t;
			}
		}
	if (best <= kReach)
		fSnapLine = result;
	return result;
}

int32 WaveformView::Snap(int32 line, bool byMouse)
{
	if (!fMagnet || !fDoc || fNoMagnet)
		return line;
	const int kReach = 8; // pixels
	QList<int32> targets;
	if (fDoc->fInFrame >= 0 && !fFollowIn)
		targets << fDoc->fInFrame;
	if (fDoc->fOutFrame >= 0 && !fFollowOut)
		targets << fDoc->fOutFrame + 1;
	if (fPlayFrame >= 0)
		targets << fPlayFrame;
	int best = kReach + 1;
	int32 result = line;
	for (int32 t : targets)
	{
		int d = qAbs(FrameToX(t) - FrameToX(line));
		if (byMouse) // (zoomed in, a frame is wider than the reach: the mouse near the line counts)
			d = qMin(d, qAbs(FrameToX(t) - fMouseX));
		if (d < best)
		{
			best = d;
			result = t;
		}
	}
	if (result != line || best == 0)
		fSnapLine = result;
	return result;
}

void WaveformView::mouseMoveEvent(QMouseEvent *event)
{
	if (!fDoc)
		return;

	int32 frame = XToFrame(event->pos().x());

	if ((fRulerDrag != RulerNone && fRulerDrag != RulerIgnored) || (fDragging && (event->buttons() & Qt::LeftButton)))
		UpdateAutoScroll(event->pos(), event->modifiers());

	// timeline: dragging In/Out
	if (fRulerDrag != RulerNone)
	{
		frame = qBound(0, frame, LastFrame());
		if (fRulerDrag == RulerNewRegion)
		{
			if (frame != fRulerAnchor || fRulerMoved)
			{
				fRulerMoved = true;
				SetPlayRegion(qMin(frame, fRulerAnchor), qMax(frame, fRulerAnchor));
			}
		}
		else
		{ // the markers sit on frame edges (In: left edge of its frame, Out: right
		  // edge of its frame), so they snap to the edge nearest to the mouse
			int32 edge = qBound(0, (int32)qRound(event->pos().x() / fFrameWidth), LastFrame() + 1);
			// magnet: In and Out stick to the edges of the phrases
			fSnapLine = -1;
			fNoMagnet = event->modifiers() & Qt::AltModifier;
			edge = SnapToPhrases(edge, event->pos().x());
			if (fRulerDrag == RulerIn)
			{
				int32 limit = (fDoc->fOutFrame >= 0) ? fDoc->fOutFrame : LastFrame();
				SetPlayRegion(qMin(edge, limit), fDoc->fOutFrame);
			}
			else if (fRulerDrag == RulerOut)
			{
				int32 limit = (fDoc->fInFrame >= 0) ? fDoc->fInFrame : 0;
				SetPlayRegion(fDoc->fInFrame, qMax(edge - 1, limit));
			}
		}
		return;
	}

	if (!fDragging)
	{ // just hovering: show a resize cursor over the In/Out markers
		bool overMarker = false;
		if (event->pos().y() < RulerHeight())
		{
			int x = event->pos().x();
			overMarker = (fDoc->fInFrame >= 0 && qAbs(x - FrameToX(fDoc->fInFrame)) <= kMarkerGrab) ||
						 (fDoc->fOutFrame >= 0 && qAbs(x - FrameToX(fDoc->fOutFrame + 1)) <= kMarkerGrab);
		}
		if (overMarker)
		{
			ClearHover();
			setCursor(Qt::SizeHorCursor);
		}
		else
			UpdateHover(event->pos()); // phrase or word under the mouse (and its cursor)
		return;
	}

	bool	needUpdate = false;

	fSnapLine = -1;
	fNoMagnet = event->modifiers() & Qt::AltModifier; // Alt: no magnet for this move
	fMouseX = event->pos().x();
	// a block moved: its start or its end may stick to In, Out or the cursor (magnet)
	auto snapDelta = [this](int32 start, int32 end, int32 delta) {
		int32 a = Snap(start + delta) - (start + delta);
		int32 keepLine = fSnapLine;
		int32 b = Snap(end + 1 + delta) - (end + 1 + delta);
		if (a != 0 && (b == 0 || qAbs(a) <= qAbs(b)))
		{
			fSnapLine = keepLine;
			return a;
		}
		return b;
	};
	bool push = event->modifiers() & Qt::ControlModifier; // Ctrl: a phrase can shrink further, pushing its words

	if (fSelectedPhrase)
	{
		if (fDraggingEnd == 0)
		{
			int32 to = Snap(frame, true);
			if (to != fSelectedPhrase->fStartFrame || push)
			{
				fDoc->fDirty = true;
				// only the first word stretches with the phrase (with Ctrl, pushing the next ones)
				fDoc->fCurrentVoice->StretchPhraseEdge(fSelectedPhrase, 0, to, fPhraseAtPress, push, fDoc->Duration());
				needUpdate = true;
			}
		}
		else if (fDraggingEnd == 1)
		{
			int32 to = Snap(frame + 1, true) - 1;
			if (to != fSelectedPhrase->fEndFrame || push)
			{
				fDoc->fDirty = true;
				// only the last word stretches with the phrase (with Ctrl, pushing the ones before)
				fDoc->fCurrentVoice->StretchPhraseEdge(fSelectedPhrase, 1, to, fPhraseAtPress, push, fDoc->Duration());
				needUpdate = true;
			}
		}
		else if (fDraggingEnd == 2)
		{
			int32 delta = frame - fOldFrame;
			int32 stick = snapDelta(fSelectedPhrase->fStartFrame, fSelectedPhrase->fEndFrame, delta);
			if (delta + stick != 0)
			{
				// move the whole phrase as a block (it stops against its neighbours)
				int32 oldStart = fSelectedPhrase->fStartFrame;
				fDoc->fCurrentVoice->MovePhrase(fSelectedPhrase, delta + stick, fDoc->Duration());
				int32 moved = fSelectedPhrase->fStartFrame - oldStart;
				if (moved != 0)
				{
					fDoc->fDirty = true;
					// (the grab point follows the mouse, not the magnet)
					fOldFrame += (moved == delta + stick) ? delta : moved;
					needUpdate = true;
				}
			}
		}
	}
	else if (fSelectedWord)
	{
		if (fDraggingEnd == 0)
		{
			frame = Snap(frame, true);
			if (frame != fSelectedWord->fStartFrame)
			{
				fDoc->fDirty = true;
				fSelectedWord->fStartFrame = frame;
				// keep at least one frame per phoneme, otherwise they all pile up
				int32 minLength = fSelectedWord->MinLength();
				if (fSelectedWord->fStartFrame > fSelectedWord->fEndFrame - minLength + 1)
					fSelectedWord->fStartFrame = fSelectedWord->fEndFrame - minLength + 1;
				// the mouths stay where they are: only the first one follows the start
				bool first = fParentPhrase->fWords.first() == fSelectedWord;
				if (first)
				{ // (it may go out as far as the phrase before)
					QList<LipsyncPhrase *> &all = fDoc->fCurrentVoice->fPhrases;
					int id = all.indexOf(fParentPhrase);
					fParentPhrase->fStartFrame = (id > 0) ? all[id - 1]->fEndFrame + 1 : 0;
				}
				fParentPhrase->StretchWord(fSelectedWord, 0, fWordMouthsAtPress, fWordEndAtPress);
				if (first) // the phrase follows its first word (shrunk or stretched)
					fParentPhrase->fStartFrame = fSelectedWord->fStartFrame;
				needUpdate = true;
			}
		}
		else if (fDraggingEnd == 1)
		{
			frame = Snap(frame + 1, true) - 1;
			if (frame != fSelectedWord->fEndFrame)
			{
				fDoc->fDirty = true;
				fSelectedWord->fEndFrame = frame;
				int32 minLength = fSelectedWord->MinLength();
				if (fSelectedWord->fEndFrame < fSelectedWord->fStartFrame + minLength - 1)
					fSelectedWord->fEndFrame = fSelectedWord->fStartFrame + minLength - 1;
				// the last mouth follows the end; the others stay where they are (pushed if needed)
				bool last = fParentPhrase->fWords.last() == fSelectedWord;
				if (last)
				{ // (it may go out as far as the phrase after, or the end of the sound)
					QList<LipsyncPhrase *> &all = fDoc->fCurrentVoice->fPhrases;
					int id = all.indexOf(fParentPhrase);
					fParentPhrase->fEndFrame = (id < all.size() - 1) ? all[id + 1]->fStartFrame - 1
																	 : PG_MAX(fDoc->Duration(), fPhraseEndAtPress);
				}
				fParentPhrase->StretchWord(fSelectedWord, 1, fWordMouthsAtPress, fWordEndAtPress);
				if (last) // the phrase follows its last word (shrunk or stretched)
					fParentPhrase->fEndFrame = fSelectedWord->fEndFrame;
				needUpdate = true;
			}
		}
		else if (fDraggingEnd == 2)
		{
			int32 delta = frame - fOldFrame;
			int32 stick = snapDelta(fSelectedWord->fStartFrame, fSelectedWord->fEndFrame, delta);
			if (delta + stick != 0)
			{
				// move the whole word as a block (it stops against its neighbours)
				int32 oldStart = fSelectedWord->fStartFrame;
				fParentPhrase->MoveWord(fSelectedWord, delta + stick);
				int32 moved = fSelectedWord->fStartFrame - oldStart;
				if (moved != 0)
				{
					fDoc->fDirty = true;
					fOldFrame += (moved == delta + stick) ? delta : moved;
					needUpdate = true;
				}
			}
		}
	}
	else if (fSelectedPhoneme)
	{
		if (fDraggingEnd == 0)
		{
			frame = Snap(frame, true);
			if (frame != fSelectedPhoneme->fFrame)
			{
				fDoc->fDirty = true;
				fSelectedPhoneme->fFrame = frame;
				fParentWord->RepositionPhoneme(fSelectedPhoneme);
				needUpdate = true;
			}
		}
	}

	// the In/Out selection that was exactly on the stretched edge follows it
	if (needUpdate && (fFollowIn || fFollowOut) && (fSelectedPhrase || fSelectedWord))
	{
		// (a first or last word dragged: its phrase now starts or ends with it)
		int32 start = fSelectedPhrase ? fSelectedPhrase->fStartFrame : fSelectedWord->fStartFrame;
		int32 end = fSelectedPhrase ? fSelectedPhrase->fEndFrame : fSelectedWord->fEndFrame;
		if (fFollowIn && fFollowOut) // (moved: Out first if it goes right, so that In never passes it)
			SetPlayRegion(-1, -1);
		SetPlayRegion(fFollowIn ? start : fDoc->fInFrame, fFollowOut ? end : fDoc->fOutFrame);
	}

	// when moving a block, fOldFrame follows the block (updated above), so that
	// the grab point stays under the mouse even after hitting a neighbour
	if (fDraggingEnd != 2)
		fOldFrame = frame;

	// moving or stretching a phrase, a word or a mouth: the cursor stays where it is (a mark to
	// place the box against), and no sound. Dragging in the waveform itself: hear under the mouse.
	if (fSelectedPhrase || fSelectedWord || fSelectedPhoneme)
	{
		if (needUpdate)
			update();
		return;
	}
	QMediaPlayer *audioPlayer = fDoc->GetAudioPlayer();
	if (frame != fScrubFrame && audioPlayer)
	{ // scrubbing: hear the frame under the mouse
		fScrubFrame = frame;
		fCurFrame = fScrubFrame;
		audioPlayer->setPosition(FrameToMs(PG_MAX(0, fScrubFrame), fDoc->Fps()));
		audioPlayer->play();
		emit(frameChanged(fScrubFrame));
		needUpdate = true;
	}
	if (needUpdate)
		update();
}

void WaveformView::mouseReleaseEvent(QMouseEvent *event)
{
	StopAutoScroll();
	if (fRulerDrag != RulerNone)
	{ // end of a timeline click/drag
		fRulerDrag = RulerNone;
		fSnapLine = -1;
		update();
		RegionEditEnd(tr("Set In/Out Points"));
		return;
	}

	QString actionName = tr("Adjust Timing");
	// a phrase was moved or resized with the left button: its words and phonemes moved with it
	// (moved as a whole: stretching by one end only stretches its first or last word, no question)
	bool phraseDragged = (fSelectedPhrase != NULL && fDraggingEnd == 2 && event->button() == Qt::LeftButton && !fDoubleClick);
	if (fDoc && fDoc->GetAudioPlayer() && fAudioStopFrame < 0 && fState != Playing)
		fDoc->GetAudioPlayer()->pause();
	if (fScrubStart >= 0 && fDoc && event->button() == Qt::LeftButton)
	{ // click (and drag) in the waveform: the cursor goes to the clicked place, and Play starts from there
		fPlayMs = FrameToMs(fScrubStart, fDoc->Fps());
		SetPlayFrame(fScrubStart, false);
		fState = Paused;
		fUserPaused = false;
		emit playStateChanged();
	}
	fScrubStart = -1;
	if (event->button() == Qt::RightButton && ((fSelectedPhrase && !fSelectedWord)
			|| (fSelectedWord && fParentPhrase && fParentPhrase->fLocked)))
	{ // the menu of a phrase: padlock (a word of a locked phrase cannot be edited: the menu of its phrase)
		LipsyncPhrase *phrase = fSelectedWord ? fParentPhrase : fSelectedPhrase;
		fSelectedWord = fParentWord = NULL;
		fSelectedPhoneme = NULL;
		fSelectedPhrase = fParentPhrase = NULL;
		fDragging = false;
		fDraggingEnd = -1;
		fUndoBefore.clear();
		ShowPhraseMenu(phrase, mapToGlobal(event->pos()));
		return;
	}
	if (event->button() == Qt::RightButton && fSelectedWord)
	{
		// manually enter the pronunciation for this word
		actionName = tr("Edit Pronunciation");
		QString language = fDoc->fCurrentVoice ? fDoc->fCurrentVoice->fLanguage : QString("EN");
		int32 wordIndex = fParentPhrase ? fParentPhrase->fWords.indexOf(fSelectedWord) : -1;
		QString nextWord = (fParentPhrase && wordIndex >= 0 && wordIndex + 1 < fParentPhrase->fWords.size())
						   ? fParentPhrase->fWords[wordIndex + 1]->fText : QString();
		BreakdownDialog *dlog = new BreakdownDialog(fSelectedWord, language, this, nextWord);
		if (dlog->exec() == QDialog::Accepted)
		{
			fDoc->fDirty = true;
			QString oldText = fSelectedWord->fText, newText = dlog->WordText();
			if (newText != oldText && fParentPhrase && fDoc->fCurrentVoice &&
					fDoc->fCurrentVoice->RenameWord(fParentPhrase, wordIndex, newText))
			{ // the word was corrected: also in the green phrase and in the spoken text
				actionName = tr("Edit Word");
				// the word before may link with it (French liaison): redo it, unless it was set by hand
				if (wordIndex > 0)
				{
					LipsyncWord *prev = fParentPhrase->fWords[wordIndex - 1];
					QStringList prevNow;
					for (int i = 0; i < prev->fPhonemes.size(); i++)
						prevNow << prev->fPhonemes[i]->fText;
					QStringList before = LipsyncPhrase::AutoMouths(prev->fText, oldText, language);
					QStringList after = LipsyncPhrase::AutoMouths(prev->fText, newText, language);
					if (prevNow == before && after != before)
					{
						while (!prev->fPhonemes.isEmpty())
							delete prev->fPhonemes.takeFirst();
						for (int i = 0; i < after.size(); i++)
						{
							LipsyncPhoneme *ph = new LipsyncPhoneme;
							ph->fText = after.at(i);
							prev->fPhonemes << ph;
						}
						fParentPhrase->RepositionWord(prev);
					}
				}
			}
			while (!fSelectedWord->fPhonemes.isEmpty())
				delete fSelectedWord->fPhonemes.takeFirst();
			QStringList phList = dlog->PhonemeString().split(' ', Qt::SkipEmptyParts);
			for (int i = 0; i < phList.size(); i++)
			{
				QString phStr = phList.at(i);
				if (phStr.isEmpty())
					continue;
				LipsyncPhoneme *phoneme = new LipsyncPhoneme;
				phoneme->fText = phStr;
				fSelectedWord->fPhonemes << phoneme;
			}
			if (fParentPhrase)
				fParentPhrase->RepositionWord(fSelectedWord);
			fSelectedWord->fAutoGuessed = false; // checked by hand
			fSelectedWord->fEdited = false;
			if (dlog->Remember())
			{ // personal dictionary: for all projects, and every occurrence of the word in this one
				actionName = tr("Edit Pronunciation (all \"%1\")").arg(PersonalDictionary::Key(fSelectedWord->fText));
				if (PersonalDictionary::Set(language, fSelectedWord->fText, phList))
					fDoc->ApplyPersonalWord(language, fSelectedWord->fText);
				else
					QMessageBox::warning(this, tr("Papagayo"), tr("Could not save the personal dictionary:\n%1")
										 .arg(QDir::toNativeSeparators(PersonalDictionary::FilePath())));
			}
			update();
		}
		delete dlog;
	}
	// a word placed by the automatic synchronization without being heard: once moved by hand,
	// it is checked
	if (fSelectedWord && fDragging && event->button() == Qt::LeftButton && fSelectedWord->fAutoGuessed
			&& fDoc && fDoc->SaveState() != fUndoBefore)
		fSelectedWord->fAutoGuessed = false;
	// a word changed in the spoken text: once one of its mouths is moved by hand, it is checked
	if (fSelectedPhoneme && fDragging && event->button() == Qt::LeftButton && fDoc && fDoc->SaveState() != fUndoBefore)
	{
		LipsyncWord *owner = fParentWord;
		if (!owner && fDoc->fCurrentVoice)
			for (LipsyncPhrase *p : fDoc->fCurrentVoice->fPhrases)
				for (LipsyncWord *w : p->fWords)
					if (w->fPhonemes.contains(fSelectedPhoneme))
						owner = w;
		if (owner)
			owner->fEdited = false;
	}
	fScrubFrame = -1;
	fCurFrame = -1;
	fDragging = false;
	fDraggingEnd = -1;
	fSelectedPhrase = NULL;
	fSelectedWord = NULL;
	fSelectedPhoneme = NULL;
	emit(frameChanged(fPlayFrame >= 0 ? fPlayFrame : 0)); // the mouth goes back to the cursor
	unsetCursor();
	UpdateHover(event->pos()); // the box may have moved away from the mouse
	update();

	// moving a phrase also moves all its words and phonemes: ask first (unless turned off)
	if (phraseDragged && fDoc && !fUndoBefore.isEmpty() && AskBeforeMovingPhrase() && fDoc->SaveState() != fUndoBefore)
	{
		QMessageBox box(QMessageBox::Question, tr("Papagayo"),
						tr("Moving or resizing this phrase also moves its words and phonemes.\n\nDo you agree?"),
						QMessageBox::Yes | QMessageBox::No, this);
		box.setDefaultButton(QMessageBox::Yes);
		QCheckBox *dontAsk = new QCheckBox(tr("Don't ask again (Edit menu: Ask Before Moving a Phrase)"), &box);
		box.setCheckBox(dontAsk);
		int answer = box.exec();
		if (dontAsk->isChecked())
			SetAskBeforeMovingPhrase(false);
		if (answer != QMessageBox::Yes)
		{ // No: put the phrase, its words and its phonemes back where they were
			QString before = fUndoBefore;
			CancelDrag(); // forget the pointers to the phrases about to be replaced
			fDoc->RestoreState(before);
			unsetCursor();
			update();
			return;
		}
	}

	// let the main window record the change for undo (it ignores "no change")
	if (fDoc && !fUndoBefore.isEmpty())
	{
		QString before = fUndoBefore;
		fUndoBefore.clear();
		emit documentEdited(before, actionName);
	}
}

void WaveformView::CancelDrag()
{
	// called before the document content is replaced (undo/redo): forget any
	// pointer to phrases, words or phonemes that are about to be deleted
	fDragging = false;
	fDraggingEnd = -1;
	fScrubStart = -1;
	fSelectedPhrase = fParentPhrase = NULL;
	fSelectedWord = fParentWord = NULL;
	fSelectedPhoneme = NULL;
	fUndoBefore.clear();
	fRegionBefore.clear();
	ClearHover();
	if (fAutoScrollTimer)
		fAutoScrollTimer->stop();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Painting

void WaveformView::paintEvent(QPaintEvent *event)
{
	QPainter	dc(this);

	int32		clientWidth = width();
	int32		clientHeight = height();

	if (fDoc == NULL)
	{
		// centered in the part of the view that is actually visible (the view
		// can still be wider than the window after a long sound was closed)
		QRect area = rect();
		if (fScrollArea)
			area = QRect(-x(), -y(), fScrollArea->viewport()->width(), fScrollArea->viewport()->height()).intersected(rect());
		QFont font = dc.font();
		font.setPointSizeF(font.pointSizeF() > 0 ? font.pointSizeF() * 1.5 : 14.0);
		font.setWeight(QFont::DemiBold);
		dc.setFont(font);
		dc.setPen(Theme::Pick(QColor(45, 45, 45), QColor(215, 215, 215)));
		dc.drawText(area, Qt::AlignCenter | Qt::TextWordWrap, tr("Drop a WAV, AIFF or MP3 audio file here"));
		return;
	}

	// the colors of the light interface, and of the dark one (View > Theme)
	bool		dark = Theme::IsDark();
	QColor		textCol = dark ? QColor(225, 225, 225) : QColor(64, 64, 64);
	QColor		rulerCol = dark ? QColor(52, 54, 58) : QColor(236, 236, 236);
	QColor		sampleFillCol = dark ? QColor(46, 96, 146) : QColor(162, 205, 242);
	QColor		sampleOutlineCol = dark ? QColor(105, 168, 230) : QColor(30, 121, 198);
	QColor		regionTintCol = dark ? QColor(80, 140, 205, 55) : QColor(162, 205, 242, 70);
	QColor		markerCol = dark ? QColor(105, 168, 230) : QColor(30, 121, 198);
	QColor		playForeCol(209, 102, 121, 128);
	QColor		playOutlineCol = dark ? QColor(255, 120, 120) : QColor(128, 0, 0);
	QColor		frameCol = dark ? QColor(66, 66, 70) : QColor(192, 192, 192);
	QColor		phraseFillCol = dark ? QColor(58, 90, 36) : QColor(205, 242, 162);
	QColor		phraseOutlineCol = dark ? QColor(130, 195, 60) : QColor(121, 198, 30);
	QColor		lockedFillCol = dark ? QColor(112, 40, 40) : QColor(245, 172, 172);	// a locked phrase: red
	QColor		lockedOutlineCol = dark ? QColor(235, 95, 95) : QColor(205, 45, 45);
	QColor		wordFillCol = dark ? QColor(106, 72, 34) : QColor(242, 205, 162);
	QColor		wordOutlineCol = dark ? QColor(215, 145, 65) : QColor(198, 121, 30);
	QColor		wordMissingFillCol = dark ? QColor(135, 42, 42) : QColor(255, 127, 127);
	QColor		wordMissingOutlineCol = dark ? QColor(255, 90, 90) : QColor(255, 0, 0);
	QColor		phonemeFillCol = dark ? QColor(96, 56, 80) : QColor(231, 185, 210);
	QColor		phonemeOutlineCol = dark ? QColor(195, 135, 170) : QColor(173, 114, 146);
	QColor		tickCol = dark ? QColor(110, 110, 115) : QColor(150, 150, 150);
	QColor		lockCol = dark ? QColor(225, 225, 225) : QColor(70, 70, 70);
	QColor		guideCol = dark ? QColor(120, 205, 120) : QColor(30, 100, 30);

	int32		fps = fDoc->Fps();
	int32		textHeight = dc.fontMetrics().height() + 4;
	int32		topBorder = textHeight; // the timeline
	int32		waveHeight = clientHeight - topBorder;
	int32		centerY = topBorder + waveHeight / 2;
	int32		duration = PG_MAX(1, fDoc->Duration());
	int32		endX = FrameToX(duration);

	// only the visible part is painted (long songs at a high zoom are wide)
	int			left = PG_MAX(0, event->rect().left() - 2);
	int			right = qMin(clientWidth, event->rect().right() + 2);
	int32		firstFrame = PG_MAX(0, XToFrame(left) - 1);
	int32		lastFrame = qMin(duration, XToFrame(right) + 1);

	// ---------- timeline background and In/Out region ----------
	dc.fillRect(QRect(left, 0, right - left + 1, topBorder), rulerCol);
	int inX = -1, outX = -1;
	if (fDoc->fInFrame >= 0)
		inX = FrameToX(fDoc->fInFrame);
	if (fDoc->fOutFrame >= 0)
		outX = FrameToX(fDoc->fOutFrame + 1);
	if (inX >= 0 || outX >= 0)
	{
		int x0 = (inX >= 0) ? inX : 0;
		int x1 = (outX >= 0) ? outX : endX;
		if (inX >= 0 && outX < 0)
			x1 = endX; // only an In point: the region goes to the end
		dc.fillRect(QRect(x0, 0, x1 - x0, topBorder), sampleFillCol);
		dc.fillRect(QRect(x0, topBorder, x1 - x0, waveHeight), regionTintCol);
	}

	// ---------- frame grid and labels ----------
	// label every 'step' frames, with at least ~50 pixels between labels
	static const int multiples[] = { 1, 2, 5, 10 };
	static const int seconds[] = { 1, 2, 5, 10, 15, 30, 60, 120, 300, 600, 1800, 3600 };
	int32 step = 0;
	for (int i = 0; i < 4 && step == 0; i++)
		if (multiples[i] * fFrameWidth >= 50.0 && multiples[i] < fps)
			step = multiples[i];
	for (int i = 0; i < 12 && step == 0; i++)
		if (seconds[i] * fps * fFrameWidth >= 50.0)
			step = seconds[i] * fps;
	if (step == 0)
		step = 3600 * fps;
	// in minutes:seconds, the labels fall on round times: 0.1, 0.2, 0.25 or 0.5 s (when that is a
	// whole number of frames), else whole seconds
	int decimals = 0;
	if (fRulerTime)
	{
		static const int parts[] = { 100, 200, 250, 500 }; // milliseconds
		int32 timeStep = 0;
		for (int i = 0; i < 4 && timeStep == 0; i++)
			if ((parts[i] * fps) % 1000 == 0 && parts[i] * fps / 1000 * fFrameWidth >= 50.0)
			{
				timeStep = parts[i] * fps / 1000;
				decimals = (parts[i] % 100 == 0) ? 1 : 2;
			}
		for (int i = 0; i < 12 && timeStep == 0; i++)
			if (seconds[i] * fps * fFrameWidth >= 50.0)
				timeStep = seconds[i] * fps;
		step = timeStep ? timeStep : 3600 * fps;
	}

	for (int32 frame = firstFrame; frame <= lastFrame; frame++)
	{
		int x = FrameToX(frame);
		// (numbers: frames counted from 1, like in Moho; times: where the frame starts)
		bool labeled = fRulerTime ? (frame % step) == 0 : ((frame + 1) % step) == 0;
		if (fFrameWidth > 3.0 || labeled)
		{
			dc.setPen(frameCol);
			dc.drawLine(x, topBorder, x, clientHeight);
		}
		if (labeled)
		{ // frames are numbered from 1, like in Moho
			dc.setPen(tickCol);
			dc.drawLine(x, topBorder / 2, x, topBorder);
			dc.setPen(textCol);
			dc.drawText(x + 2, textHeight - 4, fRulerTime ? TimeLabel(frame, fps, decimals) : QString::number(frame + 1));
		}
	}
	dc.setPen(frameCol);
	dc.drawLine(left, topBorder - 1, right, topBorder - 1);

	// ---------- waveform ----------
	if (!fAmp.isEmpty())
	{
		double pixelsPerSecond = fFrameWidth * fps;
		QPolygon topLine, bottomLine;
		dc.setPen(sampleFillCol);
		for (int x = left; x <= right && x < endX; x++)
		{
			int b0 = (int)qFloor((double)x / pixelsPerSecond * kAmpRate);
			int b1 = PG_MAX(b0, (int)qCeil((double)(x + 1) / pixelsPerSecond * kAmpRate) - 1);
			b0 = qBound(0, b0, fAmp.size() - 1);
			b1 = qBound(0, b1, fAmp.size() - 1);
			real amp = 0.0f;
			for (int b = b0; b <= b1; b++)
				amp = PG_MAX(amp, fAmp[b]);
			int half = qRound(amp * waveHeight) / 2;
			dc.drawLine(x, centerY - half, x, centerY + half);
			topLine << QPoint(x, centerY - half);
			bottomLine << QPoint(x, centerY + half);
		}
		dc.setPen(sampleOutlineCol);
		dc.drawPolyline(topLine);
		dc.drawPolyline(bottomLine);
	}

	// ---------- phrases, words and phonemes ----------
	if (fDoc->fCurrentVoice)
	{
		int rowTop = topBorder + 4;
		for (int32 p = 0; p < fDoc->fCurrentVoice->fPhrases.size(); p++)
		{
			LipsyncPhrase *phrase = fDoc->fCurrentVoice->fPhrases[p];
			QRect r(FrameToX(phrase->fStartFrame), rowTop,
					PG_MAX(1, FrameToX(phrase->fEndFrame + 1) - FrameToX(phrase->fStartFrame)), textHeight);
			phrase->fTop = r.top();
			phrase->fBottom = r.bottom();
			if (r.right() >= left && r.left() <= right)
			{
				// green; red while the phrase is locked
				QColor fill = phrase->fLocked ? lockedFillCol : phraseFillCol;
				dc.fillRect(r, fill);
				int32 zone = (fDragging && fSelectedPhrase == phrase) ? fDraggingEnd
						   : (!fDragging && fHoverPhrase == phrase) ? fHoverZone : -1;
				if (zone >= 0) // the part that a click grabs (or is dragging)
					dc.fillRect(ZoneRect(r, phrase->fStartFrame, phrase->fEndFrame, zone), fill.darker(135));
				dc.setPen(phrase->fLocked ? lockedOutlineCol : phraseOutlineCol);
				dc.drawRect(r);
				dc.setClipRect(r);
				dc.setPen(textCol);
				QRect t = r.marginsRemoved(QMargins(2, 2, 2, 2));
				int lockSpace = phrase->fLocked ? 16 : 0;
				if (lockSpace)
					dc.setClipRect(r.adjusted(0, 0, -lockSpace, 0));
				dc.drawText(QPoint(t.left(), t.bottom() - 2), phrase->fText);
				dc.setClipping(false);
				if (phrase->fLocked)
				{ // a padlock at the right end of the phrase
					dc.save();
					dc.setRenderHint(QPainter::Antialiasing);
					int h = qMin(r.height() - 4, 14);
					int bw = qMax(8, h * 2 / 3), bh = h / 2 + 1;
					int x = r.right() - bw - 3, y = r.top() + (r.height() - h) / 2;
					if (r.width() >= bw + 4)
					{
						dc.setPen(QPen(lockCol, 1.6));
						dc.setBrush(Qt::NoBrush);
						dc.drawArc(QRectF(x + bw * 0.2, y, bw * 0.6, h - bh + 3), 0, 180 * 16); // the shackle
						dc.drawLine(QPointF(x + bw * 0.2, y + (h - bh + 3) / 2.0), QPointF(x + bw * 0.2, y + h - bh));
						dc.drawLine(QPointF(x + bw * 0.8, y + (h - bh + 3) / 2.0), QPointF(x + bw * 0.8, y + h - bh));
						dc.setPen(Qt::NoPen);
						dc.setBrush(lockCol);
						dc.drawRoundedRect(QRectF(x, y + h - bh, bw, bh), 1.5, 1.5); // the body
					}
					dc.restore();
				}
			}

			for (int32 w = 0; w < phrase->fWords.size(); w++)
			{
				LipsyncWord *word = phrase->fWords[w];
				QRect wr(FrameToX(word->fStartFrame), rowTop + 4 + textHeight,
						 PG_MAX(1, FrameToX(word->fEndFrame + 1) - FrameToX(word->fStartFrame)), textHeight);
				if (w & 1)
					wr.translate(0, textHeight - textHeight / 4);
				word->fTop = wr.top();
				word->fBottom = wr.bottom();
				if (wr.right() >= left && wr.left() <= right)
				{
					QColor fill = (word->fPhonemes.size() == 0) ? wordMissingFillCol : wordFillCol;
					dc.fillRect(wr, fill);
					int32 zone = (fDragging && fSelectedWord == word) ? fDraggingEnd
							   : (!fDragging && fHoverWord == word) ? fHoverZone : -1;
					if (zone >= 0)
						dc.fillRect(ZoneRect(wr, word->fStartFrame, word->fEndFrame, zone), fill.darker(135));
					dc.setPen((word->fPhonemes.size() == 0) ? wordMissingOutlineCol : wordOutlineCol);
					dc.drawRect(wr);
					if (word->fAutoGuessed || word->fEdited)
					{ // automatic synchronization did not hear this word, or it was changed in the
					  // spoken text (new mouths): to be checked
						dc.setPen(QPen(QColor(200, 30, 30), 2));
						dc.drawRect(wr.adjusted(1, 1, -1, -1));
					}
					dc.setClipRect(wr);
					dc.setPen(textCol);
					QRect t = wr.marginsRemoved(QMargins(2, 2, 2, 2));
					dc.drawText(QPoint(t.left(), t.bottom() - 2), word->fText);
					dc.setClipping(false);
				}

				for (int32 i = 0; i < word->fPhonemes.size(); i++)
				{
					LipsyncPhoneme *phoneme = word->fPhonemes[i];
					QRect pr(FrameToX(phoneme->fFrame), clientHeight - 4 - textHeight,
							 PG_MAX(1, FrameToX(phoneme->fFrame + 1) - FrameToX(phoneme->fFrame)), textHeight);
					if (i & 1)
						pr.translate(0, -(textHeight - textHeight / 4));
					phoneme->fTop = pr.top();
					phoneme->fBottom = pr.bottom();
					if (pr.right() < left || pr.left() > right)
						continue;
					dc.fillRect(pr, phonemeFillCol);
					dc.setPen(phonemeOutlineCol);
					dc.drawRect(pr);
					dc.setPen(textCol);
					QRect t = pr.marginsRemoved(QMargins(2, 2, 2, 2));
					dc.drawText(QPoint(t.left(), t.bottom() - 2), phoneme->fText);
				}
			}
		}
	}

	// ---------- In / Out markers ----------
	int flag = PG_MAX(6, topBorder / 2);
	if (inX >= 0)
	{ // In: line + flag pointing right
		dc.setPen(QPen(markerCol, 2));
		dc.drawLine(inX, 0, inX, clientHeight);
		QPolygon tri;
		tri << QPoint(inX, 0) << QPoint(inX + flag, topBorder / 2) << QPoint(inX, topBorder);
		dc.setPen(markerCol);
		dc.setBrush(markerCol);
		dc.drawPolygon(tri);
		dc.setBrush(Qt::NoBrush);
	}
	if (outX >= 0)
	{ // Out: line + flag pointing left
		dc.setPen(QPen(markerCol, 2));
		dc.drawLine(outX, 0, outX, clientHeight);
		QPolygon tri;
		tri << QPoint(outX, 0) << QPoint(outX - flag, topBorder / 2) << QPoint(outX, topBorder);
		dc.setPen(markerCol);
		dc.setBrush(markerCol);
		dc.drawPolygon(tri);
		dc.setBrush(Qt::NoBrush);
	}

	// ---------- guides of a phrase being moved or stretched ----------
	// (from the moment the left button holds it: a thin dark green line at each end, from the box
	// down to 7/8 of the height, above the mouths; they follow the box)
	if (fDragging && fSelectedPhrase && fDraggingEnd >= 0)
	{
		int bottom = clientHeight * 7 / 8;
		int top = fSelectedPhrase->fBottom + 1;
		if (bottom > top)
		{
			dc.setPen(QPen(guideCol, 1));
			int x0 = FrameToX(fSelectedPhrase->fStartFrame), x1 = FrameToX(fSelectedPhrase->fEndFrame + 1) - 1;
			dc.drawLine(x0, top, x0, bottom);
			dc.drawLine(x1, top, x1, bottom);
		}
	}

	// ---------- guides of a word being moved or stretched ----------
	// (the same, in the orange of the word boxes, and longer: from the word down to
	// just above the mouths, so they can be lined up with the phonemes)
	if (fDragging && fSelectedWord && !fSelectedPhrase && fDraggingEnd >= 0)
	{
		int bottom = clientHeight - 4 - textHeight - (textHeight - textHeight / 4) - 2;
		int top = fSelectedWord->fBottom + 1;
		if (bottom > top)
		{
			dc.setPen(QPen(wordOutlineCol, 1));
			int x0 = FrameToX(fSelectedWord->fStartFrame), x1 = FrameToX(fSelectedWord->fEndFrame + 1) - 1;
			dc.drawLine(x0, top, x0, bottom);
			dc.drawLine(x1, top, x1, bottom);
		}
	}

	// ---------- cursor ----------
	int32 cursorFrame = -1;
	if ((fDragging || fAudioStopFrame >= 0) && fCurFrame >= 0 && fDoc->IsPlaying())
		cursorFrame = fCurFrame;	// scrubbing / playing a phrase with a double-click
	else if (fPlayFrame >= 0)
		cursorFrame = fPlayFrame;	// playback cursor (stays visible when paused or stopped)
	if (cursorFrame >= 0)
	{
		int x = FrameToX(cursorFrame);
		int w = PG_MAX(2, FrameToX(cursorFrame + 1) - x);
		dc.fillRect(QRect(x, 0, w, clientHeight), playForeCol);
		dc.setPen(playOutlineCol);
		dc.drawRect(QRect(x, 0, w, clientHeight));
	}
	// ---------- magnet: the line an edge stuck to ----------
	if ((fDragging || fRulerDrag == RulerIn || fRulerDrag == RulerOut) && fSnapLine >= 0)
	{
		int x = FrameToX(fSnapLine);
		dc.fillRect(QRect(x - 1, 0, 3, clientHeight), QColor(255, 64, 160));
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Mouse over phrases and words

// Which part of a phrase or word a click grabs: the beginning (0), the end (1)
// or the middle (2, moves it as a whole) - whichever is nearest to the mouse.
int32 WaveformView::GrabZone(int32 startFrame, int32 endFrame, int32 frame)
{
	int32 zone = 0;
	int32 dist = frame - startFrame;
	if (endFrame - frame < dist)
	{
		zone = 1;
		dist = endFrame - frame;
	}
	// the middle, measured in half frames so that it is centred: in a word of 4 frames,
	// the 2nd and 3rd frames are the middle (the 1st is the start, the 4th the end)
	if (endFrame - startFrame > 1 && qAbs(2 * frame - (endFrame + startFrame)) < 2 * dist)
		zone = 2;
	return zone;
}

// the phrase or word box under a point (same rules as a click)
bool WaveformView::HitBox(const QPoint &pos, LipsyncPhrase *&phrase, LipsyncWord *&word, int32 &zone) const
{
	phrase = NULL;
	word = NULL;
	zone = -1;
	if (!fDoc || !fDoc->fCurrentVoice || !fDoc->GetAudioPlayer() || pos.y() < RulerHeight())
		return false;
	int32 frame = XToFrame(pos.x());
	LipsyncPhrase *inPhrase = NULL;
	for (int32 i = 0; i < fDoc->fCurrentVoice->fPhrases.size() && !inPhrase; i++)
	{
		LipsyncPhrase *p = fDoc->fCurrentVoice->fPhrases[i];
		if (frame >= p->fStartFrame && frame <= p->fEndFrame)
			inPhrase = p;
	}
	if (!inPhrase || inPhrase->fLocked) // (a locked phrase: nothing to grab)
		return false;
	if (pos.y() >= inPhrase->fTop && pos.y() <= inPhrase->fBottom)
	{
		phrase = inPhrase;
		zone = GrabZone(phrase->fStartFrame, phrase->fEndFrame, frame);
		return true;
	}
	for (int32 i = 0; i < inPhrase->fWords.size(); i++)
	{
		LipsyncWord *w = inPhrase->fWords[i];
		if (frame >= w->fStartFrame && frame <= w->fEndFrame)
		{
			if (pos.y() >= w->fTop && pos.y() <= w->fBottom)
			{
				word = w;
				zone = GrabZone(w->fStartFrame, w->fEndFrame, frame);
				if (w->fEndFrame - w->fStartFrame + 1 <= 2 && InMoveBand(pos.y(), w->fTop, w->fBottom))
					zone = 2; // a word of two frames: its upper half moves it
				return true;
			}
			break;
		}
	}
	return false;
}

void WaveformView::UpdateHover(const QPoint &pos)
{
	LipsyncPhrase *phrase;
	LipsyncWord *word;
	int32 zone;
	HitBox(pos, phrase, word, zone);
	if (phrase || word)
		setCursor(zone == 2 ? Qt::OpenHandCursor : Qt::SizeHorCursor);
	else
		unsetCursor();
	if (phrase != fHoverPhrase || word != fHoverWord || zone != fHoverZone)
	{
		fHoverPhrase = phrase;
		fHoverWord = word;
		fHoverZone = zone;
		update();
	}
}

void WaveformView::ClearHover()
{
	if (fHoverPhrase || fHoverWord)
		update();
	fHoverPhrase = NULL;
	fHoverWord = NULL;
	fHoverZone = -1;
}

void WaveformView::leaveEvent(QEvent *event)
{
	if (!fDragging)
	{
		ClearHover();
		unsetCursor();
	}
	QWidget::leaveEvent(event);
}

// the part of a box covered by one grab zone (the frames nearest to the
// beginning, to the end, or to the middle)
QRect WaveformView::ZoneRect(const QRect &box, int32 startFrame, int32 endFrame, int32 zone) const
{
	int32 first = -1, last = -1;
	for (int32 f = startFrame; f <= endFrame; f++)
	{
		if (GrabZone(startFrame, endFrame, f) == zone)
		{
			if (first < 0)
				first = f;
			last = f;
		}
	}
	if (first < 0)
		return QRect();
	QRect z(FrameToX(first), box.top(), FrameToX(last + 1) - FrameToX(first), box.height());
	return z.intersected(box.adjusted(1, 1, 0, 0)); // inside the outline
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Confirmation before moving a phrase

bool WaveformView::AskBeforeMovingPhrase()
{
	return QSettings().value("askBeforeMovingPhrase", true).toBool();
}

void WaveformView::SetAskBeforeMovingPhrase(bool ask)
{
	QSettings().setValue("askBeforeMovingPhrase", ask);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Zoom and position remembered for each song

static const int kMaxRememberedViews = 100;

// one settings group per project (or per sound, for a project never saved)
static QString ViewKey(LipsyncDoc *doc)
{
	QString path = doc->fPath.isEmpty() ? doc->AudioPath() : doc->fPath;
	if (path.isEmpty())
		return QString();
	path = QFileInfo(path).absoluteFilePath();
#ifdef Q_OS_WIN
	path = path.toLower(); // C:\Songs and c:\songs are the same file
#endif
	return QString::fromLatin1(QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Md5).toHex());
}

void WaveformView::SaveView()
{
	if (!fDoc || !fScrollArea || fViewFps <= 0)
		return;
	QString key = ViewKey(fDoc);
	if (key.isEmpty())
		return;
	// stored in seconds and pixels per second, so that a change of FPS does not matter
	// (the frame rate the view was laid out with: the document may already have a new one)
	double fps = fViewFps;
	QSettings settings;
	settings.beginGroup("views");
	settings.setValue(key + "/whole", fFitMode);
	settings.setValue(key + "/pixelsPerSecond", fFrameWidth * fps);
	settings.setValue(key + "/startSeconds", fScrollArea->horizontalScrollBar()->value() / fFrameWidth / fps);
	// keep only the most recent songs
	QStringList order = settings.value("order").toStringList();
	order.removeAll(key);
	order.prepend(key);
	while (order.size() > kMaxRememberedViews)
		settings.remove(order.takeLast());
	settings.setValue("order", order);
	settings.endGroup();
}

bool WaveformView::RestoreView()
{
	if (!fDoc || !fScrollArea || fDoc->Fps() <= 0)
		return false;
	QString key = ViewKey(fDoc);
	QSettings settings;
	settings.beginGroup("views");
	if (key.isEmpty() || !settings.contains(key + "/whole"))
		return false; // first time: the caller shows the whole waveform
	bool whole = settings.value(key + "/whole").toBool();
	double pixelsPerSecond = settings.value(key + "/pixelsPerSecond").toDouble();
	double startSeconds = settings.value(key + "/startSeconds").toDouble();
	settings.endGroup();

	double fps = fDoc->Fps();
	if (whole || pixelsPerSecond <= 0.0)
	{
		fFitMode = true;
		SetFrameWidth(FitFrameWidth(), 0);
		fScrollArea->horizontalScrollBar()->setValue(0);
		return true;
	}
	fFitMode = false;
	SetFrameWidth(qBound(0.01, pixelsPerSecond / fps, kMaxFrameWidth), 0);
	int scroll = qRound(startSeconds * fps * fFrameWidth);
	fScrollArea->horizontalScrollBar()->setValue(scroll);
	// the scroll bar gets its new range once the view has been resized: apply again then
	QScrollBar *bar = fScrollArea->horizontalScrollBar();
	QTimer::singleShot(0, bar, [bar, scroll]() { bar->setValue(scroll); });
	return true;
}

bool WaveformView::IsUserPaused() const
{
	return fState == Paused && fUserPaused;
}

// the Pause button: pauses, or resumes from the same place if it is already paused
void WaveformView::TogglePause()
{
	if (fState == Playing)
		Pause();
	else if (IsUserPaused())
		Play();
}

void WaveformView::VisibleFrames(double &first, double &last) const
{
	first = 0;
	last = fDoc ? fDoc->Duration() : 0;
	if (!fDoc || !fScrollArea || fFrameWidth <= 0)
		return;
	first = qMax(0.0, -x() / fFrameWidth);
	last = qMin((double)fDoc->Duration(), (-x() + fScrollArea->viewport()->width()) / fFrameWidth);
}

void WaveformView::ScrollToFrame(double firstFrame)
{
	if (!fDoc || !fScrollArea)
		return;
	QScrollBar *bar = fScrollArea->horizontalScrollBar();
	bar->setValue(qBound(bar->minimum(), qRound(firstFrame * fFrameWidth), bar->maximum()));
}

void WaveformView::RemoveInPoint()
{
	if (!fDoc || fDoc->fInFrame < 0)
		return;
	RegionEditBegin();
	SetPlayRegion(-1, fDoc->fOutFrame);
	RegionEditEnd(tr("Remove In Point"));
}

void WaveformView::RemoveOutPoint()
{
	if (!fDoc || fDoc->fOutFrame < 0)
		return;
	RegionEditBegin();
	SetPlayRegion(fDoc->fInFrame, -1);
	RegionEditEnd(tr("Remove Out Point"));
}

void WaveformView::changeEvent(QEvent *event)
{
	if (event->type() == QEvent::LanguageChange)
		update(); // ("Drop a WAV, AIFF or MP3 audio file here")
	QWidget::changeEvent(event);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// padlocks on phrases: the phrases already placed (by the synchronization or by hand) can be
// locked, so that nothing in them moves by mistake

bool WaveformView::CanLock() const
{
	// (synchronized with the sound or placed by hand: any voice with phrases)
	return fDoc && fDoc->fCurrentVoice && !fDoc->fCurrentVoice->fPhrases.isEmpty();
}

// the phrases of the In/Out selection (those that overlap it, as for the synchronization)
static QList<LipsyncPhrase *> PhrasesIn(LipsyncDoc *doc)
{
	QList<LipsyncPhrase *> list;
	if (!doc || !doc->fCurrentVoice || (doc->fInFrame < 0 && doc->fOutFrame < 0))
		return list;
	int32 in = doc->fInFrame >= 0 ? doc->fInFrame : 0;
	int32 out = doc->fOutFrame >= 0 ? doc->fOutFrame : INT_MAX;
	for (LipsyncPhrase *p : doc->fCurrentVoice->fPhrases)
		if (p->fEndFrame >= in && p->fStartFrame <= out)
			list << p;
	return list;
}

bool WaveformView::SelectionHasPhrase() const
{
	return !PhrasesIn(fDoc).isEmpty();
}

bool WaveformView::SelectionHasLocked() const
{
	for (LipsyncPhrase *p : PhrasesIn(fDoc))
		if (p->fLocked)
			return true;
	return false;
}

void WaveformView::ChangeLocks(const QList<LipsyncPhrase *> &phrases, bool locked, const QString &actionName)
{
	if (!fDoc || phrases.isEmpty())
		return;
	QString before = fDoc->SaveState();
	for (LipsyncPhrase *p : phrases)
		p->fLocked = locked;
	fDoc->fDirty = true;
	ClearHover();
	update();
	emit documentEdited(before, actionName); // (nothing is recorded if nothing changed)
	emit locksChanged();
}

void WaveformView::SetPhraseLocked(LipsyncPhrase *phrase, bool locked)
{
	if (phrase && (!locked || CanLock()))
		ChangeLocks(QList<LipsyncPhrase *>() << phrase, locked, locked ? tr("Lock Phrase") : tr("Unlock Phrase"));
}

void WaveformView::LockSelection()
{
	if (CanLock())
		ChangeLocks(PhrasesIn(fDoc), true, tr("Lock Phrases"));
}

void WaveformView::UnlockSelection()
{
	ChangeLocks(PhrasesIn(fDoc), false, tr("Unlock Phrases"));
}

void WaveformView::UnlockAll()
{
	if (fDoc && fDoc->fCurrentVoice)
		ChangeLocks(fDoc->fCurrentVoice->fPhrases, false, tr("Unlock All Phrases"));
}

void WaveformView::ShowPhraseMenu(LipsyncPhrase *phrase, const QPoint &globalPos)
{
	if (!fDoc || !fDoc->fCurrentVoice)
		return;
	QMenu menu(this);
	menu.setObjectName("phraseMenu");
	QAction *toggle = menu.addAction(phrase->fLocked ? tr("Unlock This Phrase") : tr("Lock This Phrase"));
	toggle->setObjectName("lockPhraseAction");
	toggle->setEnabled(phrase->fLocked || CanLock());
	// the phrase as the In/Out selection (to play it in a loop, zoom on it...)
	QAction *selectThis = menu.addAction(tr("Select This Phrase"));
	selectThis->setObjectName("selectPhraseAction");
	selectThis->setEnabled(fDoc->fInFrame != phrase->fStartFrame || fDoc->fOutFrame != phrase->fEndFrame);
	QAction *syncThis = menu.addAction(tr("Synchronize This Phrase With the Sound"));
	syncThis->setObjectName("syncPhraseAction");
	syncThis->setEnabled(!phrase->fLocked && fDoc->GetAudioExtractor() && !phrase->fWords.isEmpty());
	if (phrase->fLocked)
		syncThis->setToolTip(tr("Unlock the phrase first."));
	menu.setToolTipsVisible(true);
	QAction *lockSelection = NULL, *unlockSelection = NULL;
	if (fDoc->fInFrame >= 0 || fDoc->fOutFrame >= 0)
	{
		menu.addSeparator();
		lockSelection = menu.addAction(tr("Lock the Phrases of the Selection"));
		lockSelection->setObjectName("lockSelectionAction");
		lockSelection->setEnabled(CanLock() && SelectionHasPhrase());
		unlockSelection = menu.addAction(tr("Unlock the Phrases of the Selection"));
		unlockSelection->setObjectName("unlockSelectionAction");
		unlockSelection->setEnabled(SelectionHasLocked());
	}
	menu.addSeparator();
	QAction *unlockAll = menu.addAction(tr("Unlock All Phrases"));
	unlockAll->setObjectName("unlockAllAction");
	unlockAll->setEnabled(fDoc->fCurrentVoice->HasLockedPhrase());
	QAction *chosen = menu.exec(globalPos);
	if (!chosen)
		return;
	if (chosen == toggle)
		SetPhraseLocked(phrase, !phrase->fLocked);
	else if (chosen == syncThis)
		emit syncPhraseRequested(phrase);
	else if (chosen == selectThis)
	{
		RegionEditBegin();
		SetPlayRegion(phrase->fStartFrame, phrase->fEndFrame);
		RegionEditEnd(tr("Select the Phrase"));
	}
	else if (chosen == lockSelection)
		LockSelection();
	else if (chosen == unlockSelection)
		UnlockSelection();
	else if (chosen == unlockAll)
		UnlockAll();
}

// The time where a frame starts, for the ruler: "1:05", "0:01.25", "1:02:03"
QString WaveformView::TimeLabel(int32 frame, int32 fps, int decimals)
{
	if (fps <= 0)
		return QString();
	qint64 ms = qRound64(frame * 1000.0 / fps);
	qint64 secs = ms / 1000, h = secs / 3600, m = (secs / 60) % 60, sec = secs % 60;
	QString text = h > 0 ? QString("%1:%2:%3").arg(h).arg(m, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0'))
						 : QString("%1:%2").arg(m).arg(sec, 2, 10, QChar('0'));
	if (decimals > 0)
	{
		int part = (int)(ms % 1000);
		text += QString(".%1").arg(decimals == 1 ? (part + 50) / 100 : (part + 5) / 10, decimals, 10, QChar('0'));
	}
	return text;
}
