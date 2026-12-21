#include "mainwindow.h"
#include <QApplication>
#include <QFile>
#include <QTimer>
#include "uilanguage.h"
#include "theme.h"

int main(int argc, char *argv[])
{
	QApplication a(argc, argv);

	a.setApplicationName("Papagayo");
	a.setOrganizationName("Lost Marble");
	a.setOrganizationDomain("lostmarble.com");

	QCoreApplication::setAttribute(Qt::AA_DontShowIconsInMenus, true);

	// language of the interface: the one chosen in View > Interface Language,
	// or the language of the computer
	UiLanguage::Apply(UiLanguage::Saved());
	// light or dark (View > Theme)
	Theme::Apply(Theme::Saved());

	MainWindow w;
	w.show();

	const QStringList arguments = a.arguments();
	if (arguments.size() > 1 && QFile::exists(arguments.last()))
	{
		w.OpenFile(arguments.last());
	}
	else // no file given: offer the last project, once the window is shown
		QTimer::singleShot(0, &w, [&w]() { w.OfferLastProject(); });

	return a.exec();
}
