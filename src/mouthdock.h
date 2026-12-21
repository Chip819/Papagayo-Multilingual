#ifndef MOUTHDOCK_H
#define MOUTHDOCK_H

#include <QObject>
#include <QPoint>
#include <QRect>

class QGroupBox;
class QSplitter;
class QToolButton;
class QLabel;
class QWidget;

// The mouth panel can be detached into a small floating window (its button, a
// double-click on its title, or by dragging its title), and goes back to its place
// when brought over it (the place turns blue) or with a double-click on its title.
// The floating state and position are kept in the settings.
class MouthDock : public QObject
{
	Q_OBJECT
public:
	MouthDock(QGroupBox *group, QWidget *content, QSplitter *splitter, QWidget *mainWindow);

	bool IsFloating() const { return fFloating; }
	void Detach(const QPoint &globalPos = QPoint(), bool dragging = false);
	void Attach();
	void Retranslate();
	void SetMinimumWidth(int width);	// the floating window: not narrower than this
	void Save();
	void Restore();					// (once the main window is shown)
	QWidget *Window() const { return fWindow; }
	QWidget *Highlight() const { return fHighlight; }
	QRect DropZone() const;			// in global coordinates

protected:
	bool eventFilter(QObject *obj, QEvent *event);

private:
	void PlaceButton();
	void DragTo(const QPoint &globalPos);
	void EndDrag(const QPoint &globalPos);

	QGroupBox	*fGroup;
	QWidget		*fContent;
	QSplitter	*fSplitter;
	QWidget		*fMainWindow;
	QWidget		*fWindow;		// the floating window
	QWidget		*fHeader;
	QLabel		*fTitle;
	QToolButton	*fDetachButton;
	QToolButton	*fAttachButton;
	QWidget		*fHighlight;	// the blue place, while the window is dragged over it
	bool		fFloating = false;
	bool		fDragging = false;
	bool		fPressOnTitle = false;
	QPoint		fPressPos;
	QPoint		fDragOffset;
	int			fSlotWidth = 0;
};

#endif // MOUTHDOCK_H
