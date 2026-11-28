#include <QHash>
#include <QRegularExpression>

#include "frenchbreakdown.h"

// See frenchbreakdown.h for the sound notation.

namespace
{

// '_' marks a silent final e (or -es, -ent): it is not pronounced, but it still
// acts like an e for the letters before it (c/g softening, s -> z, no nasal).
const QChar kSilentE('_');

QStringList Sounds(const char *s)
{
	return QString::fromUtf8(s).split(' ', Qt::SkipEmptyParts);
}

bool IsVowelLetter(QChar c)
{
	static const QString vowels = QString::fromUtf8("aeiouyàâäéèêëîïôöùûüœæ");
	return vowels.contains(c);
}

// letters that sound like a vowel for the purpose of the rules below
bool IsVowelLike(QChar c)
{
	return IsVowelLetter(c) || c == kSilentE;
}

bool IsConsonantLetter(QChar c)
{
	return c.isLetter() && !IsVowelLetter(c);
}

// letters after which c sounds like s and g like j
bool IsSoftener(QChar c)
{
	static const QString soft = QString::fromUtf8("eiyéèêëîï");
	return soft.contains(c) || c == kSilentE;
}

// Irregular words, and words whose pronunciation the rules cannot guess.
const QHash<QString, QStringList> &Exceptions()
{
	static QHash<QString, QStringList> table;
	if (!table.isEmpty())
		return table;

	static const struct { const char *word, *sounds; } list[] = {
		// short grammatical words
		{ "a", "a" }, { "à", "a" }, { "y", "i" }, { "ai", "e" }, { "es", "E" }, { "est", "E" }, { "et", "e" },
		{ "le", "l @" }, { "de", "d @" }, { "je", "Z @" }, { "me", "m @" }, { "te", "t @" }, { "se", "s @" },
		{ "ce", "s @" }, { "ne", "n @" }, { "que", "k @" },
		{ "les", "l e" }, { "des", "d e" }, { "mes", "m e" }, { "tes", "t e" }, { "ses", "s e" }, { "ces", "s e" },
		{ "aux", "o" }, { "eux", "2" }, { "un", "9~" }, { "une", "y n" }, { "il", "i l" }, { "ils", "i l" },
		{ "elle", "E l" }, { "elles", "E l" }, { "oui", "w i" }, { "où", "u" }, { "aiment", "E m" },
		{ "eu", "y" }, { "eue", "y" }, { "eus", "y" }, { "eut", "y" },
		// elided forms (l', d', qu' ...) - the apostrophe splits the word
		{ "l", "l" }, { "d", "d" }, { "j", "Z" }, { "m", "m" }, { "t", "t" }, { "s", "s" }, { "n", "n" },
		{ "c", "s" }, { "qu", "k" }, { "jusqu", "Z y s k" }, { "lorsqu", "l O R s k" }, { "puisqu", "p H i s k" },
		{ "quoiqu", "k w a k" }, { "presqu", "p R E s k" },
		// numbers
		{ "cinq", "s e~ k" }, { "six", "s i s" }, { "sept", "s E t" }, { "huit", "H i t" }, { "neuf", "n 9 f" },
		{ "dix", "d i s" }, { "vingt", "v e~" }, { "second", "s @ g o~" }, { "seconde", "s @ g o~ d" },
		{ "mille", "m i l" }, { "million", "m i l j o~" }, { "milliard", "m i l j a R" },
		// pronounced final consonant
		{ "fils", "f i s" }, { "plus", "p l y" }, { "sens", "s a~ s" }, { "os", "O s" }, { "bus", "b y s" },
		{ "ours", "u R s" }, { "mars", "m a R s" }, { "but", "b y t" }, { "net", "n E t" }, { "sud", "s y d" },
		{ "ouest", "w E s t" }, { "août", "u t" }, { "hélas", "e l a s" }, { "jadis", "Z a d i s" },
		{ "tennis", "t e n i s" }, { "virus", "v i R y s" }, { "bonus", "b O n y s" }, { "cactus", "k a k t y s" },
		// -er pronounced "ère"
		{ "hier", "j E R" }, { "fier", "f j E R" }, { "cher", "S E R" }, { "mer", "m E R" }, { "fer", "f E R" },
		{ "ver", "v E R" }, { "vers", "v E R" }, { "hiver", "i v E R" }, { "enfer", "a~ f E R" }, { "amer", "a m E R" },
		{ "super", "s y p E R" }, { "laser", "l a z E R" }, { "cancer", "k a~ s E R" }, { "hamster", "a m s t E R" },
		// -ent pronounced (nouns, adjectives) are handled in NounEnt() below
		{ "client", "k l i a~" }, { "patient", "p a s j a~" }, { "patiente", "p a s j a~ t" },
		{ "orient", "O R j a~" },
		// other irregular words
		{ "femme", "f a m" }, { "monsieur", "m @ s j 2" }, { "messieurs", "m e s j 2" },
		{ "oignon", "O N o~" }, { "ville", "v i l" }, { "village", "v i l a Z" }, { "tranquille", "t R a~ k i l" },
		{ "doigt", "d w a" }, { "pays", "p e i" }, { "paysage", "p e i z a Z" }, { "clef", "k l e" },
		{ "ennemi", "E n m i" }, { "examen", "E g z a m e~" }, { "album", "a l b O m" },
		{ "maximum", "m a k s i m O m" }, { "minimum", "m i n i m O m" }, { "automne", "o t O n" },
		{ "gens", "Z a~" }, { "œil", "9 j" }, { "oeil", "9 j" }, { "yeux", "j 2" }, { "solennel", "s O l a n E l" },
		{ "poêle", "p w a l" }, { "gentil", "Z a~ t i" }, { "outil", "u t i" }, { "fusil", "f y z i" },
		{ "aujourd'hui", "o Z u R d H i" }, { "deuxième", "d 2 z j E m" }, { "sixième", "s i z j E m" },
		{ "dixième", "d i z j E m" }, { "femmes", "f a m" }, { "faon", "f a~" },
		{ "paon", "p a~" }, { "taon", "t a~" }, { "chorale", "k O R a l" },
		{ "chœur", "k 9 R" }, { "choeur", "k 9 R" }, { "écho", "e k o" }, { "orchestre", "O R k E s t R" },
		{ "technique", "t E k n i k" }, { "schéma", "S e m a" }, { "maïs", "m a i s" },
	};
	for (unsigned i = 0; i < sizeof(list) / sizeof(list[0]); i++)
		table.insert(QString::fromUtf8(list[i].word), Sounds(list[i].sounds));
	return table;
}

// Words ending in -ent where -ent is pronounced (nouns, adjectives, adverbs);
// otherwise a final -ent after a longer word is the silent verb ending (ils parlent).
bool NounEnt(const QString &w)
{
	static const QStringList list = QString::fromUtf8(
		"parent souvent accident agent argent talent serpent présent absent content président urgent "
		"différent excellent intelligent évident prudent récent fréquent adolescent continent occident "
		"torrent équivalent innocent violent régent sergent permanent compétent transparent apparent ardent "
		"cohérent décent indécent imprudent impatient incident moment comment pendant pourtant segment "
		"ciment client patient orient précédent suivant résident agent dément élément événement "
		"évènement gouvernement appartement département accent adjacent omniprésent").split(' ', Qt::SkipEmptyParts);
	return list.contains(w);
}

QStringList PartToSounds(QString w);

} // namespace

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

