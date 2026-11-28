#include <QDesktopServices>
#include <QEvent>
#include <QFile>
#include <QHBoxLayout>
#include <QListWidget>
#include <QRegularExpression>
#include <QScrollBar>
#include <QSplitter>
#include <QTextBrowser>
#include <QUrl>

#include "helpwindow.h"
#include "uilanguage.h"

HelpWindow::HelpWindow(QWidget *parent)
	: QWidget(parent, Qt::Window)
{
	setObjectName("helpWindow");
	resize(1150, 780);
	fChapters = new QListWidget(this);
	fChapters->setObjectName("helpChapters");
	fChapters->setMinimumWidth(200);
	fChapters->setWordWrap(true); // long chapter titles on two lines
	fChapters->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	fChapters->setStyleSheet("QListWidget { border: 1px solid #4a78b5; border-radius: 3px; padding: 4px; }"
							 "QListWidget::item { padding: 5px 4px; }"
							 "QListWidget::item:selected { background: #dbe6f5; color: #1d3f73; }");
	fPage = new QTextBrowser(this);
	fPage->setObjectName("helpPage");
	fPage->setOpenLinks(false); // chapters inside, web links in the browser
	fPage->setStyleSheet("QTextBrowser { border: 1px solid #4a78b5; border-radius: 3px; }");
	QSplitter *split = new QSplitter(this);
	split->addWidget(fChapters);
	split->addWidget(fPage);
	split->setStretchFactor(1, 1);
	split->setSizes(QList<int>() << 250 << 850);
	QHBoxLayout *layout = new QHBoxLayout(this);
	layout->setContentsMargins(8, 8, 8, 8);
	layout->addWidget(split);
	connect(fChapters, &QListWidget::itemClicked, this, &HelpWindow::onChapterClicked);
	connect(fPage, &QTextBrowser::anchorClicked, this, &HelpWindow::onAnchorClicked);
	Load();
}

QString HelpWindow::PagePath() const
{
	return fPagePath;
}

// the page of the interface language (English if there is none)
void HelpWindow::Load()
{
	QString lang = UiLanguage::Effective();
	fPagePath = ":/help/" + lang + "/tutorial.html";
	if (!QFile::exists(fPagePath))
		fPagePath = ":/help/en/tutorial.html";
	QFile file(fPagePath);
	QString html;
	if (file.open(QIODevice::ReadOnly))
		html = QString::fromUtf8(file.readAll());
	setWindowTitle(QRegularExpression("<title>(.*)</title>").match(html).captured(1));
	fPage->setSearchPaths(QStringList() << ":/help/" + lang << ":/help/en");
	fPage->setHtml(html);

	// the chapters: the <h2 id="..."> of the page
	fChapters->clear();
	QRegularExpression heading("<h2 id=\"([^\"]+)\">(.*?)</h2>");
	QRegularExpressionMatchIterator it = heading.globalMatch(html);
	while (it.hasNext())
	{
		QRegularExpressionMatch m = it.next();
		QString title = m.captured(2);
		title.remove(QRegularExpression("<[^>]*>"));
		QListWidgetItem *item = new QListWidgetItem(title, fChapters);
		item->setData(Qt::UserRole, m.captured(1));
	}
}

void HelpWindow::ShowChapter(const QString &id)
{
	show();
	raise();
	activateWindow();
	if (id.isEmpty())
		return;
	fPage->scrollToAnchor(id);
	for (int i = 0; i < fChapters->count(); i++)
		if (fChapters->item(i)->data(Qt::UserRole).toString() == id)
			fChapters->setCurrentRow(i);
}

void HelpWindow::onChapterClicked(QListWidgetItem *item)
{
	fPage->scrollToAnchor(item->data(Qt::UserRole).toString());
}

void HelpWindow::onAnchorClicked(const QUrl &url)
{
	if (url.scheme().startsWith("http"))
		QDesktopServices::openUrl(url);
	else if (!url.fragment().isEmpty())
		ShowChapter(url.fragment());
}

void HelpWindow::changeEvent(QEvent *event)
{
	if (event->type() == QEvent::LanguageChange)
	{
		int scroll = fPage->verticalScrollBar()->value();
		Load(); // the tutorial in the new language
		fPage->verticalScrollBar()->setValue(scroll);
	}
	QWidget::changeEvent(event);
}
