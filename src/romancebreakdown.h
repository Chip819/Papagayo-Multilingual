#ifndef ROMANCEBREAKDOWN_H
#define ROMANCEBREAKDOWN_H

#include <QStringList>

// Spanish and Italian pronunciation for lip-sync.
//
// Both languages are written almost exactly as they are spoken, so a word is
// read with a few spelling rules: it is turned into sounds (same notation as
// frenchbreakdown.h), then each sound gets one of the Preston Blair mouths.
// A word read wrongly can be fixed by hand (right-click on the word) and
// remembered in the personal dictionary.

namespace SpanishBreakdown
{
	QStringList WordToSounds(const QString &word);
	QStringList WordToMouths(const QString &word);
}

namespace ItalianBreakdown
{
	QStringList WordToSounds(const QString &word);
	QStringList WordToMouths(const QString &word);
}

#endif // ROMANCEBREAKDOWN_H
