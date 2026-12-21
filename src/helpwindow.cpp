#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QProcess>
#include <QStandardPaths>
#include <QUrl>
#include <QWidget>

#ifdef Q_OS_WIN
#include <windows.h>
#include <shlwapi.h>
#endif

#include "helpwindow.h"
#include "uilanguage.h"

static QString gLastOpened;

QString UserGuide::ResourcePath(const QString &lang)
{
	QString path = ":/guide/Papagayo-guide-" + lang + ".pdf";
	if (!QFile::exists(path))
		path = ":/guide/Papagayo-guide-en.pdf";
	return path;
}

// the PDF goes into the settings folder (%APPDATA%\Lost Marble\Papagayo\guide on Windows),
// written again when the one built into this version of Papagayo is different
QString UserGuide::LocalFile(const QString &lang)
{
	QString res = ResourcePath(lang);
	QFile in(res);
	if (!in.open(QIODevice::ReadOnly))
		return QString();
	QByteArray data = in.readAll();
	QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/guide";
	QDir().mkpath(dir);
	QString path = dir + "/" + QFileInfo(res).fileName();
	QFile out(path);
	if (out.open(QIODevice::ReadOnly))
	{
		bool same = out.size() == data.size() && out.readAll() == data;
		out.close();
		if (same)
			return path;
	}
	if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate))
		return QString();
	out.write(data);
	out.close();
	return path;
}

// the program that opens web pages (http), as chosen by the user in Windows
QString UserGuide::DefaultBrowser()
{
#ifdef Q_OS_WIN
	wchar_t exe[MAX_PATH * 2];
	DWORD size = sizeof(exe) / sizeof(exe[0]);
	if (SUCCEEDED(AssocQueryStringW(ASSOCF_IS_PROTOCOL, ASSOCSTR_EXECUTABLE, L"https", L"open", exe, &size)))
	{
		QString path = QString::fromWCharArray(exe);
		if (QFileInfo(path).isExecutable())
			return path;
	}
#endif
	return QString();
}

bool UserGuide::Open(QWidget *parent)
{
	QString lang = UiLanguage::Effective();
	QString path = LocalFile(lang);
	gLastOpened = path;
	if (path.isEmpty())
	{
		QMessageBox::warning(parent, "Papagayo", QObject::tr("The user guide could not be opened."));
		return false;
	}
	if (qEnvironmentVariableIsSet("PAPAGAYO_NO_BROWSER")) // (for the tests)
		return true;
	QString url = QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded);
	QString browser = DefaultBrowser();
	if (!browser.isEmpty() && QProcess::startDetached(browser, QStringList() << url))
		return true;
	if (QDesktopServices::openUrl(QUrl::fromLocalFile(path))) // the default PDF reader
		return true;
	QMessageBox::warning(parent, "Papagayo", QObject::tr("The user guide could not be opened."));
	return false;
}

QString UserGuide::LastOpened()
{
	return gLastOpened;
}
