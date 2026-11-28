#include <QHash>

#include "romancebreakdown.h"
#include "frenchbreakdown.h"

// Sounds use the notation of frenchbreakdown.h, so that the same table of
// mouths is used for every language:
//   vowels a e i o u, glides j (the i of "bien", "piede") and w (the u of
//   "bueno", "buono"), p b m (MBP), f v (FV), l (L), others: etc.

namespace
{

// lower case, accents of stressed vowels removed, only letters kept;
// `accented` (optional) tells which letters had an accent
QString Clean(const QString &word, bool keepDiaeresis, QList<bool> *accented = nullptr)
{
	QString w = word.toLower();
	QString out;
	for (int i = 0; i < w.length(); i++)
	{
		QChar c = w.at(i);
		QChar before = c;
		switch (c.unicode())
		{
		case 0x00E1: case 0x00E0: c = 'a'; break;		// á à
		case 0x00E9: case 0x00E8: c = 'e'; break;		// é è
		case 0x00ED: case 0x00EC: case 0x00EE: c = 'i'; break;	// í ì î
		case 0x00F3: case 0x00F2: c = 'o'; break;		// ó ò
		case 0x00FA: case 0x00F9: c = 'u'; break;		// ú ù
		case 0x00FC: if (!keepDiaeresis) c = 'u'; break;	// ü (Spanish: pingüino)
		default: break;
		}
		if (c.isLetter())
		{
			out += c;
			if (accented)
				*accented << (c != before && before != QChar(0x00FC));
		}
	}
	return out;
}

bool IsVowel(QChar c)
{
	return QString::fromUtf8("aeiouü").contains(c);
}

QChar At(const QString &w, int i)
{
	return (i >= 0 && i < w.length()) ? w.at(i) : QChar();
}

QStringList ToMouths(const QStringList &sounds)
{
	QStringList mouths;
	for (int i = 0; i < sounds.size(); i++)
		mouths << FrenchBreakdown::SoundToMouth(sounds.at(i));
	return mouths;
}

// a weak vowel (i, u) next to another vowel, without an accent, is a glide
bool IsGlide(const QString &w, int i)
{
	QChar c = At(w, i);
	if (c != 'i' && c != 'u')
		return false;
	return IsVowel(At(w, i + 1)) && At(w, i + 1) != c;
}

} // namespace

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Spanish

QStringList SpanishBreakdown::WordToSounds(const QString &word)
{
	// an accented í or ú is a full vowel, never a glide (día, río, país, Raúl)
	QList<bool> accented;
	QString w = Clean(word, true, &accented);
	if (w.isEmpty())
		return QStringList();

	static QHash<QString, QStringList> exceptions;
	if (exceptions.isEmpty())
	{
		exceptions.insert("y", QStringList() << "i");
		exceptions.insert("muy", QStringList() << "m" << "w" << "i");
		exceptions.insert("hoy", QStringList() << "o" << "i");
		exceptions.insert("rey", QStringList() << "R" << "e" << "i");
		exceptions.insert("ley", QStringList() << "l" << "e" << "i");
		exceptions.insert("soy", QStringList() << "s" << "o" << "i");
		exceptions.insert("voy", QStringList() << "b" << "o" << "i");
		exceptions.insert("estoy", QStringList() << "e" << "s" << "t" << "o" << "i");
		exceptions.insert("hay", QStringList() << "a" << "i");
	}
	if (exceptions.contains(w))
		return exceptions.value(w);

	QStringList s;
	for (int i = 0; i < w.length(); i++)
	{
		QChar c = w.at(i), n = At(w, i + 1);
		bool stressed = accented.value(i, false);
		switch (c.unicode())
		{
		case 'a': case 'e': case 'o':
			s << QString(c); break;
		case 'i':
			s << ((!stressed && IsGlide(w, i)) ? "j" : "i"); break;
		case 'u':
			s << ((!stressed && IsGlide(w, i)) ? "w" : "u"); break;
		case 0x00FC: // ü: pingüino, vergüenza
			s << "w"; break;
		case 'y':
			if (IsVowel(n)) s << "j";			// yo, mayo
			else s << "i";						// final y after a consonant (rare)
			break;
		case 'h':
			break;								// silent (ch is handled with c)
		case 'c':
			if (n == 'h') { s << "S"; i++; }	// ch
			else if (n == 'e' || n == 'i') s << "s";
			else s << "k";
			break;
		case 'q':
			s << "k";
			if (n == 'u') i++;					// que, qui: the u is silent
			break;
		case 'g':
			if (n == 'e' || n == 'i') s << "k";	// gente (jota sound)
			else
			{
				s << "g";
				if (n == 'u' && (At(w, i + 2) == 'e' || At(w, i + 2) == 'i'))
					i++;						// guerra, guitarra: silent u
			}
			break;
		case 'j':
			s << "k"; break;					// jota: back of the throat
		case 'l':
			if (n == 'l') { s << "j"; i++; }	// ll
			else s << "l";
			break;
		case 'r':
			s << "R";
			if (n == 'r') i++;
			break;
		case 'b': case 'v':
			s << "b"; break;					// b and v sound the same (lips together)
		case 0x00F1:
			s << "N"; break;					// ñ
		case 'x':
			s << "k" << "s"; break;
		case 'z':
			s << "s"; break;
		case 'w':
			s << "w"; break;
		case 'k':
			s << "k"; break;
		default:
			if (n == c && c != 'c' && c != 'n')
				i++;							// other double letters: one sound
			s << QString(c);
			break;
		}
	}
	return s;
}

