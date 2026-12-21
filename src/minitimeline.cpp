#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QMouseEvent>

#include "minitimeline.h"
#include "theme.h"
#include "waveformview.h"
#include "lipsyncdoc.h"

static const int kRulerHeight = 15;

MiniTimeline::MiniTimeline(QWidget *parent)
	: QWidget(parent), fDragging(false), fGrabOffset(0), fView(nullptr)
{
	setMouseTracking(true); // hand cursor over the frame
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	// the big view changes in many ways (playback, zoom, scrolling, In/Out, a new
	// song...): a light check 25 times a second, redrawn only when something changed
	connect(&fPoll, &QTimer::timeout, this, &MiniTimeline::onPoll);
	fPoll.start(40);
}

void MiniTimeline::SetView(WaveformView *view)
{
	fView = view;
	update();
}

QSize MiniTimeline::sizeHint() const
{
	return QSize(400, 52);
}

QSize MiniTimeline::minimumSizeHint() const
{
	return QSize(120, 52);
}

double MiniTimeline::FrameToX(double frame) const
{
	LipsyncDoc *doc = fView ? fView->Document() : nullptr;
	int frames = doc ? qMax(1, doc->Duration()) : 1;
	return 1.0 + frame * (width() - 3) / (double)frames;
}

void MiniTimeline::onPoll()
{
	if (!isVisible())
		return;
	QString state;
	LipsyncDoc *doc = fView ? fView->Document() : nullptr;
	if (doc)
	{
		double first, last;
		fView->VisibleFrames(first, last);
		state = QString("%1 %2 %3 %4 %5 %6 %7 %8 %9")
					.arg(quintptr(doc)).arg(doc->Duration()).arg(doc->Fps()).arg(fView->PlayFrame())
					.arg(doc->fInFrame).arg(doc->fOutFrame).arg(qRound(first)).arg(qRound(last))
					.arg(fView->Amplitudes().size());
	}
	state += QString(" %1x%2").arg(width()).arg(height());
	if (state != fLastState)
	{
		fLastState = state;
		update();
	}
}

