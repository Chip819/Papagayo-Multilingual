#ifndef PERSONALDICTIONARY_H
#define PERSONALDICTIONARY_H

#include <QString>
#include <QStringList>
#include <QList>

// The user's own pronunciations, shared by all projects and looked up before
// the built-in dictionary (English) or rules (French).
//
// Stored as a UTF-8 text file in the user's application data folder
// (Windows: %APPDATA%\Lost Marble\Papagayo\personal_dictionary.txt), one word
// per line:   language <tab> word <tab> mouths
//      e.g.   FR	xlights	etc E L AI etc etc
// Lines starting with # are comments.
namespace PersonalDictionary
{
	struct Entry
	{
		QString language;	// "EN", "FR", "ES" or "IT"
		QString word;		// as typed (the lookup ignores case and punctuation)
		QStringList mouths;	// Preston Blair mouths
	};

	QString FilePath();
	void SetFilePath(const QString &path); // (for tests)

	// the lookup key of a word: lower case, without surrounding punctuation
	QString Key(const QString &word);

	// the mouths that can be used: AI O E U L WQ MBP FV etc rest
	QStringList ValidMouths();
	// normalizes the spelling of a mouth ("mbp" -> "MBP"); empty if it is not a valid mouth
	QString NormalizeMouth(const QString &mouth);

	bool Lookup(const QString &language, const QString &word, QStringList &mouths);
	QList<Entry> Entries();
	bool Set(const QString &language, const QString &word, const QStringList &mouths);	// adds or replaces, then saves
	bool Remove(const QString &language, const QString &word);								// then saves
	bool ReplaceAll(const QList<Entry> &entries);											// then saves
	void Reload();
}

#endif // PERSONALDICTIONARY_H
