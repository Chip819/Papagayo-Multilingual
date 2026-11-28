#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QMenu>
#include <QtMath>

#include "waveformview.h"
#include <QMessageBox>
#include <QCheckBox>
#include <QSettings>
#include <QCryptographicHash>
#include <QFileInfo>
#include <QDir>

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
	event->ignore(); // normal scrolling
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
	fSegmentEnd = -1; // normal playback (PlaySegment sets it again)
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
	if (fState == Paused && fPlayFrame >= 0 && fPlayFrame < RegionEnd())
	{ // resume exactly where it was paused
		QMediaPlayer *player = fDoc->GetAudioPlayer();
		if (!player)
			return;
		ApplySpeed();
		SeekPlayer(fPlayMs);
		player->play();
		fState = Playing;
		fUserPaused = false;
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
	int32 end = segment ? fSegmentEnd : RegionEnd();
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
		emit playStateChanged();
		return;
	}

	fPlayMs = ms;
	if (frame != fPlayFrame)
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
	else
	{ // click: In point (an Out point after it is kept); click and drag: new region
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

			if ((fSelectedPhrase || fSelectedWord) && fDraggingEnd == 2 && event->button() == Qt::LeftButton)
				setCursor(Qt::ClosedHandCursor); // moving the whole phrase or word
			if (fSelectedPhrase == NULL && fSelectedWord == NULL && fSelectedPhoneme == NULL)
			{
				// a click in the waveform: the cursor will stay where it was clicked,
				// even after dragging to listen elsewhere
				if (event->button() == Qt::LeftButton && !fDoubleClick)
					fScrubStart = qBound(0, frame, LastFrame());
				mouseMoveEvent(event);
			}
			if (event->button() == Qt::RightButton && fSelectedWord)
			{
				fDragging = false;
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

void WaveformView::mouseDoubleClickEvent(QMouseEvent *event)
{
	fDoubleClick = true;
	mousePressEvent(event);
	fDoubleClick = false;
}

void WaveformView::mouseMoveEvent(QMouseEvent *event)
{
	if (!fDoc)
		return;

	int32 frame = XToFrame(event->pos().x());

	if (fRulerDrag != RulerNone || (fDragging && (event->buttons() & Qt::LeftButton)))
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

	if (fSelectedPhrase)
	{
		if (fDraggingEnd == 0)
		{
			if (frame != fSelectedPhrase->fStartFrame)
			{
				fDoc->fDirty = true;
				fSelectedPhrase->fStartFrame = frame;
				// keep at least one frame per phoneme, otherwise they all pile up
				int32 minLength = PG_MAX(2, LipsyncVoice::PhonemeCount(fSelectedPhrase));
				if (fSelectedPhrase->fStartFrame > fSelectedPhrase->fEndFrame - minLength + 1)
					fSelectedPhrase->fStartFrame = fSelectedPhrase->fEndFrame - minLength + 1;
				fDoc->fCurrentVoice->RepositionPhrase(fSelectedPhrase, fDoc->Duration());
				needUpdate = true;
			}
		}
		else if (fDraggingEnd == 1)
		{
			if (frame != fSelectedPhrase->fEndFrame)
			{
				fDoc->fDirty = true;
				fSelectedPhrase->fEndFrame = frame;
				int32 minLength = PG_MAX(2, LipsyncVoice::PhonemeCount(fSelectedPhrase));
				if (fSelectedPhrase->fEndFrame < fSelectedPhrase->fStartFrame + minLength - 1)
					fSelectedPhrase->fEndFrame = fSelectedPhrase->fStartFrame + minLength - 1;
				fDoc->fCurrentVoice->RepositionPhrase(fSelectedPhrase, fDoc->Duration());
				needUpdate = true;
			}
		}
		else if (fDraggingEnd == 2)
		{
			if (frame != fOldFrame)
			{
				// move the whole phrase as a block (it stops against its neighbours)
				int32 oldStart = fSelectedPhrase->fStartFrame;
				fDoc->fCurrentVoice->MovePhrase(fSelectedPhrase, frame - fOldFrame, fDoc->Duration());
				if (fSelectedPhrase->fStartFrame != oldStart)
				{
					fDoc->fDirty = true;
					fOldFrame += fSelectedPhrase->fStartFrame - oldStart;
					needUpdate = true;
				}
			}
		}
	}
	else if (fSelectedWord)
	{
		if (fDraggingEnd == 0)
		{
			if (frame != fSelectedWord->fStartFrame)
			{
				fDoc->fDirty = true;
				fSelectedWord->fStartFrame = frame;
				// keep at least one frame per phoneme, otherwise they all pile up
				int32 minLength = fSelectedWord->MinLength();
				if (fSelectedWord->fStartFrame > fSelectedWord->fEndFrame - minLength + 1)
					fSelectedWord->fStartFrame = fSelectedWord->fEndFrame - minLength + 1;
				fParentPhrase->RepositionWord(fSelectedWord);
				needUpdate = true;
			}
		}
		else if (fDraggingEnd == 1)
		{
			if (frame != fSelectedWord->fEndFrame)
			{
				fDoc->fDirty = true;
				fSelectedWord->fEndFrame = frame;
				int32 minLength = fSelectedWord->MinLength();
				if (fSelectedWord->fEndFrame < fSelectedWord->fStartFrame + minLength - 1)
					fSelectedWord->fEndFrame = fSelectedWord->fStartFrame + minLength - 1;
				fParentPhrase->RepositionWord(fSelectedWord);
				needUpdate = true;
			}
		}
		else if (fDraggingEnd == 2)
		{
			if (frame != fOldFrame)
			{
				// move the whole word as a block (it stops against its neighbours)
				int32 oldStart = fSelectedWord->fStartFrame;
				fParentPhrase->MoveWord(fSelectedWord, frame - fOldFrame);
				if (fSelectedWord->fStartFrame != oldStart)
				{
					fDoc->fDirty = true;
					fOldFrame += fSelectedWord->fStartFrame - oldStart;
					needUpdate = true;
				}
			}
		}
	}
	else if (fSelectedPhoneme)
	{
		if (fDraggingEnd == 0)
		{
			if (frame != fSelectedPhoneme->fFrame)
			{
				fDoc->fDirty = true;
				fSelectedPhoneme->fFrame = frame;
				fParentWord->RepositionPhoneme(fSelectedPhoneme);
				needUpdate = true;
			}
		}
	}

	// when moving a block, fOldFrame follows the block (updated above), so that
	// the grab point stays under the mouse even after hitting a neighbour
	if (fDraggingEnd != 2)
		fOldFrame = frame;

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
		RegionEditEnd(tr("Set In/Out Points"));
		return;
	}

	QString actionName = tr("Adjust Timing");
	// a phrase was moved or resized with the left button: its words and phonemes moved with it
	bool phraseDragged = (fSelectedPhrase != NULL && fDraggingEnd >= 0 && event->button() == Qt::LeftButton && !fDoubleClick);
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
		dc.setPen(QColor(45, 45, 45));
		dc.drawText(area, Qt::AlignCenter | Qt::TextWordWrap, tr("Drop a WAV, AIFF or MP3 audio file here"));
		return;
	}

	QColor		textCol(64, 64, 64);
	QColor		rulerCol(236, 236, 236);
	QColor		sampleFillCol(162, 205, 242);
	QColor		sampleOutlineCol(30, 121, 198);
	QColor		regionTintCol(162, 205, 242, 70);
	QColor		markerCol(30, 121, 198);
	QColor		playForeCol(209, 102, 121, 128);
	QColor		playOutlineCol(128, 0, 0);
	QColor		frameCol(192, 192, 192);
	QColor		phraseFillCol(205, 242, 162);
	QColor		phraseOutlineCol(121, 198, 30);
	QColor		wordFillCol(242, 205, 162);
	QColor		wordOutlineCol(198, 121, 30);
	QColor		wordMissingFillCol(255, 127, 127);
	QColor		wordMissingOutlineCol(255, 0, 0);
	QColor		phonemeFillCol(231, 185, 210);
	QColor		phonemeOutlineCol(173, 114, 146);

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

	for (int32 frame = firstFrame; frame <= lastFrame; frame++)
	{
		int x = FrameToX(frame);
		bool labeled = ((frame + 1) % step) == 0;
		if (fFrameWidth > 3.0 || labeled)
		{
			dc.setPen(frameCol);
			dc.drawLine(x, topBorder, x, clientHeight);
		}
		if (labeled)
		{ // frames are numbered from 1, like in Moho
			dc.setPen(QColor(150, 150, 150));
			dc.drawLine(x, topBorder / 2, x, topBorder);
			dc.setPen(textCol);
			dc.drawText(x + 2, textHeight - 4, QString::number(frame + 1));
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
				dc.fillRect(r, phraseFillCol);
				int32 zone = (fDragging && fSelectedPhrase == phrase) ? fDraggingEnd
						   : (!fDragging && fHoverPhrase == phrase) ? fHoverZone : -1;
				if (zone >= 0) // the part that a click grabs (or is dragging)
					dc.fillRect(ZoneRect(r, phrase->fStartFrame, phrase->fEndFrame, zone), phraseFillCol.darker(135));
				dc.setPen(phraseOutlineCol);
				dc.drawRect(r);
				dc.setClipRect(r);
				dc.setPen(textCol);
				QRect t = r.marginsRemoved(QMargins(2, 2, 2, 2));
				dc.drawText(QPoint(t.left(), t.bottom() - 2), phrase->fText);
				dc.setClipping(false);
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
	if (endFrame - startFrame > 1 && qAbs((endFrame + startFrame) / 2 - frame) < dist)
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
	if (!inPhrase)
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