void MiniTimeline::paintEvent(QPaintEvent *)
{
	QPainter dc(this);
	bool dark = Theme::IsDark();				// (View > Theme)
	QColor frameCol = dark ? QColor(0x5b, 0x8a, 0xc8) : QColor(0x4a, 0x78, 0xb5);	// steel blue, like the other frames
	QColor rulerCol = dark ? QColor(48, 52, 58) : QColor(0xee, 0xf2, 0xf8);
	QColor waveFill = dark ? QColor(46, 96, 146) : QColor(162, 205, 242);	// same blue as the big waveform
	QColor waveLine = dark ? QColor(105, 168, 230) : QColor(30, 121, 198);
	QColor selectionCol = dark ? QColor(105, 168, 230, 60) : QColor(30, 121, 198, 60);
	QColor visibleCol = dark ? QColor(0x6c, 0x9c, 0xdc) : QColor(0x4a, 0x78, 0xb5);
	QColor cursorCol = dark ? QColor(255, 80, 80) : QColor(220, 30, 30);
	QColor backCol = dark ? QColor(30, 30, 32) : QColor(Qt::white);
	QColor greyText = dark ? QColor(140, 140, 145) : QColor(150, 150, 150);
	QColor scaleText = dark ? QColor(200, 200, 205) : QColor(90, 90, 90);
	QColor scaleTick = dark ? QColor(80, 84, 92) : QColor(200, 208, 220);

	QRect all = rect().adjusted(0, 0, -1, -1);
	dc.fillRect(all, backCol);
	QRect ruler(1, 1, width() - 2, kRulerHeight);
	dc.fillRect(ruler, rulerCol);

	LipsyncDoc *doc = fView ? fView->Document() : nullptr;
	if (!doc || doc->Duration() <= 0 || doc->Fps() <= 0)
	{
		dc.setPen(greyText);
		dc.drawText(all.adjusted(0, kRulerHeight, 0, 0), Qt::AlignCenter, tr("Whole song overview"));
		dc.setPen(frameCol);
		dc.drawRoundedRect(all, 3, 3);
		return;
	}

	int frames = doc->Duration();
	double fps = doc->Fps();
	double seconds = frames / fps;
	int waveTop = kRulerHeight + 2, waveBottom = height() - 3;
	double mid = (waveTop + waveBottom) / 2.0, half = (waveBottom - waveTop) / 2.0;

	// In/Out selection
	if (doc->fInFrame >= 0 || doc->fOutFrame >= 0)
	{
		int in = doc->fInFrame >= 0 ? doc->fInFrame : 0;
		int out = doc->fOutFrame >= 0 ? doc->fOutFrame : frames;
		double x0 = FrameToX(in), x1 = FrameToX(qMin(out + 1, frames));
		dc.fillRect(QRectF(x0, waveTop, x1 - x0, waveBottom - waveTop), selectionCol);
		dc.setPen(waveLine);
		if (doc->fInFrame >= 0)
			dc.drawLine(QPointF(x0, waveTop), QPointF(x0, waveBottom));
		if (doc->fOutFrame >= 0)
			dc.drawLine(QPointF(x1, waveTop), QPointF(x1, waveBottom));
	}

	// the whole sound: the loudest part of the song under each pixel
	const QVector<real> &amp = fView->Amplitudes();
	if (!amp.isEmpty())
	{
		real loudest = 0; // the loudest moment fills the height, even for a quiet recording
		for (real v : amp)
			loudest = qMax(loudest, v);
		if (loudest <= 0)
			loudest = 1;
		int x0 = 1, x1 = width() - 2;
		QVector<QPointF> upper;
		for (int x = x0; x <= x1; x++)
		{
			double t0 = (x - 1.0) * seconds / (width() - 3), t1 = (x) * seconds / (width() - 3);
			int i0 = qBound(0, int(t0 / seconds * amp.size()), amp.size() - 1);
			int i1 = qBound(i0 + 1, int(t1 / seconds * amp.size()), amp.size());
			real m = 0;
			for (int i = i0; i < i1; i++)
				m = qMax(m, amp.at(i));
			upper << QPointF(x, mid - qMax(0.5, m / loudest * (half - 1)));
		}
		QPolygonF shape;
		for (const QPointF &p : upper)
			shape << p;
		for (int i = upper.size() - 1; i >= 0; i--)
			shape << QPointF(upper[i].x(), 2 * mid - upper[i].y());
		dc.setRenderHint(QPainter::Antialiasing, true);
		dc.setPen(QPen(waveLine, 0.8));
		dc.setBrush(waveFill);
		dc.drawPolygon(shape);
		dc.setRenderHint(QPainter::Antialiasing, false);
		dc.setBrush(Qt::NoBrush);
	}

	// ruler in seconds: a step that leaves room for the labels
	QFont font = dc.font();
	font.setPointSizeF(qMax(6.5, font.pointSizeF() * 0.8));
	dc.setFont(font);
	QFontMetrics fm(font);
	const double steps[] = { 0.5, 1, 2, 5, 10, 15, 30, 60, 120, 300, 600 };
	double pxPerSecond = (width() - 3) / seconds;
	double step = 600;
	for (double s : steps)
	{
		QString widest = seconds >= 60 ? "00:00" : QString::number(int(seconds)) + ".0";
		if (s * pxPerSecond >= fm.horizontalAdvance(widest) + 28) // room between labels
		{
			step = s;
			break;
		}
	}
	dc.setPen(scaleText);
	int minor = (step >= 1 && step != 15) ? 5 : 2; // small ticks between the labels
	for (int k = 0; k * step / minor <= seconds + 1e-9; k++)
	{
		double t = k * step / minor;
		double x = 1.0 + t * pxPerSecond;
		bool major = (k % minor) == 0;
		dc.drawLine(QPointF(x, kRulerHeight), QPointF(x, kRulerHeight - (major ? 5 : 2)));
		if (major)
		{
			QString label;
			if (seconds >= 60)
				label = QString("%1:%2").arg(int(t) / 60).arg(int(t) % 60, 2, 10, QChar('0'));
			else if (step < 1)
				label = QString::number(t, 'f', 1);
			else
				label = QString::number(int(t + 0.5));
			if (k == 0)
				label = (seconds >= 60) ? "0:00" : "0 s"; // the unit, once
			int w = fm.horizontalAdvance(label);
			double lx = qBound(2.0, x + 2, width() - w - 3.0);
			dc.drawText(QPointF(lx, fm.ascent()), label);
		}
	}
	dc.setPen(scaleTick);
	dc.drawLine(1, kRulerHeight + 1, width() - 2, kRulerHeight + 1);

	// part of the song shown in the big view (when it does not show everything)
	QRectF r = VisibleRect();
	if (!r.isEmpty())
	{
		QColor fill = visibleCol;
		fill.setAlpha(fDragging ? 55 : 28);
		dc.fillRect(r, fill);
		dc.setPen(QPen(visibleCol, 1));
		dc.drawRect(r);
	}

	// red cursor, with a small triangle in the ruler
	int cursor = fView->PlayFrame();
	if (cursor >= 0)
	{
		double x = qRound(FrameToX(cursor + 0.5)) + 0.5;
		dc.setRenderHint(QPainter::Antialiasing, true);
		dc.setPen(QPen(cursorCol, 1.5));
		dc.drawLine(QPointF(x, 3), QPointF(x, height() - 2));
		QPolygonF tri;
		tri << QPointF(x - 4, 1) << QPointF(x + 4, 1) << QPointF(x, 6);
		dc.setPen(Qt::NoPen);
		dc.setBrush(cursorCol);
		dc.drawPolygon(tri);
		dc.setRenderHint(QPainter::Antialiasing, false);
		dc.setBrush(Qt::NoBrush);
	}

	dc.setPen(frameCol);
	dc.drawRoundedRect(all, 3, 3);
}

