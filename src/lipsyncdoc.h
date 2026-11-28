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
	void MoveWord(LipsyncWord *word, int32 delta);
	void Shift(int32 delta);

	QString					fText;
	int32					fStartFrame, fEndFrame;
	int32					fTop, fBottom;
	QList<LipsyncWord *>	fWords;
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
