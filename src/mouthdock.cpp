#include <QApplication>
#include <QEvent>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QSettings>
#include <QSizeGrip>
#include <QSplitter>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>
#include <QScreen>

#include "mouthdock.h"
#include "theme.h"

static QPoint GlobalPos(QMouseEvent *m)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
	return m->globalPosition().toPoint();
#else
	return m->globalPos();
#endif
}


MouthDock::MouthDock(QGroupBox *group, QWidget *content, QSplitter *splitter, QWidget *mainWindow) :
	QObject(group), fGroup(group), fContent(content), fSplitter(splitter), fMainWindow(mainWindow)
{
	// the button on the frame of the panel, at the top right
	fDetachButton = new QToolButton(fGroup);
	fDetachButton->setObjectName("detachMouthButton");
	fDetachButton->setAutoRaise(true);
	fDetachButton->setIcon(fGroup->style()->standardIcon(QStyle::SP_TitleBarNormalButton));
	fDetachButton->setIconSize(QSize(12, 12));
	fDetachButton->setFixedSize(20, 18);
	connect(fDetachButton, &QToolButton::clicked, this, [this]() { Detach(); });
	fGroup->installEventFilter(this);
	fGroup->setMouseTracking(true);	// (the move cursor over the title)
	fDetachButton->setCursor(Qt::ArrowCursor);

	// the floating window: a title bar (drag it; double-click: back in place), the mouth,
	// and a grip to resize it
	fWindow = new QWidget(fMainWindow, Qt::Tool | Qt::FramelessWindowHint);
	fWindow->setObjectName("mouthWindow");
	fWindow->setAttribute(Qt::WA_StyledBackground);
	QVBoxLayout *v = new QVBoxLayout(fWindow);
	v->setContentsMargins(1, 1, 1, 1);
	v->setSpacing(0);
	fHeader = new QWidget(fWindow);
	fHeader->setObjectName("mouthWindowHeader");
	fHeader->setAttribute(Qt::WA_StyledBackground);
	fHeader->setCursor(Qt::SizeAllCursor);	// grab here to move the window
	QHBoxLayout *h = new QHBoxLayout(fHeader);
	h->setContentsMargins(8, 3, 3, 3);
	fTitle = new QLabel(fHeader);
	fTitle->setObjectName("mouthWindowTitle");
	fAttachButton = new QToolButton(fHeader);
	fAttachButton->setObjectName("attachMouthButton");
	fAttachButton->setAutoRaise(true);
	fAttachButton->setCursor(Qt::ArrowCursor);
	fAttachButton->setIcon(fGroup->style()->standardIcon(QStyle::SP_TitleBarMaxButton));
	fAttachButton->setIconSize(QSize(12, 12));
	fAttachButton->setFixedSize(22, 20);
	connect(fAttachButton, &QToolButton::clicked, this, [this]() { Attach(); });
	h->addWidget(fTitle, 1);
	h->addWidget(fAttachButton);
	v->addWidget(fHeader);
	QWidget *body = new QWidget(fWindow);
	body->setObjectName("mouthWindowBody");
	QVBoxLayout *b = new QVBoxLayout(body);
	b->setContentsMargins(6, 6, 6, 0);
	v->addWidget(body, 1);
	QSizeGrip *grip = new QSizeGrip(fWindow);
	v->addWidget(grip, 0, Qt::AlignBottom | Qt::AlignRight);
	fHeader->installEventFilter(this);
	fTitle->installEventFilter(this);

	fHighlight = new QWidget(fSplitter->window());
	fHighlight->setObjectName("mouthDropZone");
	fHighlight->setAttribute(Qt::WA_TransparentForMouseEvents);
	fHighlight->setStyleSheet("QWidget#mouthDropZone { background: rgba(42, 120, 220, 70); border: 2px dashed #2a78dc; border-radius: 6px; }");
	fHighlight->hide();

	Retranslate();
	PlaceButton();
}