QStringList SpanishBreakdown::WordToMouths(const QString &word)
{
	return ToMouths(WordToSounds(word));
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Italian

QStringList ItalianBreakdown::WordToSounds(const QString &word)
{
	QString w = Clean(word, false);
	if (w.isEmpty())
		return QStringList();

	static QHash<QString, QStringList> exceptions;
	if (exceptions.isEmpty())
	{
		exceptions.insert("gli", QStringList() << "j" << "i");		// the gl of "gli" is one sound
		exceptions.insert("glielo", QStringList() << "j" << "e" << "l" << "o");
	}
	if (exceptions.contains(w))
		return exceptions.value(w);

	QStringList s;
	for (int i = 0; i < w.length(); i++)
	{
		QChar c = w.at(i), n = At(w, i + 1), n2 = At(w, i + 2);
		switch (c.unicode())
		{
		case 'a': case 'e': case 'o':
			s << QString(c); break;
		case 'i':
			s << (IsGlide(w, i) ? "j" : "i"); break;
		case 'u':
			s << (IsGlide(w, i) ? "w" : "u"); break;
		case 'h':
			break;								// silent: ho, ha, chi, ghiaccio
		case 'c':
			if (n == 'c' && (n2 == 'e' || n2 == 'i')) { i++; n = n2; n2 = At(w, i + 2); } // accento
			else if (n == 'c') { i++; n = n2; n2 = At(w, i + 2); }						// ecco
			if (n == 'e' || n == 'i')
			{
				s << "S";						// ce, ci: like "tch"
				if (n == 'i' && IsVowel(n2))
					i++;						// cia, cio, ciu: the i is silent (ciao)
			}
			else
			{
				s << "k";
				if (n == 'h') i++;				// che, chi
			}
			break;
		case 'g':
			if (n == 'g') { i++; n = n2; n2 = At(w, i + 2); }							// oggi
			if (n == 'l' && n2 == 'i')
			{									// gli: one sound
				s << "j";
				i += 1;
				if (IsVowel(At(w, i + 2)))
					i++;						// famiglia: the i is silent
			}
			else if (n == 'n')
			{
				s << "N"; i++;					// gn: bagno
			}
			else if (n == 'e' || n == 'i')
			{
				s << "Z";						// ge, gi: like "dj"
				if (n == 'i' && IsVowel(n2))
					i++;						// gia, gio, giu: silent i (giorno)
			}
			else
			{
				s << "g";
				if (n == 'h') i++;				// ghe, ghi
			}
			break;
		case 's':
			if (n == 'c' && (n2 == 'e' || n2 == 'i'))
			{									// sce, sci: like "sh"
				s << "S"; i++;
				if (n2 == 'i' && IsVowel(At(w, i + 2)))
					i++;						// scia, sciopero
			}
			else
			{
				s << "s";
				if (n == 's') i++;
			}
			break;
		case 'q':
			s << "k";							// qu: the u is a w (quando)
			break;
		case 'z':
			s << "t" << "s";
			if (n == 'z') i++;
			break;
		case 'r':
			s << "R";
			if (n == 'r') i++;
			break;
		case 'x':
			s << "k" << "s"; break;
		case 'y':
			s << (IsVowel(n) ? "j" : "i"); break;
		case 'j':
			s << "j"; break;
		case 'w':
			s << "w"; break;
		default:
			s << QString(c);
			if (n == c)
				i++;							// double consonants: one mouth (mamma, tutto)
			break;
		}
	}
	return s;
}

QStringList ItalianBreakdown::WordToMouths(const QString &word)
{
	return ToMouths(WordToSounds(word));
}