QStringList FrenchBreakdown::WordToSounds(const QString &word)
{
	QString w = word.toLower();
	w.replace(QChar(0x2019), QChar('\'')); // typographic apostrophe ’
	w.replace(QChar(0x2018), QChar('\''));

	// keep letters, apostrophes and dashes only
	QString clean;
	for (int i = 0; i < w.length(); i++)
	{
		QChar c = w.at(i);
		if (c.isLetter() || c == '\'' || c == '-')
			clean += c;
	}
	if (clean.isEmpty())
		return QStringList();
	if (Exceptions().contains(clean))
		return Exceptions().value(clean);

	// elisions and compound words: l'homme, c'est, qu'il, est-ce, peut-être
	QStringList result;
	QStringList parts = clean.split(QRegularExpression("['-]"), Qt::SkipEmptyParts);
	for (int i = 0; i < parts.size(); i++)
		result << PartToSounds(parts.at(i));
	return result;
}

QString FrenchBreakdown::SoundToMouth(const QString &s)
{
	if (s == "a" || s == "a~")
		return "AI";
	if (s == "e" || s == "E" || s == "i" || s == "@" || s == "e~" || s == "9~")
		return "E";
	if (s == "o" || s == "O" || s == "o~" || s == "9")
		return "O";
	if (s == "u" || s == "y" || s == "2")
		return "U";
	if (s == "w" || s == "H")
		return "WQ";
	if (s == "p" || s == "b" || s == "m")
		return "MBP";
	if (s == "f" || s == "v")
		return "FV";
	if (s == "l")
		return "L";
	return "etc"; // t d n k g s z S Z R N j
}

