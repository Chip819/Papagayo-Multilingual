#ifndef WAVEFORMVIEW_H
#define WAVEFORMVIEW_H

#include <QWidget>
#include <QVector>

#include "lipsyncdoc.h"

class QScrollArea;
class QTimer;

class WaveformView : public QWidget
{
	Q_OBJECT
public:
	enum PlayState { Stopped, Playing, Paused };

	explicit WaveformView(QWidget *parent = 0);
	~WaveformView();
	QSize sizeHint() const;

	void SetScrollArea(QScrollArea *scrollArea);
	void SetDocument(LipsyncDoc *doc);
	void CancelDrag();

	// playback (transport)
	PlayState State() const { return fState; }
	bool IsUserPaused() const;
	int32 PlayFrame() const { return fPlayFrame; }
	bool Loop() const { return fLoop; }
	real Speed() const { return fSpeed; }
	double FrameWidth() const { return fFrameWidth; } // pixels per frame (zoom)
	bool IsFitMode() const { return fFitMode; }
	// for the overview under the voice name
	LipsyncDoc *Document() const { return fDoc; }
	const QVector<real> &Amplitudes() const { return fAmp; }
	void VisibleFrames(double &first, double &last) const; // part of the song shown
	void ScrollToFrame(double firstFrame); // shows the song from this frame (overview drag)

signals:
	void frameChanged(int);
	// emitted after the user changed the timing or pronunciation with the mouse;
	// 'before' is the document state when the mouse button was pressed (for undo)
	void documentEdited(const QString &before, const QString &actionName);
	void playRegionChanged();		// In/Out points moved, added or removed
	void playStateChanged();		// playing / paused / stopped

public slots:
	void TogglePause();
	void onZoomIn();
	void onZoomOut();
	void onAutoZoom();				// normal zoom (8 pixels per frame)
	void onZoomFit();				// whole waveform in the window
	void onZoomSelection();			// the In/Out region fills the window
	void positionChanged(qint64 milliseconds);

	void Play();					// from In (or the start), or resume after Pause
	void Pause();					// the cursor stays where it is
	void Stop();					// the cursor stays visible where it stopped
	void TogglePlay();				// space bar: stop if playing, otherwise play from In
	void GoToStart();
	void GoToEnd();
	void GoToIn();					// cursor on the In point (playback continues from there if playing)
	void GoToOut();					// cursor on the Out point
	void SetLoop(bool loop);
	void SetSpeed(double speed);	// 1.0, 0.75, 0.5, 0.25
	void ClearPlayRegion();
	void RemoveInPoint();
	void RemoveOutPoint();

protected:
	void mousePressEvent(QMouseEvent *event);
	void mouseDoubleClickEvent(QMouseEvent *event);
	void mouseMoveEvent(QMouseEvent *event);
	void mouseReleaseEvent(QMouseEvent *event);
	void leaveEvent(QEvent *event);
	void changeEvent(QEvent *event); // new interface language: redraw
	void paintEvent(QPaintEvent *event);
	void wheelEvent(QWheelEvent *event);
	bool eventFilter(QObject *watched, QEvent *event);

private slots:
	void onPlaybackTick();
	void onAutoScroll();

private:
	// zoom / coordinates
	int FrameToX(int32 frame) const;
	int32 XToFrame(int x) const;
	double FitFrameWidth() const;
	void SetFrameWidth(double frameWidth, int anchorX = -1);
	int RulerHeight() const;
	void ComputeAmplitudes();
	void UpdateAutoScroll(const QPoint &pos, Qt::KeyboardModifiers modifiers);
	void StopAutoScroll();

	// timeline
	void RulerPress(QMouseEvent *event, int32 frame);
	void RulerContextMenu(QMouseEvent *event, int32 frame);
	void SetPlayRegion(int32 inFrame, int32 outFrame);

	// playback
	void StartAt(int32 frame);
	void SeekPlayer(qint64 ms);
	void SetPlayFrame(int32 frame, bool scrollToIt);
	void ApplySpeed();
	int32 LastFrame() const;
	int32 RegionStart() const;
	int32 RegionEnd() const;

	QScrollArea	*fScrollArea;
	LipsyncDoc	*fDoc;
	QVector<real> fAmp;			// waveform envelope, kAmpRate values per second (normalized)
	double		fFrameWidth;	// zoom: pixels per frame
	bool		fFitMode;		// "whole waveform": follow the window width
	bool		fDragging, fDoubleClick;
	int32		fDraggingEnd;
	int32		fCurFrame;
	int32		fOldFrame;
	int32		fScrubFrame;
	int32		fAudioStopFrame;

	// timeline dragging
	enum RulerDrag { RulerNone, RulerNewRegion, RulerIn, RulerOut };
	RulerDrag	fRulerDrag;
	int32		fRulerAnchor;
	bool		fRulerMoved;

	// transport
	PlayState	fState;
	int32		fScrubStart;	// frame clicked in the waveform (-1 = none): the cursor goes there
	int32		fPlayFrame;		// cursor (-1 = not shown yet)
	qint64		fPlayMs;		// exact position of the cursor, in milliseconds
	bool		fLoop;
	double		fSpeed;
	QTimer		*fPlayTimer;
	QTimer		*fAutoScrollTimer;	// scrolls while dragging near the edge of the window
	QPoint		fLastDragPos;
	Qt::KeyboardModifiers fLastDragModifiers;
	qint64		fPendingSeekMs;	// a jump the player has not applied yet (-1 = none)
	int			fPendingTicks;

	LipsyncPhrase	*fSelectedPhrase, *fParentPhrase;
	LipsyncWord		*fSelectedWord, *fParentWord;
	LipsyncPhoneme	*fSelectedPhoneme;
	QString			fUndoBefore;

	// mouse over a phrase or a word: which part a click would grab
	// (0 = beginning, 1 = end, 2 = middle), shown in a darker shade
	static int32 GrabZone(int32 startFrame, int32 endFrame, int32 frame);
public:
	// ask "do you agree?" after a phrase was moved or resized (setting kept between sessions)
	static bool AskBeforeMovingPhrase();
	static void SetAskBeforeMovingPhrase(bool ask);
	// the zoom and position of each song are remembered for its next opening
	void SaveView();
private:
	bool RestoreView();
	int32 fViewFps;
	int32 fSegmentStart; // first frame of that part (the cursor goes back there afterwards)
	int32 fSegmentEnd; // last frame of the part being played after a double-click (-1 = none)
	bool fUserPaused;
	// In/Out changes go into the undo history: snapshot before, one step after
	QString fRegionBefore;
	void RegionEditBegin();
	void RegionEditEnd(const QString &actionName); // paused with the Pause button (not just a cursor placed with Go to In ...)
	void PlaySegment(int32 startFrame, int32 endFrame); // frame rate the zoom was computed for (the document may change it before telling the view)
	bool HitBox(const QPoint &pos, LipsyncPhrase *&phrase, LipsyncWord *&word, int32 &zone) const;
	void UpdateHover(const QPoint &pos);
	void ClearHover();
	QRect ZoneRect(const QRect &box, int32 startFrame, int32 endFrame, int32 zone) const;
	LipsyncPhrase	*fHoverPhrase;
	LipsyncWord		*fHoverWord;
	int32			fHoverZone;
};

#endif // WAVEFORMVIEW_H
