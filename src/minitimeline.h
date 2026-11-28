#ifndef MINITIMELINE_H
#define MINITIMELINE_H

#include <QWidget>
#include <QTimer>

class WaveformView;

// Small overview of the whole song, under the big waveform: the whole sound,
// a ruler in seconds, the In/Out selection, the part shown in the big view and
// the red cursor. It follows the big view in real time.
class MiniTimeline : public QWidget
{
	Q_OBJECT

public:
	explicit MiniTimeline(QWidget *parent = nullptr);
	void SetView(WaveformView *view);
	QSize sizeHint() const;
	QSize minimumSizeHint() const;

protected:
	void paintEvent(QPaintEvent *event);
	void changeEvent(QEvent *event); // new interface language: redraw
	// the frame of the part shown in the big view can be dragged to move along the song
	void mousePressEvent(QMouseEvent *event);
	void mouseMoveEvent(QMouseEvent *event);
	void mouseReleaseEvent(QMouseEvent *event);

private slots:
	void onPoll();

private:
	double FrameToX(double frame) const;
	double XToFrame(double x) const;
	QRectF VisibleRect() const; // the frame of the part shown in the big view (empty if all is shown)
	bool	fDragging;
	double	fGrabOffset;	// frames between the mouse and the left edge of the frame

	WaveformView	*fView;
	QTimer			fPoll;
	QString			fLastState; // what was drawn: repaint only when it changes
};

#endif // MINITIMELINE_H
