#include "updatecheck.h"

#include <QCheckBox>
#include <QDate>
#include <QDesktopServices>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QTimer>
#include <QUrl>
#include <QWidget>

// the project on GitHub: its Releases give the versions
static const char *kProject = "Chip819/Papagayo-Multilingual";

UpdateCheck::UpdateCheck(QWidget *window, const QString &currentVersion)
	: QObject(window), fWindow(window), fCurrent(currentVersion), fNet(new QNetworkAccessManager(this)), fBusy(false)
{
}

bool UpdateCheck::Enabled()
{
	return QSettings().value("updates/check", true).toBool();
}

void UpdateCheck::SetEnabled(bool on)
{
	QSettings().setValue("updates/check", on);
}

QString UpdateCheck::Url()
{
	QString test = qEnvironmentVariable("PAPAGAYO_UPDATE_URL");
	if (!test.isEmpty())
		return test;
	return QString("https://api.github.com/repos/%1/releases/latest").arg(kProject);
}

QString UpdateCheck::ReleasesPage()
{
	return QString("https://github.com/%1/releases/latest").arg(kProject);
}

// compares version numbers part by part: "v3.0.0" == "3.0" < "3.0.1" < "3.1" < "10.0"
int UpdateCheck::Compare(const QString &a, const QString &b)
{
	auto parts = [](const QString &v) {
		QList<int> list;
		QRegularExpressionMatch m = QRegularExpression("(\\d+(?:\\.\\d+)*)").match(v);
		if (m.hasMatch())
			for (const QString &p : m.captured(1).split('.'))
				list << p.toInt();
		return list;
	};
	QList<int> x = parts(a), y = parts(b);
	for (int i = 0; i < qMax(x.size(), y.size()); i++)
	{
		int p = i < x.size() ? x[i] : 0, q = i < y.size() ? y[i] : 0;
		if (p != q)
			return p < q ? -1 : 1;
	}
	return 0;
}

void UpdateCheck::CheckAtStartup()
{
	if (!Enabled())
		return;
	QString today = QDate::currentDate().toString(Qt::ISODate);
	if (QSettings().value("updates/lastCheck").toString() == today)
		return; // (once a day is enough)
	// a few seconds after the start: the window and the last project come first
	QTimer::singleShot(qEnvironmentVariableIsSet("PAPAGAYO_UPDATE_URL") ? 100 : 4000, this, [this]() { Start(false); });
}

void UpdateCheck::CheckNow()
{
	Start(true);
}

void UpdateCheck::Start(bool manual)
{
	if (fBusy)
		return;
	fBusy = true;
	QNetworkRequest request{QUrl(Url())};
	request.setRawHeader("User-Agent", QString("Papagayo/%1").arg(fCurrent).toUtf8()); // (GitHub asks for one)
	request.setRawHeader("Accept", "application/vnd.github+json");
	request.setTransferTimeout(15000);
	QNetworkReply *reply = fNet->get(request);
	connect(reply, &QNetworkReply::finished, this, [this, reply, manual]() { Finished(reply, manual); });
}

void UpdateCheck::Finished(QNetworkReply *reply, bool manual)
{
	fBusy = false;
	reply->deleteLater();
	QByteArray data = reply->readAll();
	QJsonObject release = QJsonDocument::fromJson(data).object();
	QString tag = release.value("tag_name").toString();
	if (reply->error() != QNetworkReply::NoError || tag.isEmpty())
	{ // offline, GitHub not answering, or no Release yet
		if (manual)
			QMessageBox::warning(fWindow, tr("Check for Updates"),
								 tr("Could not find out whether a new version is available.\n"
									"Check the Internet connection, or look on the Papagayo page:\n%1")
									 .arg(ReleasesPage()));
		return;
	}
	QSettings().setValue("updates/lastCheck", QDate::currentDate().toString(Qt::ISODate));
	QString page = release.value("html_url").toString();
	if (page.isEmpty())
		page = ReleasesPage();
	if (Compare(tag, fCurrent) > 0)
	{
		if (!manual && QSettings().value("updates/skip").toString() == tag)
			return; // "Skip This Version"
		Offer(tag, page, release.value("body").toString(), manual);
	}
	else if (manual)
		QMessageBox::information(fWindow, tr("Check for Updates"),
								 tr("Papagayo is up to date (version %1).").arg(fCurrent));
}

void UpdateCheck::Offer(const QString &version, const QString &page, const QString &notes, bool manual)
{
	QString shown = version;
	shown.remove(QRegularExpression("^[vV]"));
	QMessageBox box(fWindow);
	box.setObjectName("updateBox");
	box.setIcon(QMessageBox::Information);
	box.setWindowTitle(tr("New Version of Papagayo"));
	box.setText(tr("Papagayo %1 is available. You have version %2.").arg(shown, fCurrent));
	box.setInformativeText(tr("Download it from the Papagayo page? Your projects and settings are kept."));
	if (!notes.trimmed().isEmpty())
		box.setDetailedText(notes.trimmed()); // (what is new, as written on GitHub)
	QPushButton *download = box.addButton(tr("Download"), QMessageBox::AcceptRole);
	download->setObjectName("updateDownload");
	QPushButton *later = box.addButton(tr("Later"), QMessageBox::RejectRole);
	later->setObjectName("updateLater");
	QPushButton *skip = box.addButton(tr("Skip This Version"), QMessageBox::DestructiveRole);
	skip->setObjectName("updateSkip");
	QCheckBox *atStart = new QCheckBox(tr("Check for updates when Papagayo starts"));
	atStart->setChecked(Enabled());
	box.setCheckBox(atStart);
	box.setDefaultButton(download);
	box.exec();
	SetEnabled(atStart->isChecked());
	if (box.clickedButton() == download)
	{
		if (!qEnvironmentVariableIsSet("PAPAGAYO_NO_BROWSER"))
			QDesktopServices::openUrl(QUrl(page));
	}
	else if (box.clickedButton() == skip)
		QSettings().setValue("updates/skip", version);
	Q_UNUSED(manual);
}
