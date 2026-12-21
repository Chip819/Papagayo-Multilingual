#ifndef HELPWINDOW_H
#define HELPWINDOW_H

#include <QString>

class QWidget;

// The user guide (Help > User Guide, F1): a PDF per interface language, built into
// the program. It is copied once into the settings folder of Papagayo, then opened
// in the default web browser of the system (or, failing that, the default PDF reader).
namespace UserGuide
{
	QString ResourcePath(const QString &lang);	// ":/guide/Papagayo-guide-<lang>.pdf" (English if none)
	QString LocalFile(const QString &lang);		// the PDF on disk, written or refreshed if needed
	QString DefaultBrowser();					// the program of the default web browser ("" if unknown)
	bool Open(QWidget *parent);					// opens the guide of the interface language
	QString LastOpened();						// the file of the last Open (for the tests)
}

#endif // HELPWINDOW_H
