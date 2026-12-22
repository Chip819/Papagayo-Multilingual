#ifndef LIPSYNCDOC_H
#define LIPSYNCDOC_H

#include <QMediaPlayer>

#include "audioextractor.h"

class QFile;
class LipsyncDoc;

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class LipsyncPhoneme
{
public:
	LipsyncPhoneme();
	~LipsyncPhoneme();

	QString		fText;
	int32		fFrame;
	int32		fTop, fBottom;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class LipsyncWord
{
public:
	LipsyncWord();
	~LipsyncWord();

	void RunBreakdown(QString language);
	void RepositionPhoneme(LipsyncPhoneme *phoneme);
	void Shift(int32 delta);
	int32 MinLength() const;

	QString					fText;
	int32					fStartFrame, fEndFrame;
	int32					fTop, fBottom;
	QList<LipsyncPhoneme *>	fPhonemes;
	bool					fFromDictionary;	// pronunciation taken from the personal dictionary
	bool					fAutoGuessed;		// automatic synchronization did not hear it: to be checked
	bool					fEdited;			// changed in the spoken text: new mouths, to be checked (red frame)
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class LipsyncPhrase
{
public:
	LipsyncPhrase();
	~LipsyncPhrase();

	void RunBreakdown(QString language);
	void BreakdownWord(int32 index, QString language);
	// the mouths the breakdown gives a word of this phrase (with its liaison),
	// as if it were written `text` and followed by `nextText`
	static QStringList AutoMouths(const QString &text, const QString &nextText, const QString &language);
	void RepositionWord(LipsyncWord *word);
	// a word stretched or shrunk by one end (0 start, 1 end): its mouths keep their place
	// (as they were when the drag began: `frames`, and the word's end `oldEnd`); the first
	// mouth follows the start, the last one follows the end, mouths in the way are pushed
	void StretchWord(LipsyncWord *word, int32 end, const QList<int32> &frames, int32 oldEnd);
	// the same rules for the mouths, the word's start and end being already set
	static void PlaceMouths(LipsyncWord *word, int32 end, const QList<int32> &frames, int32 oldEnd);
	void MoveWord(LipsyncWord *word, int32 delta);
	void Shift(int32 delta);

	QString					fText;
	int32					fStartFrame, fEndFrame;
	int32					fTop, fBottom;
	QList<LipsyncWord *>	fWords;
	bool					fLocked;	// padlock: the phrase, its words and mouths cannot be moved
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class LipsyncVoice
{
public:
	LipsyncVoice(const QString &name);
	~LipsyncVoice();

	void Open(QTextStream &in);
	void Save(QTextStream &out);
	bool Export(QString path, LipsyncDoc *doc = NULL);
	void RunBreakdown(QString language, int32 audioDuration, bool keepExistingTiming = false);
	void RepositionPhrase(LipsyncPhrase *phrase, int32 audioDuration);
	// a line of the spoken text was changed: only the words that changed are replaced (in the
	// time of the words they replace, with new mouths, marked fEdited); the others do not move
	static void EditPhraseWords(LipsyncPhrase *phrase, const QString &line, const QString &language);
	// stretching a phrase by one end: only its first (or last) word stretches with it,
	// the other words do not move; stops against the neighbours and the word's minimum
	void StretchPhraseStart(LipsyncPhrase *phrase, int32 frame);
	void StretchPhraseEnd(LipsyncPhrase *phrase, int32 frame, int32 audioDuration);
	// A phrase stretched or shrunk by one end (0 start, 1 end), from where it was when the drag
	// began (`before`): the word at that end stretches with it, its mouths keeping their place.
	// With `push` (Ctrl), going on inwards when that word is at its smallest: it pushes the next
	// words (closing the silences first, then shrinking them in turn), down to the phrase's
	// smallest size. The words changed that way are marked (red frame).
	struct WordState { int32 start, end; QList<int32> mouths; bool edited; };
	static QList<WordState> Snapshot(LipsyncPhrase *phrase);
	void StretchPhraseEdge(LipsyncPhrase *phrase, int32 end, int32 frame, const QList<WordState> &before,
						   bool push, int32 audioDuration);
	void LayoutPhrase(LipsyncPhrase *phrase);
	void RebreakWords();
	// changes the text of one word: in the phrase, and in the voice text
	// (its timing does not move); returns false if the word was not found
	bool RenameWord(LipsyncPhrase *phrase, int32 wordIndex, const QString &newText);
	int32 ScaleTiming(double ratio); // returns the number of phrases that had to be shared evenly
	void MovePhrase(LipsyncPhrase *phrase, int32 delta, int32 audioDuration);
	static int32 PhonemeCount(LipsyncPhrase *phrase);
	QString GetPhonemeAtFrame(int32 frame);

	QString					fName;
	QString					fText;
	QString					fLanguage; // "EN", "FR", "ES" or "IT"
	QList<LipsyncPhrase *>	fPhrases;
	bool					fSynchronized; // placed by "Synchronize With the Sound" (phrases can then be locked)
	bool HasLockedPhrase() const;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class LipsyncDoc : public QObject
{
	Q_OBJECT
public:
	LipsyncDoc();
	~LipsyncDoc();

	static void LoadDictionaries();
	static QString DecodeText(const QByteArray &data);
	static QStringList Languages(); // codes of the languages that have a breakdown
	static QString LanguageName(const QString &code); // as shown to the user (English, Français ...)
	// breaks down again every word of this language that matches 'word' (after a change in the
	// personal dictionary), keeping its timing; returns the number of words changed
	int32 ApplyPersonalWord(const QString &language, const QString &word);

	bool Open(const QString &path);
	void OpenAudio(const QString &path);
	bool Save();
	QString SaveState();
	void RestoreState(const QString &state);
	void RebuildAudioSamples();

	int32 Fps() { return fFps; }
	void SetFps(int32 fps);
	int32 ConvertFps(int32 fps); // changes the frame rate and converts all timing (same moments in the audio);
	                             // returns the number of phrases too short for their sounds at the new rate
	QMediaPlayer *GetAudioPlayer();
	bool IsPlaying();
	AudioExtractor *GetAudioExtractor();
	int32 Duration() { return fAudioDuration; }
	QString AudioPath() const { return fAudioPath; }
	QString GetVolumePhonemeAtFrame(int32 frame);

private slots:

private:
	static void LoadDictionary(QFile *f);
	void WriteVoiceLanguages(QTextStream &out);
	void WritePhraseLocks(QTextStream &out);
	void WriteEditedWords(QTextStream &out);
	void ReadExtraSections(QTextStream &in);

	int32					fFps, fAudioDuration;
	QString					fAudioPath;
	QMediaPlayer			*fAudioPlayer;
	AudioExtractor			*fAudioExtractor;
	real					fMaxAmplitude;

public:
	QString					fPath;
	bool					fDirty;
	QList<LipsyncVoice *>	fVoices;
	LipsyncVoice			*fCurrentVoice;
	// playback region set on the timeline (-1 = not set); saved in the .pgo file,
	// not part of the undo history
	int32					fInFrame, fOutFrame;

	static QList<QString>				Phonemes;
	static QHash<QString, QString>		DictionaryToPhonemeMap;
	static QHash<QString, QStringList>	PhonemeDictionary;

	/*
	 * I would have preferred to use a QAudioDecoder object, but it doesn't seem to actually be implemented (at least on Mac).
	*/
};

#endif // LIPSYNCDOC_H
