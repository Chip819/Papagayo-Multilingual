#ifndef HELPWINDOW_H
#define HELPWINDOW_H

#include <QWidget>

class QListWidget;
class QListWidgetItem;
class QTextBrowser;

// The tutorial (Help > Tutorial, F1): a list of chapters on the left and the
// page on the right. The pages and their screenshots are built into the
// program, one set per interface language; the window follows the language.
class HelpWindow : public QWidget
{
	Q_OBJECT

public:
	explicit HelpWindow(QWidget *parent = nullptr);
	void ShowChapter(const QString &id = QString()); // shows the window (at a chapter)
	QString PagePath() const; // the page shown (for the tests)

protected:
	void changeEvent(QEvent *event);

private slots:
	void onChapterClicked(QListWidgetItem *item);
	void onAnchorClicked(const QUrl &url);

private:
	void Load();

	QListWidget		*fChapters;
	QTextBrowser	*fPage;
	QString			fPagePath;
};

#endif // HELPWINDOW_H
