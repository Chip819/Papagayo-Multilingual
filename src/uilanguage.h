#ifndef UILANGUAGE_H
#define UILANGUAGE_H

#include <QStringList>

// Language of the interface (menus, buttons, messages) - not to be confused
// with the language of a voice, used for the phonetic breakdown.
namespace UiLanguage
{
	QStringList Codes();						// "en", "fr", "es", "it", "de", "uk", "pt_BR", "nl"
	QString NativeName(const QString &code);	// as written in that language: "Deutsch", "Українська"...
	QString TranslatedName(const QString &code);	// in the current interface language: "German", "Allemand"...
	QString Saved();							// the choice kept in the settings ("" = automatic)
	QString Effective();						// the language actually used
	// installs the translations ("" = the language of the computer); every
	// window gets a LanguageChange event and updates its texts
	void Apply(const QString &code);
	void Save(const QString &code);
}

#endif // UILANGUAGE_H