double MiniTimeline::XToFrame(double x) const
{
	LipsyncDoc *doc = fView ? fView->Document() : nullptr;
	int frames = doc ? qMax(1, doc->Duration()) : 1;
	return (x - 1.0) * frames / (double)qMax(1, width() - 3);
}

QRectF MiniTimeline::VisibleRect() const
{
	LipsyncDoc *doc = fView ? fView->Document() : nullptr;
	if (!doc || doc->Duration() <= 0)
		return QRectF();
	double first, last;
	fView->VisibleFrames(first, last);
	if (first <= 0.5 && last >= doc->Duration() - 0.5)
		return QRectF(); // the big view shows everything
	double x0 = FrameToX(first), x1 = qMax(x0 + 2, FrameToX(last));
	int waveTop = 15 + 2, waveBottom = height() - 3;
	return QRectF(x0, waveTop - 1, x1 - x0, waveBottom - waveTop + 2);
}

void MiniTimeline::mousePressEvent(QMouseEvent *event)
{
	QRectF r = VisibleRect();
	// the whole height counts (ruler included): easier to grab
	if (event->button() == Qt::LeftButton && !r.isEmpty() &&
			event->pos().x() >= r.left() - 2 && event->pos().x() <= r.right() + 2)
	{
		double first, last;
		fView->VisibleFrames(first, last);
		fGrabOffset = XToFrame(event->pos().x()) - first;
		fDragging = true;
		setCursor(Qt::ClosedHandCursor);
		update();
	}
}

void MiniTimeline::mouseMoveEvent(QMouseEvent *event)
{
	if (fDragging && fView)
	{
		fView->ScrollToFrame(XToFrame(event->pos().x()) - fGrabOffset);
		onPoll(); // redraw at once
		return;
	}
	QRectF r = VisibleRect();
	if (!r.isEmpty() && event->pos().x() >= r.left() - 2 && event->pos().x() <= r.right() + 2)
		setCursor(Qt::OpenHandCursor);
	else
		unsetCursor();
}

void MiniTimeline::mouseReleaseEvent(QMouseEvent *event)
{
	if (fDragging)
	{
		fDragging = false;
		setCursor(Qt::OpenHandCursor);
		update();
	}
	QWidget::mouseReleaseEvent(event);
}

void MiniTimeline::changeEvent(QEvent *event)
{
	if (event->type() == QEvent::LanguageChange)
		update();
	QWidget::changeEvent(event);
}
