#ifndef FRENCHBREAKDOWN_H
#define FRENCHBREAKDOWN_H

#include <QStringList>

// French pronunciation for lip-sync.
//
// French spelling is regular enough to be read with rules (instead of a huge
// dictionary like the English CMU dictionary): a word is first turned into
// French sounds, then each sound is given one of the 10 Preston Blair mouths.
// The result is an approximation meant for animation; a word read wrongly can
// always be fixed by hand (right-click on the word).
//
// Sound notation (simplified SAMPA):
//   vowels   a (patte)  e (été)  E (mère)  i (lit)  o (eau, porte)  u (loup)
//            y (lune)  2 (deux)  9 (peur)  @ (le)
//   nasals   a~ (an, en)  e~ (vin, pain)  o~ (bon)  9~ (brun)
//   glides   j (pied, fille)  w (oui, roi)  H (lui)
//   others   p b m f v t d n k g s z S (chat) Z (jour) l R N (agneau)

namespace FrenchBreakdown
{
	// French sounds of one word (punctuation is ignored)
	QStringList WordToSounds(const QString &word);

	// Preston Blair mouth (AI, O, E, U, L, WQ, MBP, FV, etc) of one sound
	QString SoundToMouth(const QString &sound);

	// both steps at once: word -> mouths
	QStringList WordToMouths(const QString &word);

	// Liaison: the silent final consonant of a word that is pronounced because
	// the next word starts with a vowel ("les amis" = lé-z-amis).
	// Returns the sound to add at the end of the word ("z", "t", "n", "p", "R",
	// "v"), or an empty string when there is no liaison.
	// Only the liaisons that are always made are applied (after les, des, un,
	// on, nous, vous, ils, elles, est, très, dans, petit, deux ...), never
	// after a punctuation mark, before "et", or before an aspirated h (le héros).
	QString LiaisonSound(const QString &word, const QString &nextWord);
}

#endif // FRENCHBREAKDOWN_H