QStringList FrenchBreakdown::WordToMouths(const QString &word)
{
	QStringList mouths;
	QStringList sounds = WordToSounds(word);
	for (int i = 0; i < sounds.size(); i++)
		mouths << SoundToMouth(sounds.at(i));
	return mouths;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

namespace
{

bool HasVowel(const QString &w)
{
	for (int i = 0; i < w.length(); i++)
	{
		if (IsVowelLetter(w.at(i)))
			return true;
	}
	return false;
}

// Silent endings: plural -s/-x, verb -ent, final e, -er/-ez (= é), -et (= è),
// and silent final consonants (petit, grand, trop, long ...).
QString StripSilentEnding(QString w)
{
	// plural
	if (w.length() > 3 && (w.endsWith('s') || w.endsWith('x')) && !w.endsWith("ss"))
	{
		QString singular = w.left(w.length() - 1);
		if (Exceptions().contains(singular))
			return singular; // the caller looks it up again
		w = singular;
	}

	int n = w.length();
	bool finalLocked = false; // a consonant that ends up last after removing a silent e is pronounced
	if (w.endsWith("aient"))
	{ // imperfect tense: parlaient -> parlai
		w.chop(3);
	}
	else if (w.endsWith("ent") && n > 4 && !NounEnt(w) && !w.endsWith("ment") &&
			 !w.endsWith("vient") && !w.endsWith("tient"))
	{ // verb ending: ils parlent, mangent, viennent
		w.chop(3);
		w += kSilentE;
		finalLocked = true;
	}
	else if (w.endsWith("er") && n >= 4)
	{ // parler, premier
		w.chop(2);
		w += QString::fromUtf8("é");
	}
	else if ((w.endsWith("ez") && n >= 3) || (w.endsWith("ed") && n >= 4))
	{ // nez, chez, avez, pied
		w.chop(2);
		w += QString::fromUtf8("é");
	}
	else if (w.endsWith("et") && n >= 3)
	{ // jouet, ballet, objet
		w.chop(2);
		w += QString::fromUtf8("è");
	}
	else if (w.endsWith('e') && n > 2)
	{ // silent final e: porte, place, rose, lune
		w.chop(1);
		w += kSilentE;
		finalLocked = true;
	}

	if (!finalLocked)
	{ // silent final consonants
		for (int dropped = 0; dropped < 2 && w.length() > 2; dropped++)
		{
			QChar last = w.at(w.length() - 1);
			QString rest = w.left(w.length() - 1);
			if (QString("tdpgzxs").contains(last) && HasVowel(rest))
				w = rest;
			else if (last == 'c' && rest.endsWith('n')) // blanc, banc, franc
				w = rest;
			else
				break;
		}
	}
	return w;
}

QStringList PartToSounds(QString w)
{
	if (Exceptions().contains(w))
		return Exceptions().value(w);
	w = StripSilentEnding(w);
	if (Exceptions().contains(w))
		return Exceptions().value(w);

	QStringList out;
	int n = w.length();
	auto at = [&](int i) -> QChar { return (i >= 0 && i < n) ? w.at(i) : QChar(); };
	auto starts = [&](int i, const char *s) { return w.mid(i).startsWith(QString::fromUtf8(s)); };
	// a nasal vowel needs n/m followed by a consonant or the end of the word (not by a vowel or another n/m)
	auto nasalAfter = [&](int j) {
		QChar c = at(j);
		return c.isNull() || (!IsVowelLike(c) && c != 'n' && c != 'm' && c != 'h');
	};

	int i = 0;
	while (i < n)
	{
		QChar c = w.at(i);
		QChar next = at(i + 1);

		if (c == kSilentE || c == 'h' || !c.isLetter())
		{
			i++;
			continue;
		}

		// ---------- vowel groups ----------
		if (i == 0 && (starts(i, "enn") || starts(i, "emm")))	// ennui, emmener: "an-n", "an-m"
															{ out << "a~" << QString(next); i += 3; continue; }
		if (starts(i, "eau"))								{ out << "o"; i += 3; continue; }
		if (starts(i, "au"))									{ out << "o"; i += 2; continue; }
		if (starts(i, "aill"))								{ out << "a" << "j"; i += 4; continue; }
		if (starts(i, "ail") && i + 3 == n)					{ out << "a" << "j"; i += 3; continue; }
		if ((starts(i, "ain") || starts(i, "aim")) && nasalAfter(i + 3))
															{ out << "e~"; i += 3; continue; }
		if (starts(i, "ay") && IsVowelLike(at(i + 2)))		{ out << "E" << "j"; i += 2; continue; }
		if (starts(i, "ai") || starts(i, "aî"))				{ out << "E"; i += 2; continue; }
		if ((starts(i, "ein") || starts(i, "eim")) && nasalAfter(i + 3))
															{ out << "e~"; i += 3; continue; }
		if (starts(i, "eill"))								{ out << "E" << "j"; i += 4; continue; }
		if (starts(i, "eil") && i + 3 == n)					{ out << "E" << "j"; i += 3; continue; }
		if (starts(i, "ei"))									{ out << "E"; i += 2; continue; }
		if (starts(i, "euill") || starts(i, "œuill"))		{ out << "9" << "j"; i += 5; continue; }
		if ((starts(i, "euil") || starts(i, "œuil")) && i + 4 == n)
															{ out << "9" << "j"; i += 4; continue; }
		if (starts(i, "eu") || starts(i, "eû") || starts(i, "œu"))
		{ // closed (deux) before a vowel/the end, open (peur) before a pronounced consonant
			// (-euse is closed too: heureuse, danseuse)
			bool closed = !IsConsonantLetter(at(i + 2)) || (at(i + 2) == 's' && IsVowelLike(at(i + 3)));
			out << (closed ? "2" : "9");
			i += 2;
			continue;
		}
		if (starts(i, "oin") && nasalAfter(i + 3))			{ out << "w" << "e~"; i += 3; continue; }
		if (starts(i, "oy") && IsVowelLike(at(i + 2)))		{ out << "w" << "a" << "j"; i += 2; continue; }
		if (starts(i, "oi") || starts(i, "oî"))				{ out << "w" << "a"; i += 2; continue; }
		if (starts(i, "ouill"))								{ out << "u" << "j"; i += 5; continue; }
		if (starts(i, "ou") || starts(i, "où") || starts(i, "oû"))
		{ // a vowel after "ou" makes it a glide: oui, jouer, ouest
			QChar after = at(i + 2);
			out << ((IsVowelLetter(after)) ? "w" : "u");
			i += 2;
			continue;
		}
		if ((c == 'o') && (next == 'n' || next == 'm') && nasalAfter(i + 2))
															{ out << "o~"; i += 2; continue; }
		if ((c == 'a' || c == 'e') && (next == 'n' || next == 'm') && nasalAfter(i + 2))
		{ // an, en, am, em - but "ien" is "in" (bien, chien, rien)
			// ("-ience" is "an": science, patience, expérience)
			out << ((c == 'e' && at(i - 1) == 'i' && at(i + 2) != 'c') ? "e~" : "a~");
			i += 2;
			continue;
		}
		if (c == 'u' && (next == 'n' || next == 'm') && nasalAfter(i + 2))
															{ out << "9~"; i += 2; continue; }
		if ((c == 'i' || c == 'y') && (next == 'n' || next == 'm') && nasalAfter(i + 2))
															{ out << "e~"; i += 2; continue; }
		if (starts(i, "ill") && ((i == 1 && (w.startsWith("vill") || w.startsWith("mill"))) ||
								 (i == 6 && w.startsWith("tranquill"))))
		{ // ville, village, mille, million, tranquille: a real "l"
			out << "i" << "l";
			i += 3;
			continue;
		}
		if (starts(i, "ill") && i > 0)
		{ // fille, famille: "ij"; after a vowel only "j"
			if (!IsVowelLetter(at(i - 1)))
				out << "i";
			out << "j";
			i += 3;
			continue;
		}

		// ---------- single vowels ----------
		if (c == 'a' || c == QChar(0xE0) || c == QChar(0xE2) || c == QChar(0xE4))	// a à â ä
															{ out << "a"; i++; continue; }
		if (c == QChar(0xE9))								{ out << "e"; i++; continue; }	// é
		if (c == QChar(0xE8) || c == QChar(0xEA) || c == QChar(0xEB))				// è ê ë
															{ out << "E"; i++; continue; }
		if (c == 'e')
		{ // "è" before two consonants or a final consonant (merci, sec, belle), otherwise mute "e" (petit)
			QChar c1 = at(i + 1), c2 = at(i + 2);
			bool closedSyllable = false;
			if (c1 == 'x')
				closedSyllable = true;
			else if (IsConsonantLetter(c1))
			{
				bool digraph = (c2 == 'h' && (c1 == 'c' || c1 == 'p' || c1 == 't')) || (c1 == 'g' && c2 == 'n');
				bool onset = (c2 == 'r' || c2 == 'l') && QString("bcdfgptv").contains(c1); // tr, bl ... start the next syllable
				if (c2.isNull() || (IsConsonantLetter(c2) && !digraph && !onset))
					closedSyllable = true;
			}
			out << (closedSyllable ? "E" : "@");
			i++;
			continue;
		}
		if (c == 'i' || c == QChar(0xEE) || c == QChar(0xEF) || c == 'y')			// i î ï y
		{ // before another vowel it becomes a glide: pied, ciel, lion, yaourt
			if (c == 'y' && i > 0 && IsVowelLetter(at(i - 1)) && IsVowelLetter(next))
				out << "i" << "j"; // essuyer, ennuyeux, appuyer
			else if (c == 'i' && IsVowelLetter(next) && (at(i - 1) == 'l' || at(i - 1) == 'r') && IsConsonantLetter(at(i - 2)))
				out << "i" << "j"; // oublier, crier, prier
			else if ((c == 'i' || c == 'y') && IsVowelLetter(next) && (i > 0 || c == 'y'))
				out << "j";
			else
				out << "i";
			i++;
			continue;
		}
		if (c == 'o' || c == QChar(0xF4) || c == QChar(0xF6))						// o ô ö
															{ out << "o"; i++; continue; }
		if (c == 'u' || c == QChar(0xF9) || c == QChar(0xFB) || c == QChar(0xFC))	// u ù û ü
		{ // lui, nuit, huit: glide before a vowel
			out << ((c == 'u' && IsVowelLetter(next)) ? "H" : "y");
			i++;
			continue;
		}
		if (c == QChar(0x153))								{ out << "9"; i++; continue; }	// œ
		if (c == QChar(0xE6))								{ out << "e"; i++; continue; }	// æ

		// ---------- consonants ----------
		if (starts(i, "ch"))									{ out << "S"; i += 2; continue; }
		if (starts(i, "ph"))									{ out << "f"; i += 2; continue; }
		if (starts(i, "th"))									{ out << "t"; i += 2; continue; }
		if (starts(i, "gn"))									{ out << "N"; i += 2; continue; }
		if (starts(i, "qu"))									{ out << "k"; i += 2; continue; }
		if (c == 'q')										{ out << "k"; i++; continue; }
		if (starts(i, "gu") && IsSoftener(at(i + 2)))		{ out << "g"; i += 2; continue; }	// guerre, langue
		if (starts(i, "gu") && i + 2 == n)					{ out << "g"; i += 2; continue; }
		if (starts(i, "ge") && QString("aouâô").contains(at(i + 2)))
															{ out << "Z"; i += 2; continue; }	// mangeons, geai
		if (c == 'g')
		{
			if (next == 'g')
			{
				out << "g";
				i += 2;
				if (IsSoftener(at(i)))
					out << "Z"; // suggérer
				continue;
			}
			out << (IsSoftener(next) ? "Z" : "g");
			i++;
			continue;
		}
		if (starts(i, "cc") && IsSoftener(at(i + 2)))		{ out << "k" << "s"; i += 2; continue; }	// accident
		if (starts(i, "sc") && IsSoftener(at(i + 2)))		{ out << "s"; i += 2; continue; }			// science
		if (c == 'c')
		{
			out << (IsSoftener(next) ? "s" : "k");
			i += (next == 'c' || next == 'k') ? 2 : 1;
			continue;
		}
		if (c == QChar(0xE7))								{ out << "s"; i++; continue; }	// ç
		if (starts(i, "tion") && at(i - 1) != 's' && at(i - 1) != 'x')
															{ out << "s" << "j" << "o~"; i += 4; continue; }	// nation
		if (c == 's')
		{
			if (next == 's')
			{
				out << "s";
				i += 2;
				continue;
			}
			// between two vowels s sounds like z: rose, maison
			bool voiced = i > 0 && IsVowelLetter(at(i - 1)) && IsVowelLike(next);
			out << (voiced ? "z" : "s");
			i++;
			continue;
		}
		if (c == 'x')
		{
			if (i > 0 && at(i - 1) == 'e' && IsVowelLetter(next) && i == 1)
				out << "g" << "z"; // exemple, exact
			else
				out << "k" << "s";
			i++;
			continue;
		}
		if (c == 'w')										{ out << "w"; i++; continue; }
		if (c == 'j')										{ out << "Z"; i++; continue; }
		if (c == 'r')										{ out << "R"; i += (next == 'r') ? 2 : 1; continue; }
		if (QString("bdfklmnptvz").contains(c))
		{
			out << QString(c);
			i += (next == c) ? 2 : 1; // double consonants: belle, homme, attendre
			continue;
		}
		i++; // anything else is ignored
	}
	return out;
}

} // namespace

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Liaisons

namespace
{

// lower case, typographic apostrophes replaced, surrounding punctuation removed
QString CleanWord(const QString &word)
{
	QString w = word.toLower();
	w.replace(QChar(0x2019), QChar('\''));
	w.replace(QChar(0x2018), QChar('\''));
	int a = 0, b = w.length();
	while (a < b && !w.at(a).isLetter())
		a++;
	while (b > a && !w.at(b - 1).isLetter())
		b--;
	return w.mid(a, b - a);
}

// words that always link with a vowel after them, and the sound they add
const QHash<QString, QString> &LiaisonWords()
{
	static QHash<QString, QString> words;
	if (words.isEmpty())
	{
		const char *z[] = { // final s, x or z sounds like z
			"les", "des", "ces", "mes", "tes", "ses", "nos", "vos", "leurs", "aux", "quels", "quelles",
			"plusieurs", "certains", "certaines", "quelques", "autres", "tous", "toutes",
			"nous", "vous", "ils", "elles",
			"dans", "chez", "sans", "sous", "très", "plus", "moins", "assez",
			"deux", "trois", "six", "dix",
			"petits", "petites", "grands", "grandes", "gros", "bons", "bonnes", "beaux", "belles",
			"nouveaux", "vieux", "mauvais", "mauvaises", "jeunes", "premiers", "premières", "derniers",
			"anciens", "faux", "vrais", "longs", "hauts", "gentils", nullptr };
		const char *t[] = { // final t or d sounds like t
			"est", "sont", "petit", "grand", "tout", "quand", "vingt", "cent", "second", nullptr };
		const char *n[] = { // final n is heard: un ami, on a, bien aimé
			"un", "aucun", "on", "en", "mon", "ton", "son", "bon", "bien", "rien", "ancien",
			"certain", "prochain", "plein", "commun", nullptr };
		const char *p[] = { "trop", "beaucoup", nullptr };
		const char *r[] = { "premier", "dernier", "léger", nullptr };
		for (int i = 0; z[i]; i++) words.insert(QString::fromUtf8(z[i]), "z");
		for (int i = 0; t[i]; i++) words.insert(QString::fromUtf8(t[i]), "t");
		for (int i = 0; n[i]; i++) words.insert(QString::fromUtf8(n[i]), "n");
		for (int i = 0; p[i]; i++) words.insert(QString::fromUtf8(p[i]), "p");
		for (int i = 0; r[i]; i++) words.insert(QString::fromUtf8(r[i]), "R");
	}
	return words;
}

// words starting with an h that is "mute": the liaison is made (les hommes)
bool MuteH(const QString &w)
{
	static const char *starts[] = {
		"habi", "harmon", "hebdo", "hélic", "herb", "hérit", "hésit", "heur", "hier", "hippo",
		"hirond", "histo", "hiver", "homm", "honn", "honor", "hôpit", "horaire", "horizon", "horloge",
		"horr", "hospi", "hôte", "hôtel", "huil", "huît", "huma", "humb", "humeur", "humid", "humili",
		"humour", "hydr", "hygi", "hymne", "hypo", "hyper", "héroïne", "hélicoptère", nullptr };
	for (int i = 0; starts[i]; i++)
		if (w.startsWith(QString::fromUtf8(starts[i])))
			return true;
	return false;
}

bool StartsWithVowelSound(const QString &w)
{
	if (w.isEmpty())
		return false;
	// vowel letters that do not allow a liaison: le onze, les oui, des yaourts
	static const char *blocked[] = { "onze", "onzième", "oui", "ouistiti", "ouate", "yaourt", "yoga",
									 "yacht", "yéti", "yack", "yo-yo", "et", nullptr };
	for (int i = 0; blocked[i]; i++)
	{
		QString b = QString::fromUtf8(blocked[i]);
		if (w == b || (b != "et" && w.startsWith(b)))
			return false;
	}
	if (w.at(0) == 'h')
		return MuteH(w);
	return IsVowelLetter(w.at(0));
}

} // namespace

QString FrenchBreakdown::LiaisonSound(const QString &word, const QString &nextWord)
{
	// a pause (comma, full stop ...) after the word: no liaison
	QString raw = word.trimmed();
	while (!raw.isEmpty() && (raw.endsWith(QChar(0x00BB)) || raw.endsWith('"') || raw.endsWith(')')))
		raw.chop(1);
	if (raw.isEmpty() || !raw.at(raw.length() - 1).isLetter())
		return QString();
	QString next = nextWord.trimmed();
	while (!next.isEmpty() && (next.startsWith(QChar(0x00AB)) || next.startsWith('"') || next.startsWith('(')))
		next.remove(0, 1);
	if (next.isEmpty() || !next.at(0).isLetter())
		return QString();

	QString w = CleanWord(word);
	if (w.contains('-'))
		return QString(); // allons-nous, vous-même: no liaison after an inverted pronoun
	int apostrophe = w.lastIndexOf('\'');
	if (apostrophe >= 0)
		w = w.mid(apostrophe + 1); // c'est -> est, j'en -> en, qu'un -> un

	QString n = CleanWord(nextWord);
	if (!StartsWithVowelSound(n))
		return QString();

	// (neuf ans: the f, already pronounced, only turns into a v - same mouth)
	return LiaisonWords().value(w);
}
