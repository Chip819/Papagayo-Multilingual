#ifndef UPDATECHECK_H
#define UPDATECHECK_H

#include <QObject>
#include <QString>

class QNetworkAccessManager;
class QWidget;

// Looks on GitHub for a newer version of Papagayo (the latest Release of the project).
// At startup: at most once a day, silently (nothing shown if up to date or offline).
// Help > Check for Updates: always, and says what it found.
class UpdateCheck : public QObject
{
	Q_OBJECT
public:
	UpdateCheck(QWidget *window, const QString &currentVersion);

	void CheckAtStartup();			// (if it is on, and not yet done today)
	void CheckNow();				// asked by the user

	static bool Enabled();
	static void SetEnabled(bool on);
	static int Compare(const QString &a, const QString &b); // <0, 0, >0 ("v3.0.0" == "3.0")
	static QString Url();			// the address asked (PAPAGAYO_UPDATE_URL replaces it, for the tests)
	static QString ReleasesPage();

private:
	void Start(bool manual);
	void Finished(class QNetworkReply *reply, bool manual);
	void Offer(const QString &version, const QString &page, const QString &notes, bool manual);

	QWidget					*fWindow;
	QString					fCurrent;
	QNetworkAccessManager	*fNet;
	bool					fBusy;
};

#endif // UPDATECHECK_H
