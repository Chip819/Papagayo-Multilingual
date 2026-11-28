#include <QCoreApplication>
#include <QDir>
#include <QLibraryInfo>
#include <QLocale>
#include <QSettings>
#include <QTranslator>

#include "uilanguage.h"

namespace
{
QTranslator *gAppTranslator = nullptr;
QTranslator *gQtTranslator = nullptr;
QString gEffective = "en";

// the closest available language for a locale name ("fr_CA" -> "fr", "pt_PT" -> "pt_BR")
QString BestMatch(const QString &localeName)
{
	QString name = localeName;
	name.replace('-', '_');
	if (UiLanguage::Codes().contains(name))
		return name;
	QString base = name.section('_', 0, 0).toLower();
	for (const QString &code : UiLanguage::Codes())
		if (code.section('_', 0, 0) == base)
			return code;
	return "en";
}
}

QStringList UiLanguage::Codes()
{
	return QStringList() << "en" << "fr" << "es" << "it" << "de" << "uk" << "pt_BR" << "nl";
}

QString UiLanguage::NativeName(const QString &code)
{
	if (code == "fr") return QString::fromUtf8("Français");
	if (code == "es") return QString::fromUtf8("Español");
	if (code == "it") return QString::fromUtf8("Italiano");
	if (code == "de") return QString::fromUtf8("Deutsch");
	if (code == "uk") return QString::fromUtf8("Українська");
	if (code == "pt_BR") return QString::fromUtf8("Português (Brasil)");
	if (code == "nl") return QString::fromUtf8("Nederlands");
	return QString("English");
}

QString UiLanguage::TranslatedName(const QString &code)
{
	if (code == "fr") return QCoreApplication::translate("UiLanguage", "French");
	if (code == "es") return QCoreApplication::translate("UiLanguage", "Spanish");
	if (code == "it") return QCoreApplication::translate("UiLanguage", "Italian");
	if (code == "de") return QCoreApplication::translate("UiLanguage", "German");
	if (code == "uk") return QCoreApplication::translate("UiLanguage", "Ukrainian");
	if (code == "pt_BR") return QCoreApplication::translate("UiLanguage", "Portuguese (Brazil)");
	if (code == "nl") return QCoreApplication::translate("UiLanguage", "Dutch");
	return QCoreApplication::translate("UiLanguage", "English");
}

QString UiLanguage::Saved()
{
	return QSettings().value("interfaceLanguage").toString();
}

void UiLanguage::Save(const QString &code)
{
	QSettings().setValue("interfaceLanguage", code);
}

QString UiLanguage::Effective()
{
	return gEffective;
}

void UiLanguage::Apply(const QString &code)
{
	QString lang = code.isEmpty() ? BestMatch(QLocale::system().name()) : BestMatch(code);
	if (gAppTranslator)
	{
		QCoreApplication::removeTranslator(gAppTranslator);
		delete gAppTranslator;
		gAppTranslator = nullptr;
	}
	if (gQtTranslator)
	{
		QCoreApplication::removeTranslator(gQtTranslator);
		delete gQtTranslator;
		gQtTranslator = nullptr;
	}
	gEffective = lang;
	if (lang != "en")
	{
		// Papagayo's own texts are built into the program
		gAppTranslator = new QTranslator;
		if (gAppTranslator->load(":/translations/papagayo_" + lang + ".qm"))
			QCoreApplication::installTranslator(gAppTranslator);
		// Qt's standard buttons and dialogs (Yes, No, Cancel, Open...): next to the
		// program once deployed (windeployqt), or in the Qt installation
		gQtTranslator = new QTranslator;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
		QString qtPath = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
#else
		QString qtPath = QLibraryInfo::location(QLibraryInfo::TranslationsPath);
#endif
		QString localPath = QCoreApplication::applicationDirPath() + "/translations";
		if (gQtTranslator->load("qtbase_" + lang, localPath) || gQtTranslator->load("qtbase_" + lang, qtPath))
			QCoreApplication::installTranslator(gQtTranslator);
	}
	// (installing or removing a translator sends LanguageChange to every window)
}