void MouthDock::Retranslate()
{
	fTitle->setText(fGroup->title().isEmpty() ? tr("Mouth") : fGroup->title());
	fDetachButton->setToolTip(tr("Detach the mouth into its own window (or drag its title)"));
	fAttachButton->setToolTip(tr("Put the mouth back in its place (or drag it there, or double-click the title)"));
	bool dark = Theme::IsDark();
	fWindow->setStyleSheet(QString("QWidget#mouthWindow { border: 1px solid %1; background: palette(window); }"
								   "QWidget#mouthWindowHeader { background: %2; }"
								   "QLabel#mouthWindowTitle { color: %3; }")
						   .arg(dark ? "#5b8ac8" : "#4a78b5", dark ? "#2e3a4c" : "#e1eaf6", dark ? "#9cc0f0" : "#2a4f86"));
}

void MouthDock::SetMinimumWidth(int width)
{
	// (the window adds its border and the margins around the picture)
	fWindow->setMinimumWidth(width);
	if (fWindow->width() < width)
		fWindow->resize(width, fWindow->height());
}

void MouthDock::PlaceButton()
{
	fDetachButton->move(fGroup->width() - fDetachButton->width() - 6, 0);
	fDetachButton->raise();
}

QRect MouthDock::DropZone() const
{
	// the place of the mouth: the right end of the panels under the waveform
	QRect r(fSplitter->mapToGlobal(QPoint(0, 0)), fSplitter->size());
	int w = qBound(120, fSlotWidth > 0 ? fSlotWidth : r.width() / 4, r.width() / 2);
	r.setLeft(r.right() - w);
	return r;
}

void MouthDock::Detach(const QPoint &globalPos, bool dragging)
{
	if (fFloating)
		return;
	fSlotWidth = fGroup->width();
	QSize size(qMax(220, fGroup->width()), qMax(240, fGroup->height()));
	fGroup->layout()->removeWidget(fContent);
	fWindow->findChild<QWidget *>("mouthWindowBody")->layout()->addWidget(fContent);
	fGroup->hide();
	fFloating = true;
	fWindow->resize(size);
	QPoint pos = globalPos.isNull() ? fGroup->mapToGlobal(QPoint(-30, -40)) : globalPos;
	if (dragging)
	{
		fDragOffset = QPoint(qMin(60, size.width() / 3), fHeader->sizeHint().height() / 2);
		pos -= fDragOffset;
	}
	fWindow->move(pos);
	fWindow->show();
	fWindow->raise();
	fGroup->unsetCursor();
	if (dragging)
	{
		fDragging = true;
		fHeader->setCursor(Qt::SizeAllCursor);
		fHeader->grabMouse();
	}
}

void MouthDock::Attach()
{
	if (!fFloating)
		return;
	if (fDragging)
	{
		fHeader->releaseMouse();
		fDragging = false;
	}
	fHighlight->hide();
	fWindow->hide();
	fWindow->findChild<QWidget *>("mouthWindowBody")->layout()->removeWidget(fContent);
	fGroup->layout()->addWidget(fContent);
	fContent->show();
	fFloating = false;
	fGroup->show();
	// the panel gets back its width
	QList<int> s = fSplitter->sizes();
	int last = s.size() - 1, w = fSlotWidth > 0 ? fSlotWidth : 220;
	if (s.size() >= 2)
	{
		int total = 0;
		for (int x : s)
			total += x;
		s[last] = w;
		int rest = total - w, before = 0;
		for (int i = 0; i < last; i++)
			before += s[i];
		for (int i = 0; i < last; i++)
			s[i] = before > 0 ? s[i] * rest / before : rest / last;
		fSplitter->setSizes(s);
	}
	PlaceButton();
}

