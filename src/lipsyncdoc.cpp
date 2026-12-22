#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QRegularExpression>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QAudioOutput>
#endif

#include "lipsyncdoc.h"
#include <QVector>
#include "frenchbreakdown.h"
#include "romancebreakdown.h"
#include "personaldictionary.h"

LipsyncPhoneme::LipsyncPhoneme()
{
	fText = "";
	fFrame = 0;
	fTop = fBottom = 0;
}

LipsyncPhoneme::~LipsyncPhoneme()
{
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

LipsyncWord::LipsyncWord()
{
	fText = "";
	fStartFrame = 0;
	fEndFrame = 0;
	fTop = fBottom = 0;
	fFromDictionary = false;
	fAutoGuessed = false;
	fEdited = false;
}

LipsyncWord::~LipsyncWord()
{
	while (!fPhonemes.isEmpty())
		delete fPhonemes.takeFirst();
}

void LipsyncWord::RunBreakdown(QString language)
{
	while (!fPhonemes.isEmpty())
		delete fPhonemes.takeFirst();
	fFromDictionary = false;

	// the user's personal dictionary comes first, in every language
	QStringList personal;
	if (PersonalDictionary::Lookup(language, fText, personal))
	{
		fFromDictionary = true;
		for (int32 i = 0; i < personal.size(); i++)
		{
			LipsyncPhoneme *phoneme = new LipsyncPhoneme;
			phoneme->fText = personal.at(i);
			fPhonemes << phoneme;
		}
		return;
	}

	// Strip surrounding punctuation. Dashes, digits and apostrophes are kept on
	// purpose: the dictionary contains entries such as WELL-KNOWN, 3-D or DON'T.
	// (The original pattern "[.,!?;-/()¿]" was read as a character *range* by
	// QRegExp, so it removed the digits and ':' but not the dash.)
	static const QRegularExpression punctuation(QString::fromUtf8("[.,!?;:/()\"¿¡«»…–—|]"));
	QString		text = fText;
	text.replace(QChar(0x2019), QChar('\'')); // typographic apostrophe: don’t -> don't
	text.remove(punctuation);
	QStringList	pronunciation;
	if (language == "FR" || language == "ES" || language == "IT")
	{ // French, Spanish, Italian: pronunciation rules instead of a dictionary
		QStringList mouths = (language == "FR") ? FrenchBreakdown::WordToMouths(text)
						   : (language == "ES") ? SpanishBreakdown::WordToMouths(text)
												: ItalianBreakdown::WordToMouths(text);
		for (int32 i = 0; i < mouths.size(); i++)
		{
			LipsyncPhoneme *phoneme = new LipsyncPhoneme;
			phoneme->fText = mouths.at(i);
			fPhonemes << phoneme;
		}
	}
	else if (language == "EN")
	{
		QString key = text.toUpper();
		QStringList parts;
		parts << key;
		if (!LipsyncDoc::PhonemeDictionary.contains(key) && key.contains('-'))
		{ // unknown compound word: try its parts (e.g. SUPER-TALL -> SUPER + TALL)
			QStringList pieces = key.split('-', Qt::SkipEmptyParts);
			bool allKnown = !pieces.isEmpty();
			for (int32 i = 0; i < pieces.size(); i++)
				allKnown = allKnown && LipsyncDoc::PhonemeDictionary.contains(pieces.at(i));
			if (allKnown)
				parts = pieces;
		}
		for (int32 n = 0; n < parts.size(); n++)
		{
			pronunciation = LipsyncDoc::PhonemeDictionary.value(parts.at(n));
			for (int32 i = 1; i < pronunciation.size(); i++) // entry 0 is the word itself
			{
				QString p = pronunciation.at(i);
				if (p.length() == 0)
					continue;
				LipsyncPhoneme *phoneme = new LipsyncPhoneme;
				phoneme->fText = LipsyncDoc::DictionaryToPhonemeMap.value(p, "etc");
				fPhonemes << phoneme;
			}
		}
	}
}

void LipsyncWord::RepositionPhoneme(LipsyncPhoneme *phoneme)
{
	int id = fPhonemes.indexOf(phoneme);

	if ((id > 0) && (phoneme->fFrame < fPhonemes[id - 1]->fFrame + 1))
		phoneme->fFrame = fPhonemes[id - 1]->fFrame + 1;
	if ((id < fPhonemes.size() - 1) && (phoneme->fFrame > fPhonemes[id + 1]->fFrame - 1))
		phoneme->fFrame = fPhonemes[id + 1]->fFrame - 1;
	if (phoneme->fFrame < fStartFrame)
		phoneme->fFrame = fStartFrame;
	if (phoneme->fFrame > fEndFrame)
		phoneme->fFrame = fEndFrame;
}

void LipsyncWord::Shift(int32 delta)
{
	fStartFrame += delta;
	fEndFrame += delta;
	for (int32 i = 0; i < fPhonemes.size(); i++)
		fPhonemes[i]->fFrame += delta;
}

int32 LipsyncWord::MinLength() const
{
	// each phoneme needs at least one frame, and a word at least two
	return PG_MAX(2, fPhonemes.size());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

LipsyncPhrase::LipsyncPhrase()
{
	fText = "";
	fStartFrame = 0;
	fEndFrame = 0;
	fTop = fBottom = 0;
	fLocked = false;
}

LipsyncPhrase::~LipsyncPhrase()
{
	while (!fWords.isEmpty())
		delete fWords.takeFirst();
}

void LipsyncPhrase::RunBreakdown(QString language)
{
	// break phrase into words
	while (!fWords.isEmpty())
		delete fWords.takeFirst();
	QStringList strList = fText.split(' ', Qt::SkipEmptyParts);
	for (int32 i = 0; i < strList.size(); i++)
	{
		// skip tokens made only of punctuation, such as the "?" of "Ça va ?"
		// (French puts a space before ? ! : ;) - they would show up as unknown words
		bool hasLetter = false;
		for (int32 k = 0; k < strList.at(i).length() && !hasLetter; k++)
			hasLetter = strList.at(i).at(k).isLetterOrNumber();
		if (!hasLetter)
			continue;
		LipsyncWord *word = new LipsyncWord;
		word->fText = strList.at(i);
		fWords << word;
	}

	// now break down the words
	for (int32 i = 0; i < fWords.size(); i++)
		BreakdownWord(i, language);
}

// Breaks down one word of the phrase. In French, the word also gets the sound of
// its liaison with the next word, if any (les amis: "les" gets a z at its end).
void LipsyncPhrase::BreakdownWord(int32 index, QString language)
{
	if (index < 0 || index >= fWords.size())
		return;
	LipsyncWord *word = fWords[index];
	word->RunBreakdown(language);
	if (language != "FR" || word->fFromDictionary || word->fPhonemes.isEmpty() || index + 1 >= fWords.size())
		return; // a word from the personal dictionary is used exactly as written
	QString sound = FrenchBreakdown::LiaisonSound(word->fText, fWords[index + 1]->fText);
	if (sound.isEmpty())
		return;
	LipsyncPhoneme *phoneme = new LipsyncPhoneme;
	phoneme->fText = FrenchBreakdown::SoundToMouth(sound);
	word->fPhonemes << phoneme;
}

void LipsyncPhrase::Shift(int32 delta)
{
	fStartFrame += delta;
	fEndFrame += delta;
	for (int32 i = 0; i < fWords.size(); i++)
		fWords[i]->Shift(delta);
}

void LipsyncPhrase::MoveWord(LipsyncWord *word, int32 delta)
{
	// Move the word as a block: it stops against its neighbours (or the edges of
	// its phrase) instead of being squeezed, and its phonemes keep their timing.
	int id = fWords.indexOf(word);
	if (id < 0 || delta == 0)
		return;
	int32 minStart = (id > 0) ? fWords[id - 1]->fEndFrame + 1 : fStartFrame;
	int32 maxEnd = (id < fWords.size() - 1) ? fWords[id + 1]->fStartFrame - 1 : fEndFrame;
	if (word->fStartFrame + delta < minStart)
		delta = minStart - word->fStartFrame;
	if (word->fEndFrame + delta > maxEnd)
		delta = maxEnd - word->fEndFrame;
	if (word->fStartFrame + delta < minStart) // no room at all
		delta = 0;
	word->Shift(delta);
}

void LipsyncPhrase::StretchWord(LipsyncWord *word, int32 end, const QList<int32> &frames, int32 oldEnd)
{
	int id = fWords.indexOf(word);
	// against the words next to it and the ends of the phrase (as RepositionWord)
	if (id > 0 && word->fStartFrame < fWords[id - 1]->fEndFrame + 1)
		word->fStartFrame = fWords[id - 1]->fEndFrame + 1;
	if (id < fWords.size() - 1 && word->fEndFrame > fWords[id + 1]->fStartFrame - 1)
		word->fEndFrame = fWords[id + 1]->fStartFrame - 1;
	if (word->fStartFrame < fStartFrame)
		word->fStartFrame = fStartFrame;
	if (word->fEndFrame > fEndFrame)
		word->fEndFrame = fEndFrame;
	int32 minLength = word->MinLength();
	if (word->fEndFrame - word->fStartFrame + 1 < minLength)
	{
		if (end == 0)
			word->fStartFrame = word->fEndFrame - minLength + 1;
		else
			word->fEndFrame = word->fStartFrame + minLength - 1;
	}
	PlaceMouths(word, end, frames, oldEnd);
}

void LipsyncPhrase::PlaceMouths(LipsyncWord *word, int32 end, const QList<int32> &frames, int32 oldEnd)
{
	int32 n = word->fPhonemes.size();
	if (n == 0 || frames.size() != n)
		return;
	// mouths stuck together (on the same frame or on frames side by side) stay together:
	// the group at the start follows the start, the group at the end follows the end
	QList<int32> gap; // the space each mouth keeps after the one before it (0 if on the same frame)
	gap << 0;
	for (int32 i = 1; i < n; i++)
		gap << ((frames[i] == frames[i - 1]) ? 0 : 1);
	QList<int32> f = frames;
	// the mouths stuck to the first one, and those stuck to the last one; when they are all
	// stuck together, they belong to the start (they follow the start, not the end)
	int32 startGroup = 1;
	while (startGroup < n && frames[startGroup] - frames[startGroup - 1] <= 1)
		startGroup++;
	int32 endFirst = n - 1;
	while (endFirst > 0 && frames[endFirst] - frames[endFirst - 1] <= 1)
		endFirst--;
	if (endFirst < startGroup)
		endFirst = n; // (no group of its own at the end)
	if (end == 0)
	{
		int32 delta = word->fStartFrame - frames[0];
		for (int32 i = 0; i < startGroup; i++)
			f[i] = frames[i] + delta;
		for (int32 i = startGroup; i < n; i++) // the others stay, unless pushed
			f[i] = PG_MAX(frames[i], f[i - 1] + gap[i]);
	}
	else if (endFirst < n)
	{
		int32 delta = word->fEndFrame - oldEnd;
		// (the group does not go past the mouth before it, unless the end pushes it)
		delta = PG_MAX(delta, frames[endFirst - 1] + gap[endFirst] - frames[endFirst]);
		for (int32 i = endFirst; i < n; i++)
			f[i] = frames[i] + delta;
	}
	// inside the word, in order
	f[n - 1] = PG_MIN(f[n - 1], word->fEndFrame);
	for (int32 i = n - 2; i >= 0; i--)
		f[i] = PG_MIN(f[i], f[i + 1] - gap[i + 1]);
	f[0] = PG_MAX(f[0], word->fStartFrame);
	for (int32 i = 1; i < n; i++)
		f[i] = PG_MAX(f[i], f[i - 1] + gap[i]);
	for (int32 i = 0; i < n; i++)
		word->fPhonemes[i]->fFrame = f[i];
}

void LipsyncPhrase::RepositionWord(LipsyncWord *word)
{
	int id = fWords.indexOf(word);

	if ((id > 0) && (word->fStartFrame < fWords[id - 1]->fEndFrame + 1))
	{
		word->fStartFrame = fWords[id - 1]->fEndFrame + 1;
		if (word->fEndFrame < word->fStartFrame + 1)
			word->fEndFrame = word->fStartFrame + 1;
	}
	if ((id < fWords.size() - 1) && (word->fEndFrame > fWords[id + 1]->fStartFrame - 1))
	{
		word->fEndFrame = fWords[id + 1]->fStartFrame - 1;
		if (word->fStartFrame > word->fEndFrame - 1)
			word->fStartFrame = word->fEndFrame - 1;
	}
	if (word->fStartFrame < fStartFrame)
		word->fStartFrame = fStartFrame;
	if (word->fEndFrame > fEndFrame)
		word->fEndFrame = fEndFrame;
	if (word->fEndFrame < word->fStartFrame)
		word->fEndFrame = word->fStartFrame;

	// now divide up the total time by phonemes
	int32 frameDuration = word->fEndFrame - word->fStartFrame + 1;
	int32 phonemeCount = word->fPhonemes.size();
	float framesPerPhoneme = 1.0f;
	if (frameDuration > 0 && phonemeCount > 0)
	{
		framesPerPhoneme = (float)frameDuration / (float)phonemeCount;
		if (framesPerPhoneme < 1.0f)
			framesPerPhoneme = 1.0f;
	}

	// finally, assign frames based on phoneme durations
	float curFrame = word->fStartFrame;
	for (int32 i = 0; i < word->fPhonemes.size(); i++)
	{
		word->fPhonemes[i]->fFrame = PG_ROUND(curFrame);
		curFrame = curFrame + framesPerPhoneme;
	}
	for (int32 i = 0; i < word->fPhonemes.size(); i++)
	{
		word->RepositionPhoneme(word->fPhonemes[i]);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

LipsyncVoice::LipsyncVoice(const QString &name)
{
	fName = name;
	fLanguage = "EN";
	fSynchronized = false;
}

bool LipsyncVoice::HasLockedPhrase() const
{
	for (const LipsyncPhrase *phrase : fPhrases)
		if (phrase->fLocked)
			return true;
	return false;
}

LipsyncVoice::~LipsyncVoice()
{
	while (!fPhrases.isEmpty())
		delete fPhrases.takeFirst();
}

void LipsyncVoice::Open(QTextStream &in)
{
	int32		numPhrases, numWords, numPhonemes = 0;
	QString		str;

	fName = in.readLine().trimmed();
	fText = in.readLine().trimmed();
	// in the file, '|' separates the lines of the text; a '|' typed by the user
	// is stored as the look-alike character U+2223 (see Save)
	fText = fText.split('|').join('\n');
	fText.replace(QChar(0x2223), QChar('|'));

	numPhrases = in.readLine().toInt();
	for (int p = 0; p < numPhrases; p++)
	{
		LipsyncPhrase *phrase = new LipsyncPhrase;
		phrase->fText = in.readLine().trimmed();
		phrase->fStartFrame = in.readLine().toInt();
		phrase->fEndFrame = in.readLine().toInt();
		numWords = in.readLine().toInt();
		for (int w = 0; w < numWords; w++)
		{
			LipsyncWord *word = new LipsyncWord;
			str = in.readLine().trimmed();
			QStringList strList = str.split(' ', Qt::SkipEmptyParts);
			numPhonemes = 0; // a malformed word line must not reuse the previous word's count
			if (strList.size() >= 4)
			{
				word->fText = strList.at(0);
				word->fStartFrame = strList.at(1).toInt();
				word->fEndFrame = strList.at(2).toInt();
				numPhonemes = strList.at(3).toInt();
			}
			for (int ph = 0; ph < numPhonemes; ph++)
			{
				LipsyncPhoneme *phoneme = new LipsyncPhoneme;
				str = in.readLine().trimmed();
				QStringList strList = str.split(' ', Qt::SkipEmptyParts);
				if (strList.size() >= 2)
				{
					phoneme->fFrame = strList.at(0).toInt();
					phoneme->fText = strList.at(1);
				}
				word->fPhonemes << phoneme;
			} // for ph
			phrase->fWords << word;
		} // for w
		fPhrases << phrase;
	} // for p
}

void LipsyncVoice::Save(QTextStream &out)
{
	out << '\t' << fName << Qt::endl;
	// '|' marks the line breaks of the text in the file: a '|' that is part of the
	// text is written as U+2223, which looks the same in programs that only read
	// the file (xLights, old Papagayo), so that it no longer splits the line
	QString text = fText;
	text.replace(QChar('|'), QChar(0x2223));
	out << '\t' << text.split('\n').join('|') << Qt::endl;
	out << '\t' << fPhrases.size() << Qt::endl;
	for (int p = 0; p < fPhrases.size(); p++)
	{
		LipsyncPhrase *phrase = fPhrases[p];
		out << "\t\t" << phrase->fText << Qt::endl;
		out << "\t\t" << phrase->fStartFrame << Qt::endl;
		out << "\t\t" << phrase->fEndFrame << Qt::endl;
		out << "\t\t" << phrase->fWords.size() << Qt::endl;
		for (int w = 0; w < phrase->fWords.size(); w++)
		{
			LipsyncWord *word = phrase->fWords[w];
			out << "\t\t\t" << word->fText
				<< ' ' << word->fStartFrame
				<< ' ' << word->fEndFrame
				<< ' ' << word->fPhonemes.size()
				<< Qt::endl;
			for (int ph = 0; ph < word->fPhonemes.size(); ph++)
			{
				LipsyncPhoneme *phoneme = word->fPhonemes[ph];
				out << "\t\t\t\t" << phoneme->fFrame << ' ' << phoneme->fText << Qt::endl;
			} // for ph
		} // for w
	} // for p
}

bool LipsyncVoice::Export(QString path, LipsyncDoc *doc)
{
	QFile	f(path);

	if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
		return false;

	QTextStream out(&f);

	out << "MohoSwitch1" << Qt::endl;

	int		startFrame = 0;
	int		endFrame = 1;
	QString	phoneme, nextPhoneme;

	if (fPhrases.size() > 0)
	{
		startFrame = fPhrases[0]->fStartFrame;
		endFrame = fPhrases.last()->fEndFrame;
	}

	// Moho counts frames from 1, Papagayo from 0: a phoneme that starts on
	// Papagayo frame f is written on Moho frame f + 1 (the number shown on the
	// timeline). The original 2.0b1 code wrote f - 1, so everything came out two
	// frames early, with a "-1" first line and the extra "rest" written after the
	// following phoneme (lines out of order).
	int		lastWritten = 0;
	if (startFrame > 0)
	{ // silence before the first phrase
		phoneme = "rest";
		out << 1 << ' ' << "rest" << Qt::endl;
		lastWritten = 1;
	}

	for (int frame = startFrame; frame <= endFrame; frame++)
	{
		nextPhoneme = GetPhonemeAtFrame(frame);
		if (nextPhoneme.isEmpty())
		{ // word with no known pronunciation: use the same volume-based mouth as the preview
			nextPhoneme = doc ? doc->GetVolumePhonemeAtFrame(frame) : QString("etc");
		}
		if (nextPhoneme != phoneme)
		{
			if (phoneme == "rest" && frame > lastWritten)
			{ // an extra "rest" on the last frame of a pause between words or phrases,
			  // so that the pause is held until the next mouth (Moho frame = frame)
				out << frame << ' ' << phoneme << Qt::endl;
			}
			phoneme = nextPhoneme;
			out << frame + 1 << ' ' << phoneme << Qt::endl;
			lastWritten = frame + 1;
		}
	}
	out << endFrame + 2 << ' ' << "rest" << Qt::endl;
	out.flush();
	return f.error() == QFileDevice::NoError;
}

void LipsyncVoice::RunBreakdown(QString language, int32 audioDuration, bool keepExistingTiming)
{
	// make sure there is a space after all punctuation marks
	QString punctuation = ".,!?;";
	bool repeatLoop = true;
	while (repeatLoop)
	{
		repeatLoop = false;
		int32 n = fText.length();
		for (int32 i = 0; i < n - 1; i++)
		{
			if (punctuation.contains(fText[i]) && !fText[i + 1].isSpace())
			{
				fText.insert(i + 1,	' ');
				repeatLoop = true;
				break;
			}
		}
	}

	// break text into phrases - one per line
	// (blank or whitespace-only lines are ignored: they used to create phrases
	// with no words, which crashed the frame alignment below)
	QStringList lines;
	QStringList strList = fText.split('\n', Qt::SkipEmptyParts);
	for (int32 i = 0; i < strList.size(); i++)
	{
		QString line = strList.at(i).trimmed();
		if (!line.isEmpty())
			lines << line;
	}

	// when asked to, reuse the phrases whose text did not change, so that the
	// timing the user adjusted by hand is not thrown away on every keystroke
	QList<LipsyncPhrase *>	oldPhrases = fPhrases;
	QList<int32>			oldIndex;	// for each phrase: where it was before (-1: new)
	QList<bool>				isNew;
	int32					reusedCount = 0;
	int32					searchFrom = 0;

	fPhrases.clear();
	for (int32 i = 0; i < lines.size(); i++)
	{
		LipsyncPhrase *phrase = NULL;
		if (keepExistingTiming)
		{
			for (int32 k = searchFrom; k < oldPhrases.size(); k++)
			{
				// (spaces added or removed between words change nothing)
				if (oldPhrases[k] && oldPhrases[k]->fText.simplified() == lines.at(i).simplified()
						&& oldPhrases[k]->fWords.size() > 0)
				{
					phrase = oldPhrases[k];
					phrase->fText = lines.at(i);
					oldPhrases[k] = NULL;
					oldIndex << k;
					searchFrom = k + 1;
					break;
				}
			}
		}
		if (phrase)
		{
			reusedCount++;
			isNew << false;
		}
		else
		{
			phrase = new LipsyncPhrase;
			phrase->fText = lines.at(i);
			isNew << true;
			oldIndex << -1;
		}
		fPhrases << phrase;
	}

	// A line that was changed (not added): between the same kept phrases there are as many
	// old phrases left as changed lines. Each one keeps its place and its words: only the
	// words that changed are replaced.
	if (keepExistingTiming)
	{
		int32 i = 0;
		while (i < fPhrases.size())
		{
			if (!isNew[i])
			{
				i++;
				continue;
			}
			int32 j = i;
			while (j < fPhrases.size() && isNew[j])
				j++;
			int32 from = (i > 0) ? oldIndex[i - 1] + 1 : 0;
			int32 to = (j < fPhrases.size()) ? oldIndex[j] : oldPhrases.size();
			QList<int32> left;
			for (int32 k = from; k < to; k++)
				if (oldPhrases[k] && !oldPhrases[k]->fWords.isEmpty())
					left << k;
			if (left.size() == j - i)
				for (int32 n = 0; n < left.size(); n++)
				{
					LipsyncPhrase *old = oldPhrases[left[n]];
					// (a line rewritten entirely, with no word in common, is a new phrase)
					QStringList newTokens = fPhrases[i + n]->fText.simplified().split(' ');
					bool common = false;
					for (LipsyncWord *w : old->fWords)
						common = common || newTokens.contains(w->fText);
					if (!common)
						continue;
					oldPhrases[left[n]] = NULL;
					EditPhraseWords(old, fPhrases[i + n]->fText, language);
					delete fPhrases[i + n];
					fPhrases[i + n] = old;
					isNew[i + n] = false;
					oldIndex[i + n] = left[n];
					reusedCount++;
				}
			i = j;
		}
	}
	for (int32 i = 0; i < fPhrases.size(); i++)
		if (isNew[i])
			fPhrases[i]->RunBreakdown(language);
	qDeleteAll(oldPhrases); // phrases that were reused have been set to NULL above

	// safety net: never keep a phrase that has no words
	for (int32 i = fPhrases.size() - 1; i >= 0; i--)
	{
		if (fPhrases[i]->fWords.isEmpty())
		{
			delete fPhrases.takeAt(i);
			isNew.removeAt(i);
		}
	}

	if (fPhrases.isEmpty())
		return;

	// for first-guess frame alignment, count how many phonemes we have
	int32 phonemeCount = 0;
	for (int32 i = 0; i < fPhrases.size(); i++)
		phonemeCount += PhonemeCount(fPhrases[i]);

	if (reusedCount == 0)
	{
		// nothing to preserve: spread the whole text evenly over the audio
		int32 framesPerPhoneme = 1;
		if (audioDuration > 0 && phonemeCount > 0)
		{
			framesPerPhoneme = PG_ROUND((float)audioDuration / (float)phonemeCount);
			if (framesPerPhoneme < 1)
				framesPerPhoneme = 1;
		}

		// finally, assign frames based on phoneme durations
		int32 curFrame = 0;
		for (int32 i = 0; i < fPhrases.size(); i++)
		{
			LipsyncPhrase *phrase = fPhrases[i];
			for (int32 j = 0; j < phrase->fWords.size(); j++)
			{
				LipsyncWord *word = phrase->fWords[j];
				for (int32 k = 0; k < word->fPhonemes.size(); k++)
				{
					LipsyncPhoneme *phoneme = word->fPhonemes[k];
					phoneme->fFrame = curFrame;
					curFrame += framesPerPhoneme;
				} // for k
				if (word->fPhonemes.size() == 0)
				{ // deal with unknown words
					word->fStartFrame = curFrame;
					word->fEndFrame = curFrame + 3;
					curFrame += 4;
				}
				else
				{
					word->fStartFrame = word->fPhonemes.at(0)->fFrame;
					word->fEndFrame = word->fPhonemes.last()->fFrame + framesPerPhoneme - 1;
				}
			} // for j
			phrase->fStartFrame = phrase->fWords[0]->fStartFrame;
			phrase->fEndFrame = phrase->fWords.last()->fEndFrame;
		} // for i
		return;
	}

	// Some phrases kept their timing. Place each run of new (or edited) phrases
	// in the free space between its neighbours, proportionally to its phonemes.
	real defaultFramesPerPhoneme = 1.0f;
	if (audioDuration > 0 && phonemeCount > 0)
		defaultFramesPerPhoneme = PG_MAX(1.0f, (real)audioDuration / (real)phonemeCount);

	int32 i = 0;
	while (i < fPhrases.size())
	{
		if (!isNew[i])
		{
			i++;
			continue;
		}
		int32 j = i;
		while (j < fPhrases.size() && isNew[j])
			j++;
		// phrases [i, j) are new

		int32 runPhonemes = 0;
		for (int32 k = i; k < j; k++)
			runPhonemes += PhonemeCount(fPhrases[k]);
		runPhonemes = PG_MAX(runPhonemes, 1);

		int32 gapStart = (i > 0) ? fPhrases[i - 1]->fEndFrame + 1 : 0;
		int32 gapEnd;
		if (j < fPhrases.size())
			gapEnd = fPhrases[j]->fStartFrame - 1;
		else
			gapEnd = PG_MAX(audioDuration, gapStart);
		int32 gapLength = gapEnd - gapStart + 1;
		int32 minLength = 2 * (j - i);

		real framesPerPhoneme;
		if (gapLength >= minLength)
			framesPerPhoneme = (real)gapLength / (real)runPhonemes;
		else // no room left: give the phrases a normal length, the user can drag them into place
			framesPerPhoneme = defaultFramesPerPhoneme;

		real curFrame = (real)gapStart;
		for (int32 k = i; k < j; k++)
		{
			LipsyncPhrase *phrase = fPhrases[k];
			real length = PG_MAX(2.0f, PhonemeCount(phrase) * framesPerPhoneme);
			phrase->fStartFrame = PG_ROUND(curFrame);
			curFrame += length;
			phrase->fEndFrame = PG_MAX(phrase->fStartFrame + 1, PG_ROUND(curFrame) - 1);
			LayoutPhrase(phrase);
		}
		i = j;
	}
}

int32 LipsyncVoice::PhonemeCount(LipsyncPhrase *phrase)
{
	int32 count = 0;
	for (int32 i = 0; i < phrase->fWords.size(); i++)
	{
		if (phrase->fWords[i]->fPhonemes.size() == 0) // unknown words get 4 frames
			count += 4;
		else
			count += phrase->fWords[i]->fPhonemes.size();
	}
	return count;
}

void LipsyncVoice::RepositionPhrase(LipsyncPhrase *phrase, int32 audioDuration)
{
	int id = fPhrases.indexOf(phrase);

	if ((id > 0) && (phrase->fStartFrame < fPhrases[id - 1]->fEndFrame + 1))
	{
		phrase->fStartFrame = fPhrases[id - 1]->fEndFrame + 1;
		if (phrase->fEndFrame < phrase->fStartFrame + 1)
			phrase->fEndFrame = phrase->fStartFrame + 1;
	}
	if ((id < fPhrases.size() - 1) && (phrase->fEndFrame > fPhrases[id + 1]->fStartFrame - 1))
	{
		phrase->fEndFrame = fPhrases[id + 1]->fStartFrame - 1;
		if (phrase->fStartFrame > phrase->fEndFrame - 1)
			phrase->fStartFrame = phrase->fEndFrame - 1;
	}
	if (phrase->fStartFrame < 0)
		phrase->fStartFrame = 0;
	if (phrase->fEndFrame > audioDuration)
		phrase->fEndFrame = audioDuration;
	if (phrase->fStartFrame > phrase->fEndFrame - 1)
		phrase->fStartFrame = phrase->fEndFrame - 1;

	LayoutPhrase(phrase);
}

void LipsyncVoice::EditPhraseWords(LipsyncPhrase *phrase, const QString &line, const QString &language)
{
	LipsyncPhrase fresh;
	fresh.fText = line;
	fresh.RunBreakdown(language);
	QList<LipsyncWord *> oldWords = phrase->fWords;
	QList<LipsyncWord *> newWords = fresh.fWords;
	fresh.fWords.clear(); // (the words used are moved into the phrase; the others deleted below)
	int32 n = oldWords.size(), m = newWords.size();

	// the words that did not change: longest common sequence
	QVector<QVector<int32>> lcs(n + 1, QVector<int32>(m + 1, 0));
	for (int32 a = n - 1; a >= 0; a--)
		for (int32 b = m - 1; b >= 0; b--)
			lcs[a][b] = (oldWords[a]->fText == newWords[b]->fText) ? lcs[a + 1][b + 1] + 1
																  : PG_MAX(lcs[a + 1][b], lcs[a][b + 1]);
	// alignment: 'm' unchanged, 'd' old word gone, 'i' new word
	QString ops;
	{
		int32 x = 0, y = 0;
		while (x < n || y < m)
		{
			if (x < n && y < m && oldWords[x]->fText == newWords[y]->fText && lcs[x][y] == lcs[x + 1][y + 1] + 1)
			{
				ops += 'm';
				x++;
				y++;
			}
			else if (x < n && (y >= m || lcs[x + 1][y] >= lcs[x][y + 1]))
			{
				ops += 'd';
				x++;
			}
			else
			{
				ops += 'i';
				y++;
			}
		}
	}
	QList<LipsyncWord *> result;
	QList<LipsyncWord *> toDelete;
	int32 a = 0, b = 0, o = 0;
	while (o < ops.size())
	{
		if (ops[o] == 'm')
		{ // unchanged: the old word, as it is
			result << oldWords[a];
			toDelete << newWords[b];
			a++;
			b++;
			o++;
			continue;
		}
		// a run of changed words: old [a, a2) replaced by new [b, b2)
		int32 a2 = a, b2 = b;
		while (o < ops.size() && ops[o] != 'm')
		{
			if (ops[o] == 'd')
				a2++;
			else
				b2++;
			o++;
		}
		// the time they get: the time of the words they replace, or (only added words)
		// the space between the words around them
		int32 slotStart, slotEnd;
		LipsyncWord *before = result.isEmpty() ? NULL : result.last();
		LipsyncWord *after = (a2 < n) ? oldWords[a2] : NULL;
		if (a2 > a)
		{
			slotStart = oldWords[a]->fStartFrame;
			slotEnd = oldWords[a2 - 1]->fEndFrame;
		}
		else
		{
			slotStart = before ? before->fEndFrame + 1 : phrase->fStartFrame;
			slotEnd = after ? after->fStartFrame - 1 : phrase->fEndFrame;
			if (before && !after)
				slotEnd = PG_MAX(slotEnd, phrase->fEndFrame);
		}
		for (int32 k = a; k < a2; k++)
			toDelete << oldWords[k];
		if (b2 > b)
		{
			int32 needed = 0, weight = 0;
			for (int32 k = b; k < b2; k++)
			{
				needed += newWords[k]->MinLength();
				weight += PG_MAX(1, newWords[k]->fPhonemes.size());
			}
			// not enough time: borrowed from the word before, then the word after
			// (which then also changes: it is marked too)
			int32 missing = needed - (slotEnd - slotStart + 1);
			if (missing > 0 && before)
			{
				int32 take = PG_MIN(missing, before->fEndFrame - before->fStartFrame + 1 - before->MinLength());
				if (take > 0)
				{
					before->fEndFrame -= take;
					slotStart -= take;
					before->fEdited = true;
					missing -= take;
				}
			}
			if (missing > 0 && after)
			{
				int32 take = PG_MIN(missing, after->fEndFrame - after->fStartFrame + 1 - after->MinLength());
				if (take > 0)
				{
					after->fStartFrame += take;
					slotEnd += take;
					after->fEdited = true;
					missing -= take;
				}
			}
			if (missing > 0)
				slotEnd += missing; // (still too short: the phrase gets longer)
			int32 length = slotEnd - slotStart + 1;
			int32 extra = length - needed, cur = slotStart, used = 0;
			for (int32 k = b; k < b2; k++)
			{
				LipsyncWord *w = newWords[k];
				used += PG_MAX(1, w->fPhonemes.size());
				int32 end = slotStart + needed + extra * used / weight - 1;
				int32 minEnd = cur + w->MinLength() - 1;
				w->fStartFrame = cur;
				w->fEndFrame = (k == b2 - 1) ? slotEnd : PG_MAX(minEnd, PG_MIN(end, slotEnd));
				// (the words before it took at least their minimum: keep room for the next ones)
				int32 restMin = 0;
				for (int32 r = k + 1; r < b2; r++)
					restMin += newWords[r]->MinLength();
				w->fEndFrame = PG_MIN(w->fEndFrame, slotEnd - restMin);
				w->fEndFrame = PG_MAX(w->fEndFrame, minEnd);
				w->fEdited = true;
				cur = w->fEndFrame + 1;
				result << w;
			}
		}
		a = a2;
		b = b2;
	}
	qDeleteAll(toDelete);

	phrase->fWords = result;
	phrase->fText = line;
	if (!result.isEmpty())
	{
		phrase->fStartFrame = PG_MIN(phrase->fStartFrame, result.first()->fStartFrame);
		phrase->fEndFrame = PG_MAX(phrase->fEndFrame, result.last()->fEndFrame);
	}
	// the mouths of the new words (and of a word that lent them time) are spread inside them
	for (int32 k = 0; k < result.size(); k++)
		if (result[k]->fEdited)
		{
			LipsyncWord *w = result[k];
			int32 frames = w->fEndFrame - w->fStartFrame + 1;
			int32 count = w->fPhonemes.size();
			for (int32 p = 0; p < count; p++)
				w->fPhonemes[p]->fFrame = w->fStartFrame + (frames * p) / PG_MAX(1, count);
		}
}

void LipsyncVoice::StretchPhraseStart(LipsyncPhrase *phrase, int32 frame)
{
	int id = fPhrases.indexOf(phrase);
	if (id < 0 || phrase->fWords.isEmpty())
		return;
	LipsyncWord *first = phrase->fWords.first();
	int32 minStart = (id > 0) ? fPhrases[id - 1]->fEndFrame + 1 : 0;
	int32 maxStart = first->fEndFrame - first->MinLength() + 1;
	frame = PG_MIN(frame, maxStart);
	frame = PG_MAX(frame, minStart);
	phrase->fStartFrame = frame;
	first->fStartFrame = frame;
	phrase->RepositionWord(first); // (its mouths are spread again inside it)
}

QList<LipsyncVoice::WordState> LipsyncVoice::Snapshot(LipsyncPhrase *phrase)
{
	QList<WordState> list;
	for (LipsyncWord *w : phrase->fWords)
	{
		WordState s;
		s.start = w->fStartFrame;
		s.end = w->fEndFrame;
		s.edited = w->fEdited;
		for (LipsyncPhoneme *p : w->fPhonemes)
			s.mouths << p->fFrame;
		list << s;
	}
	return list;
}

void LipsyncVoice::StretchPhraseEdge(LipsyncPhrase *phrase, int32 end, int32 frame, const QList<WordState> &before,
									 bool push, int32 audioDuration)
{
	int id = fPhrases.indexOf(phrase);
	int32 n = phrase->fWords.size();
	if (id < 0 || n == 0 || before.size() != n)
		return;
	QList<int32> minLength;
	int32 total = 0;
	for (LipsyncWord *w : phrase->fWords)
	{
		minLength << w->MinLength();
		total += minLength.last();
	}
	QList<int32> start, stop;
	for (const WordState &s : before)
	{
		start << s.start;
		stop << s.end;
	}
	if (end == 0)
	{
		int32 phraseEnd = before.last().end;
		int32 lowest = (id > 0) ? fPhrases[id - 1]->fEndFrame + 1 : 0;
		// without Ctrl, the first word, at its smallest, is carried along into the silence before
		// the next word (it does not touch the others); with Ctrl it pushes them too
		int32 highest = push ? phraseEnd - total + 1
							 : ((n > 1) ? before[1].start - minLength.first() : phraseEnd - minLength.first() + 1);
		highest = PG_MAX(highest, before.first().end - minLength.first() + 1);
		frame = PG_MAX(PG_MIN(frame, highest), lowest);
		int32 from = frame; // where the next word may start
		for (int32 i = 0; i < n; i++)
		{
			start[i] = (i == 0) ? frame : PG_MAX(before[i].start, from);
			stop[i] = PG_MAX(before[i].end, start[i] + minLength[i] - 1);
			from = stop[i] + 1;
		}
		phrase->fStartFrame = frame;
	}
	else
	{
		int32 phraseStart = before.first().start;
		int32 highest = (id < fPhrases.size() - 1) ? fPhrases[id + 1]->fStartFrame - 1
												   : PG_MAX(audioDuration, before.last().end);
		int32 lowest = push ? phraseStart + total - 1
							: ((n > 1) ? before[n - 2].end + minLength.last() : phraseStart + minLength.last() - 1);
		lowest = PG_MIN(lowest, before.last().start + minLength.last() - 1);
		frame = PG_MIN(PG_MAX(frame, lowest), highest);
		int32 upTo = frame; // where the word before may end
		for (int32 i = n - 1; i >= 0; i--)
		{
			stop[i] = (i == n - 1) ? frame : PG_MIN(before[i].end, upTo);
			start[i] = PG_MIN(before[i].start, stop[i] - minLength[i] + 1);
			upTo = start[i] - 1;
		}
		phrase->fEndFrame = frame;
	}
	int32 edge = (end == 0) ? 0 : n - 1;
	for (int32 i = 0; i < n; i++)
	{
		LipsyncWord *w = phrase->fWords[i];
		w->fStartFrame = start[i];
		w->fEndFrame = stop[i];
		bool moved = start[i] != before[i].start || stop[i] != before[i].end;
		if (!moved)
		{ // (back where it was)
			for (int32 p = 0; p < w->fPhonemes.size() && p < before[i].mouths.size(); p++)
				w->fPhonemes[p]->fFrame = before[i].mouths[p];
			w->fEdited = before[i].edited;
			continue;
		}
		// its mouths: the rules of a word stretched by that end (stuck mouths stay together)
		LipsyncPhrase::PlaceMouths(w, end, before[i].mouths, before[i].end);
		// pushed by Ctrl (not just the word at the edge stretching): to be checked
		bool pushed = (i != edge) || (end == 0 ? stop[i] != before[i].end : start[i] != before[i].start);
		w->fEdited = before[i].edited || pushed;
	}
}

void LipsyncVoice::StretchPhraseEnd(LipsyncPhrase *phrase, int32 frame, int32 audioDuration)
{
	int id = fPhrases.indexOf(phrase);
	if (id < 0 || phrase->fWords.isEmpty())
		return;
	LipsyncWord *last = phrase->fWords.last();
	int32 maxEnd = (id < fPhrases.size() - 1) ? fPhrases[id + 1]->fStartFrame - 1 : PG_MAX(audioDuration, phrase->fEndFrame);
	int32 minEnd = last->fStartFrame + last->MinLength() - 1;
	frame = PG_MAX(frame, minEnd);
	frame = PG_MIN(frame, maxEnd);
	phrase->fEndFrame = frame;
	last->fEndFrame = frame;
	phrase->RepositionWord(last);
}

void LipsyncVoice::MovePhrase(LipsyncPhrase *phrase, int32 delta, int32 audioDuration)
{
	// Move the phrase as a block: it stops against its neighbours (or the ends of
	// the audio) instead of being squeezed, and keeps all its word/phoneme timing.
	int id = fPhrases.indexOf(phrase);
	if (id < 0 || delta == 0)
		return;
	int32 minStart = (id > 0) ? fPhrases[id - 1]->fEndFrame + 1 : 0;
	int32 maxEnd = (id < fPhrases.size() - 1) ? fPhrases[id + 1]->fStartFrame - 1 : PG_MAX(audioDuration, phrase->fEndFrame);
	if (phrase->fStartFrame + delta < minStart)
		delta = minStart - phrase->fStartFrame;
	if (phrase->fEndFrame + delta > maxEnd)
		delta = maxEnd - phrase->fEndFrame;
	if (phrase->fStartFrame + delta < minStart) // no room at all
		delta = 0;
	phrase->Shift(delta);
}

// Breaks down every word again (e.g. after a change of language) but keeps the
// timing of phrases and words; phonemes are spread inside each word.
void LipsyncVoice::RebreakWords()
{
	for (int32 p = 0; p < fPhrases.size(); p++)
	{
		LipsyncPhrase *phrase = fPhrases[p];
		bool tooShort = false;
		for (int32 w = 0; w < phrase->fWords.size(); w++)
		{
			LipsyncWord *word = phrase->fWords[w];
			phrase->BreakdownWord(w, fLanguage);
			if (word->fEndFrame - word->fStartFrame + 1 < word->fPhonemes.size())
				tooShort = true;
		}
		if (tooShort)
			LayoutPhrase(phrase); // a word got more sounds than it has frames: share the phrase again
		else
		{
			for (int32 w = 0; w < phrase->fWords.size(); w++)
				phrase->RepositionWord(phrase->fWords[w]);
		}
	}
}

// Frame-rate conversion: a frame f becomes f * ratio. Start frames are rounded,
// end frames are converted as "the start of the next frame" so that durations
// are kept and neighbours never overlap.
static int32 ScaleStart(int32 frame, double ratio)
{
	return (int32)qRound(frame * ratio);
}

static int32 ScaleEnd(int32 frame, int32 newStart, double ratio)
{
	return PG_MAX(newStart, (int32)qRound((frame + 1) * ratio) - 1);
}

// Least-squares isotonic regression (pool adjacent violators): the
// non-decreasing sequence closest to y.
static QVector<double> IsotonicFit(const QVector<double> &y)
{
	QVector<double> sum;
	QVector<int> count;
	for (int i = 0; i < y.size(); i++)
	{
		sum << y[i];
		count << 1;
		while (sum.size() > 1 && sum[sum.size() - 2] / count[count.size() - 2] > sum.last() / count.last())
		{
			sum[sum.size() - 2] += sum.last();
			count[count.size() - 2] += count.last();
			sum.removeLast();
			count.removeLast();
		}
	}
	QVector<double> fit;
	for (int b = 0; b < sum.size(); b++)
		for (int k = 0; k < count[b]; k++)
			fit << sum[b] / count[b];
	return fit;
}

int32 LipsyncVoice::ScaleTiming(double ratio)
{
	int32 squeezed = 0;
	for (int32 p = 0; p < fPhrases.size(); p++)
	{
		LipsyncPhrase *phrase = fPhrases[p];
		phrase->fStartFrame = ScaleStart(phrase->fStartFrame, ratio);
		phrase->fEndFrame = ScaleEnd(phrase->fEndFrame, phrase->fStartFrame, ratio);
		if (p > 0 && phrase->fStartFrame <= fPhrases[p - 1]->fEndFrame)
		{ // only possible with a very large reduction of the frame rate
			phrase->fStartFrame = fPhrases[p - 1]->fEndFrame + 1;
			phrase->fEndFrame = PG_MAX(phrase->fEndFrame, phrase->fStartFrame + 1);
		}
		// free space up to the next phrase (converted the same way)
		int32 room = (p < fPhrases.size() - 1) ? ScaleStart(fPhrases[p + 1]->fStartFrame, ratio) - 1 : phrase->fEndFrame + 1000000;

		// Every sound must keep its own frame. With a lower frame rate this is
		// not always the case after rounding, so the sounds of the phrase are
		// placed as close as possible to their converted position while keeping
		// one frame each (isotonic regression: s[i+1] >= s[i] + length[i]).
		// A word without sounds (volume-based) is one block of its own length.
		struct Cell { LipsyncWord *word; LipsyncPhoneme *phoneme; double target; int32 length; };
		QVector<Cell> cells;
		QVector<int32> wordStart, wordEnd;
		for (int32 w = 0; w < phrase->fWords.size(); w++)
		{
			LipsyncWord *word = phrase->fWords[w];
			int32 start = ScaleStart(word->fStartFrame, ratio);
			wordStart << start;
			wordEnd << ScaleEnd(word->fEndFrame, start, ratio);
			if (word->fPhonemes.isEmpty())
				cells.append({ word, NULL, word->fStartFrame * ratio, wordEnd.last() - start + 1 });
			for (int32 i = 0; i < word->fPhonemes.size(); i++)
				cells.append({ word, word->fPhonemes[i], word->fPhonemes[i]->fFrame * ratio, 1 });
		}
		if (cells.isEmpty())
			continue;

		QVector<double> shifted;
		QVector<int32> before; // total length of the cells before each one
		int32 total = 0;
		for (int i = 0; i < cells.size(); i++)
		{
			before << total;
			shifted << cells[i].target - total;
			total += cells[i].length;
		}
		double lowest = phrase->fStartFrame;
		double highest = room - total + 1;
		if (lowest > highest)
		{ // the sounds cannot fit at this frame rate: share the phrase evenly
			LayoutPhrase(phrase);
			squeezed++;
			continue;
		}
		QVector<double> fit = IsotonicFit(shifted);
		QVector<int32> cellStart;
		for (int i = 0; i < cells.size(); i++)
			cellStart << (int32)qRound(qBound(lowest, fit[i], highest)) + before[i];

		// put the sounds and words on their new frames
		int s = 0;
		QVector<int32> first, last;
		for (int32 w = 0; w < phrase->fWords.size(); w++)
		{
			LipsyncWord *word = phrase->fWords[w];
			int32 firstCell = s;
			if (word->fPhonemes.isEmpty())
				s++;
			for (int32 i = 0; i < word->fPhonemes.size(); i++, s++)
				word->fPhonemes[i]->fFrame = cellStart[s];
			first << cellStart[firstCell];
			last << cellStart[s - 1] + cells[s - 1].length - 1;
		}
		for (int32 w = 0; w < phrase->fWords.size(); w++)
		{ // each word starts at/before its first sound, ends at/after its last one, without touching its neighbours
			int32 minStart = (w > 0) ? last[w - 1] + 1 : phrase->fStartFrame;
			wordStart[w] = qMin(PG_MAX(wordStart[w], minStart), first[w]);
		}
		for (int32 w = 0; w < phrase->fWords.size(); w++)
		{
			int32 maxEnd = (w < phrase->fWords.size() - 1) ? wordStart[w + 1] - 1 : room;
			phrase->fWords[w]->fStartFrame = wordStart[w];
			phrase->fWords[w]->fEndFrame = PG_MAX(qMin(wordEnd[w], maxEnd), last[w]);
		}
		phrase->fStartFrame = qMin(phrase->fStartFrame, phrase->fWords.first()->fStartFrame);
		phrase->fEndFrame = PG_MAX(phrase->fEndFrame, phrase->fWords.last()->fEndFrame);
	}
	return squeezed;
}

void LipsyncVoice::LayoutPhrase(LipsyncPhrase *phrase)
{
	// for first-guess frame alignment, count how many phonemes we have
	int32 frameDuration = phrase->fEndFrame - phrase->fStartFrame + 1;
	int32 phonemeCount = PhonemeCount(phrase);

	// now divide up the total time by phonemes
	float framesPerPhoneme = 1.0f;
	if (frameDuration > 0 && phonemeCount > 0)
	{
		framesPerPhoneme = (float)frameDuration / (float)phonemeCount;
		if (framesPerPhoneme < 1.0f)
			framesPerPhoneme = 1.0f;
	}

	// finally, assign frames based on phoneme durations
	float curFrame = phrase->fStartFrame;
	for (int32 i = 0; i < phrase->fWords.size(); i++)
	{
		LipsyncWord *word = phrase->fWords[i];
		for (int32 j = 0; j < word->fPhonemes.size(); j++)
		{
			word->fPhonemes[j]->fFrame = PG_ROUND(curFrame);
			curFrame += framesPerPhoneme;
		}
		if (word->fPhonemes.size() == 0) // deal with unknown words
		{
			word->fStartFrame = PG_ROUND(curFrame);
			word->fEndFrame = word->fStartFrame + 3;
			curFrame += 4.0f;
		}
		else
		{
			word->fStartFrame = word->fPhonemes[0]->fFrame;
			word->fEndFrame = word->fPhonemes.last()->fFrame + PG_ROUND(framesPerPhoneme) - 1;
		}
	}
	// Apply the word constraints only once every word has its new frames:
	// doing it inside the loop above compared each word with the *old* position
	// of the next one, which collapsed words onto a single frame when a phrase
	// was moved far from where it was.
	for (int32 i = 0; i < phrase->fWords.size(); i++)
		phrase->RepositionWord(phrase->fWords[i]);
}

QString LipsyncVoice::GetPhonemeAtFrame(int32 frame)
{
	for (int32 i = 0; i < fPhrases.size(); i++)
	{
		LipsyncPhrase *phrase = fPhrases[i];
		if (frame >= phrase->fStartFrame && frame <= phrase->fEndFrame)
		{ // we found the phrase that contains this frame
			for (int32 j = 0; j < phrase->fWords.size(); j++)
			{
				LipsyncWord *word = phrase->fWords[j];
				if (frame >= word->fStartFrame && frame <= word->fEndFrame)
				{ // we found the word that contains this frame
					if (word->fPhonemes.size() > 0)
					{
						for (int32 k = word->fPhonemes.size() - 1; k >= 0; k--)
						{
							if (frame >= word->fPhonemes[k]->fFrame)
							{
								return word->fPhonemes[k]->fText;
							}
						}
					}
					else
					{ // volume-based breakdown
						return "";
					}
				}
			}
		}
	}

	return "rest";
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

QList<QString>				LipsyncDoc::Phonemes;
QHash<QString, QString>		LipsyncDoc::DictionaryToPhonemeMap;
QHash<QString, QStringList>	LipsyncDoc::PhonemeDictionary;

LipsyncDoc::LipsyncDoc()
{
	fDirty = false;
	fFps = 24;
	fAudioDuration = 0;
	fAudioPlayer = NULL;
	fAudioExtractor = NULL;
	fMaxAmplitude = 1.0f;
	fCurrentVoice = NULL;
	fInFrame = fOutFrame = -1;
}

LipsyncDoc::~LipsyncDoc()
{
	if (fAudioPlayer)
	{
		fAudioPlayer->stop();
		delete fAudioPlayer;
		fAudioPlayer = NULL;
	}
	if (fAudioExtractor)
	{
		delete fAudioExtractor;
		fAudioExtractor = NULL;
	}
	while (!fVoices.isEmpty())
		delete fVoices.takeFirst();
}

void LipsyncDoc::LoadDictionaries()
{
	if (PhonemeDictionary.size() > 0)
		return;

	QFile	*f;

	f = new QFile(":/dictionaries/dictionaries/standard_dictionary");
	if (f->open(QIODevice::ReadOnly | QIODevice::Text))
	{
		LoadDictionary(f);
		f->close();
	}
	delete f;

	f = new QFile(":/dictionaries/dictionaries/extended_dictionary");
	if (f->open(QIODevice::ReadOnly | QIODevice::Text))
	{
		LoadDictionary(f);
		f->close();
	}
	delete f;

	f = new QFile(":/dictionaries/dictionaries/user_dictionary");
	if (f->open(QIODevice::ReadOnly | QIODevice::Text))
	{
		LoadDictionary(f);
		f->close();
	}
	delete f;

	f = new QFile(":/dictionaries/dictionaries/phoneme_mapping");
	if (f->open(QIODevice::ReadOnly | QIODevice::Text))
	{
		while (!f->atEnd())
		{
			QString line = f->readLine();
			line = line.trimmed();
			if (line.left(1) == "#" || line.length() == 0)
				continue; // skip comments

			QStringList strList = line.split(' ', Qt::SkipEmptyParts);
			if (strList.size() > 1)
			{
				if (strList[0] == ".")
					Phonemes << strList.at(1);
				else
					DictionaryToPhonemeMap.insert(strList.at(0), strList.at(1));
			}
		}
		f->close();
	}
	delete f;
}

void LipsyncDoc::LoadDictionary(QFile *f)
{
	while (!f->atEnd())
	{
		QString line = f->readLine();
		line = line.trimmed();
		if (line.left(1) == "#" || line.length() == 0)
			continue; // skip comments

		QStringList strList = line.split(' ', Qt::SkipEmptyParts);
		if (strList.size() > 1)
		{
			if (!PhonemeDictionary.contains(strList.at(0)))
				PhonemeDictionary.insert(strList.at(0), strList);
		}
	}
}

// Returns true if the bytes are valid UTF-8 (checked by hand, so that the result
// does not depend on the Qt version).
static bool IsValidUtf8(const QByteArray &data)
{
	const unsigned char *p = (const unsigned char *)data.constData();
	int n = data.size();
	for (int i = 0; i < n; )
	{
		unsigned char c = p[i];
		int extra;
		if (c < 0x80)
			extra = 0;
		else if (c >= 0xC2 && c <= 0xDF)
			extra = 1;
		else if (c >= 0xE0 && c <= 0xEF)
			extra = 2;
		else if (c >= 0xF0 && c <= 0xF4)
			extra = 3;
		else
			return false;
		for (int k = 1; k <= extra; k++)
		{
			if (i + k >= n || (p[i + k] & 0xC0) != 0x80)
				return false;
		}
		// reject overlong forms, UTF-16 surrogates and values above U+10FFFF
		if ((c == 0xE0 && p[i + 1] < 0xA0) || (c == 0xED && p[i + 1] > 0x9F) ||
				(c == 0xF0 && p[i + 1] < 0x90) || (c == 0xF4 && p[i + 1] > 0x8F))
			return false;
		i += extra + 1;
	}
	return true;
}

// Decodes a .pgo file: UTF-8 when valid (files written by this version),
// otherwise Windows-1252, the 8-bit encoding used by older Papagayo versions on
// Windows (a superset of Latin-1 that also has ' " and other typographic marks).
QString LipsyncDoc::DecodeText(const QByteArray &data)
{
	if (IsValidUtf8(data))
		return QString::fromUtf8(data);

	static const ushort cp1252[32] = {
		0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x017D, 0x008F,
		0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178
	};
	QString result;
	result.reserve(data.size());
	for (int i = 0; i < data.size(); i++)
	{
		unsigned char c = (unsigned char)data.at(i);
		if (c >= 0x80 && c <= 0x9F)
			result += QChar(cp1252[c - 0x80]);
		else
			result += QChar(c); // identical to Latin-1 for every other byte
	}
	return result;
}

bool LipsyncDoc::Open(const QString &path)
{
	QFile			*f;
	QString			str;
	QString			tempPath;
	int32			numVoices;

	f = new QFile(path);
	if (!f->open(QIODevice::ReadOnly | QIODevice::Text))
	{
		delete f;
		return false;
	}

	// Papagayo files are written in UTF-8, but older files (and the bundled
	// samples) use the system's 8-bit encoding: read UTF-8 when the data is valid
	// UTF-8, otherwise fall back to Latin-1, so that the result no longer
	// depends on the operating system.
	QByteArray data = f->readAll();
	f->close();
	delete f;
	f = NULL;
	QString fileText = DecodeText(data);
	if (fileText.startsWith(QChar(0xFEFF))) // byte order mark
		fileText.remove(0, 1);
	QTextStream in(&fileText, QIODevice::ReadOnly);

	str = in.readLine(); // the header
	if (!str.trimmed().startsWith("lipsync version"))
		return false;

	if (fAudioPlayer)
	{
		fAudioPlayer->stop();
		delete fAudioPlayer;
		fAudioPlayer = NULL;
	}
	if (fAudioExtractor)
	{
		delete fAudioExtractor;
		fAudioExtractor = NULL;
	}
	while (!fVoices.isEmpty())
		delete fVoices.takeFirst();
	fCurrentVoice = NULL;

	fPath = path;
	tempPath = in.readLine().trimmed();
	QFileInfo audioFileInfo(tempPath);
	if (!audioFileInfo.isAbsolute())
	{
		QFileInfo fileInfo(path);
		QDir dir = fileInfo.absoluteDir();
		tempPath = dir.absoluteFilePath(tempPath);
	}
	fAudioPath = tempPath;

	fFps = in.readLine().toInt();
	fFps = PG_CLAMP(fFps, 1, 120);
	fAudioDuration = in.readLine().toInt();

	numVoices = in.readLine().toInt();
	for (int i = 0; i < numVoices; i++)
	{
		LipsyncVoice	*voice = new LipsyncVoice("");
		voice->Open(in);
		fVoices << voice;
	}
	ReadExtraSections(in);

	OpenAudio(fAudioPath); // keeps the frame rate read from the file
	if (fVoices.size() > 0)
		fCurrentVoice = fVoices[0];

	fDirty = false;
	return true;
}

void LipsyncDoc::OpenAudio(const QString &path)
{
	fDirty = true;
	fMaxAmplitude = 1.0f;

	if (fAudioPlayer)
	{
		fAudioPlayer->stop();
		delete fAudioPlayer;
		fAudioPlayer = NULL;
	}
	if (fAudioExtractor)
	{
		delete fAudioExtractor;
		fAudioExtractor = NULL;
	}

	fAudioPath = path;
	fAudioPlayer = new QMediaPlayer;
	//connect(player, SIGNAL(positionChanged(qint64)), this, SLOT(positionChanged(qint64)));
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
	// Qt 6: a player needs an explicit audio output to make any sound
	fAudioPlayer->setAudioOutput(new QAudioOutput(fAudioPlayer));
	fAudioPlayer->setSource(QUrl::fromLocalFile(fAudioPath));
#else
	fAudioPlayer->setMedia(QUrl::fromLocalFile(fAudioPath));
#endif
	if (fAudioPlayer->error())
	{
		delete fAudioPlayer;
		fAudioPlayer = NULL;
	}
	else
	{
		// note: the frame rate is no longer forced to 24 here - that silently
		// changed the fps of every .pgo file on reopening
		fAudioExtractor = new AudioExtractor(path);
		if (fAudioExtractor->IsValid())
		{
			real f = fAudioExtractor->Duration() * fFps;
			fAudioDuration = PG_ROUND(f);
			fMaxAmplitude = 0.001f;
			real time = 0.0f, sampleDur = 1.0f / 24.0f;
			while (time < fAudioExtractor->Duration())
			{
				real amp = fAudioExtractor->GetRMSAmplitude(time, sampleDur);
				if (amp > fMaxAmplitude)
					fMaxAmplitude = amp;
				time += sampleDur;
			}
		}
		else
		{
			delete fAudioExtractor;
			fAudioExtractor = NULL;
		}
	}

	if (fVoices.size() == 0)
	{
		fCurrentVoice = new LipsyncVoice(tr("Voice 1"));
		fVoices << fCurrentVoice;
	}
}

bool LipsyncDoc::Save()
{
	if (fPath.isEmpty())
		return false;

	QFile			*f;

	f = new QFile(fPath);
	if (!f->open(QIODevice::WriteOnly | QIODevice::Text))
	{
		delete f;
		return false;
	}

	if (fAudioExtractor && fAudioExtractor->IsValid())
	{
		real f = fAudioExtractor->Duration() * fFps;
		fAudioDuration = PG_ROUND(f);
	}

	QTextStream out(f);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
	out.setEncoding(QStringConverter::Utf8);
#else
	out.setCodec("UTF-8");
#endif

	out << "lipsync version 1" << Qt::endl;

	QFileInfo docInfo(fPath);
	QFileInfo audioInfo(fAudioPath);
	QString audioPath = fAudioPath;
	if (audioInfo.absoluteDir() == docInfo.absoluteDir())
	{
		audioPath = audioInfo.fileName();
	}

	out << audioPath << Qt::endl;
	out << fFps << Qt::endl;
	out << fAudioDuration << Qt::endl;

	out << fVoices.size() << Qt::endl;
	for (int i = 0; i < fVoices.size(); i++)
	{
		fVoices[i]->Save(out);
	}
	WriteVoiceLanguages(out);
	WritePhraseLocks(out);
	WriteEditedWords(out);
	if (fInFrame >= 0 || fOutFrame >= 0)
		out << "play_region " << fInFrame << ' ' << fOutFrame << '\n';

	out.flush();
	bool ok = (f->error() == QFileDevice::NoError);
	f->close();
	delete f;
	if (ok)
		fDirty = false;
	return ok;
}

// Undo support: a snapshot of everything the user can edit (frame rate, voices,
// current voice), in the same text format as the .pgo file.
QString LipsyncDoc::SaveState()
{
	QString state;
	QTextStream out(&state);
	out << fFps << '\n';
	out << fVoices.indexOf(fCurrentVoice) << '\n';
	out << fVoices.size() << '\n';
	for (int i = 0; i < fVoices.size(); i++)
		fVoices[i]->Save(out);
	WriteVoiceLanguages(out);
	WritePhraseLocks(out);
	WriteEditedWords(out);
	// the In/Out points are part of the undo history (Ctrl+Z after Clear Selection...)
	out << "play_region " << fInFrame << ' ' << fOutFrame << '\n';
	out.flush();
	return state;
}

void LipsyncDoc::RestoreState(const QString &state)
{
	QString copy = state;
	QTextStream in(&copy, QIODevice::ReadOnly);
	int32 fps = in.readLine().toInt();
	int32 current = in.readLine().toInt();
	int32 numVoices = in.readLine().toInt();

	qDeleteAll(fVoices);
	fVoices.clear();
	fCurrentVoice = NULL;
	for (int32 i = 0; i < numVoices; i++)
	{
		LipsyncVoice *voice = new LipsyncVoice("");
		voice->Open(in);
		fVoices << voice;
	}
	bool hasRegion = state.contains("\nplay_region ");
	ReadExtraSections(in);
	if (fps >= 1 && fps != fFps)
	{ // undo/redo of a frame-rate change
		if (!hasRegion)
		{ // (an old snapshot without the In/Out points: keep them at the same moment of the audio)
			double ratio = (double)PG_CLAMP(fps, 1, 120) / (double)fFps;
			if (fInFrame >= 0)
				fInFrame = ScaleStart(fInFrame, ratio);
			if (fOutFrame >= 0)
				fOutFrame = ScaleEnd(fOutFrame, PG_MAX(0, fInFrame), ratio);
		}
		SetFps(PG_CLAMP(fps, 1, 120));
	}
	if (current >= 0 && current < fVoices.size())
		fCurrentVoice = fVoices[current];
	else if (!fVoices.isEmpty())
		fCurrentVoice = fVoices[0];
}

int32 LipsyncDoc::ApplyPersonalWord(const QString &language, const QString &word)
{
	QString key = PersonalDictionary::Key(word);
	int32 changed = 0;
	for (int32 v = 0; v < fVoices.size(); v++)
	{
		LipsyncVoice *voice = fVoices[v];
		if (voice->fLanguage != language)
			continue;
		for (int32 p = 0; p < voice->fPhrases.size(); p++)
		{
			LipsyncPhrase *phrase = voice->fPhrases[p];
			bool tooShort = false, touched = false;
			for (int32 w = 0; w < phrase->fWords.size(); w++)
			{
				LipsyncWord *lw = phrase->fWords[w];
				if (PersonalDictionary::Key(lw->fText) != key)
					continue;
				phrase->BreakdownWord(w, language);
				touched = true;
				changed++;
				if (lw->fEndFrame - lw->fStartFrame + 1 < lw->fPhonemes.size())
					tooShort = true;
				else
					phrase->RepositionWord(lw); // the sounds are spread over the word: its timing is kept
			}
			if (touched && tooShort)
				voice->LayoutPhrase(phrase); // more sounds than frames: share the phrase again
		}
	}
	if (changed > 0)
		fDirty = true;
	return changed;
}

QStringList LipsyncDoc::Languages()
{
	return QStringList() << "EN" << "FR" << "ES" << "IT";
}

QString LipsyncDoc::LanguageName(const QString &code)
{
	if (code == "FR")
		return QString::fromUtf8("Français");
	if (code == "ES")
		return QString::fromUtf8("Español");
	if (code == "IT")
		return QString::fromUtf8("Italiano");
	return QString("English");
}

// The language of each voice is stored after all the voices, so that older
// versions of Papagayo (which stop reading after the last voice) can still open
// the file.
void LipsyncDoc::WriteVoiceLanguages(QTextStream &out)
{
	out << "voice_languages" << '\n';
	for (int i = 0; i < fVoices.size(); i++)
		out << '\t' << fVoices[i]->fLanguage << '\n';
}

// The padlocks, after the voices too: one line per voice, "1" if it was synchronized with the
// sound ("0" otherwise), then the numbers of its locked phrases.
void LipsyncDoc::WritePhraseLocks(QTextStream &out)
{
	out << "phrase_locks" << '\n';
	for (int i = 0; i < fVoices.size(); i++)
	{
		out << '\t' << (fVoices[i]->fSynchronized ? 1 : 0);
		for (int p = 0; p < fVoices[i]->fPhrases.size(); p++)
			if (fVoices[i]->fPhrases[p]->fLocked)
				out << ' ' << p;
		out << '\n';
	}
}

// The words changed in the spoken text (red frame), one line per voice: "phrase:word" pairs.
void LipsyncDoc::WriteEditedWords(QTextStream &out)
{
	bool any = false;
	for (LipsyncVoice *v : fVoices)
		for (LipsyncPhrase *p : v->fPhrases)
			for (LipsyncWord *w : p->fWords)
				any = any || w->fEdited;
	if (!any)
		return;
	out << "edited_words" << '\n';
	for (LipsyncVoice *v : fVoices)
	{
		out << '\t';
		for (int p = 0; p < v->fPhrases.size(); p++)
			for (int w = 0; w < v->fPhrases[p]->fWords.size(); w++)
				if (v->fPhrases[p]->fWords[w]->fEdited)
					out << ' ' << p << ':' << w;
		out << '\n';
	}
}

// Optional sections after the voices (files from older versions have none):
//   voice_languages      followed by one language code per voice
//   phrase_locks         followed by one line per voice (see WritePhraseLocks)
//   edited_words         followed by one line per voice (see WriteEditedWords)
//   play_region in out   the In/Out points of the timeline (-1 = not set)
void LipsyncDoc::ReadExtraSections(QTextStream &in)
{
	while (!in.atEnd())
	{
		QString line = in.readLine().trimmed();
		if (line == "voice_languages")
		{
			for (int i = 0; i < fVoices.size() && !in.atEnd(); i++)
			{
				QString language = in.readLine().trimmed().toUpper();
				if (Languages().contains(language))
					fVoices[i]->fLanguage = language;
			}
		}
		else if (line == "phrase_locks")
		{
			for (int i = 0; i < fVoices.size() && !in.atEnd(); i++)
			{
				QStringList parts = in.readLine().split(' ', Qt::SkipEmptyParts);
				LipsyncVoice *voice = fVoices[i];
				voice->fSynchronized = !parts.isEmpty() && parts.first().trimmed() == "1";
				for (int k = 1; k < parts.size(); k++)
				{
					int p = parts.at(k).toInt();
					if (p >= 0 && p < voice->fPhrases.size())
						voice->fPhrases[p]->fLocked = true;
				}
			}
		}
		else if (line == "edited_words")
		{
			for (int i = 0; i < fVoices.size() && !in.atEnd(); i++)
				for (const QString &pair : in.readLine().split(' ', Qt::SkipEmptyParts))
				{
					int p = pair.section(':', 0, 0).toInt(), w = pair.section(':', 1, 1).toInt();
					if (pair.contains(':') && p >= 0 && p < fVoices[i]->fPhrases.size()
							&& w >= 0 && w < fVoices[i]->fPhrases[p]->fWords.size())
						fVoices[i]->fPhrases[p]->fWords[w]->fEdited = true;
				}
		}
		else if (line.startsWith("play_region"))
		{
			QStringList parts = line.split(' ', Qt::SkipEmptyParts);
			if (parts.size() >= 3)
			{
				fInFrame = PG_MAX(-1, parts.at(1).toInt());
				fOutFrame = PG_MAX(-1, parts.at(2).toInt());
				if (fInFrame >= 0 && fOutFrame >= 0 && fOutFrame < fInFrame)
					fOutFrame = -1;
			}
		}
	}
}

int32 LipsyncDoc::ConvertFps(int32 fps)
{
	fps = PG_CLAMP(fps, 1, 120);
	if (fps == fFps)
		return 0;
	double ratio = (double)fps / (double)fFps;
	int32 squeezed = 0;
	for (int32 i = 0; i < fVoices.size(); i++)
		squeezed += fVoices[i]->ScaleTiming(ratio);
	if (fInFrame >= 0)
		fInFrame = ScaleStart(fInFrame, ratio);
	if (fOutFrame >= 0)
		fOutFrame = ScaleEnd(fOutFrame, PG_MAX(0, fInFrame), ratio);
	SetFps(fps);
	return squeezed;
}

void LipsyncDoc::SetFps(int32 fps)
{
	fFps = fps;
	fDirty = true;

	if (fAudioExtractor && fAudioExtractor->IsValid())
	{
		real f = fAudioExtractor->Duration() * fFps;
		fAudioDuration = PG_ROUND(f);
	}
}

bool LipsyncDoc::IsPlaying()
{
	if (!fAudioPlayer)
		return false;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
	return fAudioPlayer->playbackState() == QMediaPlayer::PlayingState;
#else
	return fAudioPlayer->state() == QMediaPlayer::PlayingState;
#endif
}

QMediaPlayer *LipsyncDoc::GetAudioPlayer()
{
	return fAudioPlayer;
}

AudioExtractor *LipsyncDoc::GetAudioExtractor()
{
	return fAudioExtractor;
}

QString LipsyncDoc::GetVolumePhonemeAtFrame(int32 frame)
{
	if (!fAudioExtractor)
		return "rest";

	real amp = fAudioExtractor->GetRMSAmplitude((real)frame / (real)fFps, 1.0f / (real)fFps);
	amp /= fMaxAmplitude;
	amp *= 4.0f;
	int32 volID = PG_ROUND(amp);
	volID = PG_CLAMP(volID, 0, 4);

	// new method - use a fixed set of phonemes for this method:
	// rest, etc, E, L, AI
	// presumably, these will vary from more closed to more open
	// the benefit of this is that the same mouths can be used for amplitude-based lipsync as well as proper lipsync
	switch (volID)
	{
		case 0:
			return "rest";
		case 1:
			return "etc";
		case 2:
			return "E";
		case 3:
			return "L";
		case 4:
			return "AI";
	}
	return "rest";
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Editing one word from the waveform (right-click)

QStringList LipsyncPhrase::AutoMouths(const QString &text, const QString &nextText, const QString &language)
{
	LipsyncWord word;
	word.fText = text;
	word.RunBreakdown(language);
	QStringList mouths;
	for (int32 i = 0; i < word.fPhonemes.size(); i++)
		mouths << word.fPhonemes[i]->fText;
	if (language == "FR" && !word.fFromDictionary && !mouths.isEmpty() && !nextText.isEmpty())
	{
		QString sound = FrenchBreakdown::LiaisonSound(text, nextText);
		if (!sound.isEmpty())
			mouths << FrenchBreakdown::SoundToMouth(sound);
	}
	return mouths;
}

// a token of the text that becomes a word (the same rule as LipsyncPhrase::RunBreakdown)
static bool IsWordToken(const QString &token)
{
	for (int32 k = 0; k < token.length(); k++)
		if (token.at(k).isLetterOrNumber())
			return true;
	return false;
}

// replaces the n-th word of a line, keeping the spaces around it
static bool ReplaceWordInLine(QString &line, int32 wordIndex, const QString &newText)
{
	int32 n = -1;
	int32 i = 0;
	while (i < line.length())
	{
		while (i < line.length() && line.at(i) == ' ')
			i++;
		int32 start = i;
		while (i < line.length() && line.at(i) != ' ')
			i++;
		if (i > start && IsWordToken(line.mid(start, i - start)) && ++n == wordIndex)
		{
			line.replace(start, i - start, newText);
			return true;
		}
	}
	return false;
}

bool LipsyncVoice::RenameWord(LipsyncPhrase *phrase, int32 wordIndex, const QString &newText)
{
	int32 phraseIndex = fPhrases.indexOf(phrase);
	if (phraseIndex < 0 || wordIndex < 0 || wordIndex >= phrase->fWords.size())
		return false;

	// the voice text: phrases are its non-empty lines, in order
	QStringList lines = fText.split('\n');
	int32 p = -1;
	bool done = false;
	for (int32 i = 0; i < lines.size() && !done; i++)
	{
		if (lines.at(i).trimmed().isEmpty() || ++p != phraseIndex)
			continue;
		QString line = lines.at(i);
		if (!ReplaceWordInLine(line, wordIndex, newText))
			return false;
		lines[i] = line;
		done = true;
	}
	if (!done)
		return false;
	fText = lines.join('\n');

	QString phraseText = phrase->fText;
	if (ReplaceWordInLine(phraseText, wordIndex, newText))
		phrase->fText = phraseText;
	phrase->fWords[wordIndex]->fText = newText;
	return true;
}
