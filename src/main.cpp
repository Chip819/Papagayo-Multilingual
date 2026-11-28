#include "mainwindow.h"
#include <QApplication>
#include <QFile>
#include "uilanguage.h"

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

	MainWindow w;
	w.show();

	const QStringList arguments = a.arguments();
	if (arguments.size() > 1 && QFile::exists(arguments.last()))
	{
		w.OpenFile(arguments.last());
	}

	return a.exec();
}