void MouthDock::DragTo(const QPoint &globalPos)
{
	fWindow->move(globalPos - fDragOffset);
	QRect zone = DropZone();
	if (zone.contains(globalPos))
	{
		QWidget *top = fHighlight->parentWidget();
		fHighlight->setGeometry(QRect(top->mapFromGlobal(zone.topLeft()), zone.size()));
		fHighlight->raise();
		fHighlight->show();
	}
	else
		fHighlight->hide();
}

void MouthDock::EndDrag(const QPoint &globalPos)
{
	fDragging = false;
	fHeader->setCursor(Qt::SizeAllCursor);
	fHeader->releaseMouse();
	fHighlight->hide();
	if (DropZone().contains(globalPos))
		Attach();
}

bool MouthDock::eventFilter(QObject *obj, QEvent *event)
{
	if (obj == fGroup)
	{
		if (event->type() == QEvent::Resize || event->type() == QEvent::Show)
			PlaceButton();
		QMouseEvent *m = dynamic_cast<QMouseEvent *>(event);
		int titleHeight = fGroup->fontMetrics().height() + 6;
		if (m && event->type() == QEvent::MouseButtonPress && m->button() == Qt::LeftButton)
		{
			fPressOnTitle = m->pos().y() < titleHeight;
			fPressPos = GlobalPos(m);
		}
		else if (m && event->type() == QEvent::MouseMove && fPressOnTitle && (m->buttons() & Qt::LeftButton)
				 && (GlobalPos(m) - fPressPos).manhattanLength() > QApplication::startDragDistance())
		{
			fPressOnTitle = false;
			Detach(GlobalPos(m), true);
			return true;
		}
		else if (m && event->type() == QEvent::MouseButtonRelease)
			fPressOnTitle = false;
		if (m && event->type() == QEvent::MouseMove && !(m->buttons() & Qt::LeftButton))
		{
			// the move cursor (4 arrows) over the title: grab here to detach the mouth
			if (m->pos().y() < titleHeight)
				fGroup->setCursor(Qt::SizeAllCursor);
			else
				fGroup->unsetCursor();
		}
		if (event->type() == QEvent::Leave)
			fGroup->unsetCursor();
		else if (m && event->type() == QEvent::MouseButtonDblClick && m->pos().y() < titleHeight)
		{
			Detach();
			return true;
		}
	}
	else if (obj == fHeader || obj == fTitle)
	{
		QMouseEvent *m = dynamic_cast<QMouseEvent *>(event);
		if (!m)
			return false;
		QPoint g = GlobalPos(m);
		if (event->type() == QEvent::MouseButtonPress && m->button() == Qt::LeftButton)
		{
			fDragging = true;
			fDragOffset = g - fWindow->pos();
			fHeader->setCursor(Qt::SizeAllCursor);
			return true;
		}
		if (event->type() == QEvent::MouseMove && fDragging)
		{
			DragTo(g);
			return true;
		}
		if (event->type() == QEvent::MouseButtonRelease && fDragging && m->button() == Qt::LeftButton)
		{
			EndDrag(g);
			return true;
		}
		if (event->type() == QEvent::MouseButtonDblClick)
		{
			fDragging = false;
			Attach();
			return true;
		}
	}
	return false;
}

void MouthDock::Save()
{
	QSettings settings;
	settings.setValue("layout/mouthFloating", fFloating);
	if (fFloating)
		settings.setValue("layout/mouthWindow", QRect(fWindow->pos(), fWindow->size()));
	settings.setValue("layout/mouthWidth", fFloating ? fSlotWidth : fGroup->width());
}

void MouthDock::Restore()
{
	QSettings settings;
	fSlotWidth = settings.value("layout/mouthWidth", 0).toInt();
	if (!settings.value("layout/mouthFloating", false).toBool())
		return;
	QRect r = settings.value("layout/mouthWindow").toRect();
	int slot = fSlotWidth;
	Detach();
	fSlotWidth = slot;
	// on a screen that is still there
	if (r.isValid() && QGuiApplication::screenAt(r.center()))
		fWindow->setGeometry(r);
}
