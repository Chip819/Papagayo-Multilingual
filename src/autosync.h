#ifndef AUTOSYNC_H
#define AUTOSYNC_H

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVector>

class AudioExtractor;
class LipsyncPhrase;
class QWidget;

//
// Automatic synchronization: the words of the text are placed where they are heard in the
// sound, with the free speech recognition of Vosk (Apache 2.0, offline).
//
// The recognition runs in a separate small program, vosk/papagayo-vosk(.exe), next to
// Papagayo: Vosk brings its own runtime DLLs, different from Qt's, which could not be loaded
// in Papagayo itself. One model per language (English, French, Spanish, Italian, about 40 MB
// each) is downloaded once into the Papagayo settings folder.
//
// Recognition is told to listen only for the words of the text (a Vosk "grammar"): the
// recognized words are then matched with the text, in order. The words it did not hear are
// placed between their neighbours (glued to the next recognized word when they begin a
// phrase, after the previous one otherwise) and marked as "guessed", to be checked.
//
class AutoSync
{
public:
	struct HeardWord
	{
		QString text;
		double start, end, conf;
	};
	struct WordTiming
	{
		double start, end;	// seconds
		bool guessed;		// not heard: placed between its neighbours
	};
	struct Model
	{
		QString language, name, url;
		int sizeMb;
	};

	// --- languages and models ---
	static bool Supported(const QString &language);		// EN, FR, ES, IT
	static Model ModelFor(const QString &language);
	static QString ModelsFolder();							// where the models are kept
	static QString InstalledModel(const QString &language);// its folder, or empty
	static bool InstallModelZip(const QString &zipPath, const QString &language, QString *error);
	// asks, then downloads (or takes a .zip the user already has) and installs the model
	static bool GetModel(QWidget *parent, const QString &language);
	// downloads url into path, with a progress window: 1 done, 0 cancelled, -1 failed (error set)
	static int Download(QWidget *parent, const QString &url, const QString &path, const QString &label, QString *error);

	// --- the listening program ---
	static QString HelperPath();
	// runs it, with a progress window; false if it failed (error set) or was cancelled (error empty);
	// an empty grammar: free listening
	static bool Listen(QWidget *parent, const QString &modelFolder, const QVector<qint16> &sound,
					   const QByteArray &grammar, QVector<HeardWord> *heard, QString *error);

	// --- sound ---
	// the sound between t0 and t1 seconds, 16 kHz mono 16-bit (what Vosk wants)
	static QVector<qint16> Sound16k(const AudioExtractor *audio, double t0, double t1);
	// the same from samples in memory (interleaved, -1..1)
	static QVector<qint16> Sound16k(const float *samples, qint64 frames, int channels, int rate, double t0, double t1);
	// frames f0..f1 of one channel (or all mixed: channel -1), at another sample rate
	static QVector<float> Resample(const float *samples, qint64 frames, int channels, int channel,
								   int rate, int outRate, qint64 f0, qint64 f1);
	// loudness every 10 ms
	static QVector<float> Envelope(const QVector<qint16> &sound);

	// --- words ---
	static QString VoskWord(const QString &word);	// as Vosk writes it: lower case, no punctuation around
	static QString Normalize(const QString &word);	// for matching: also no accents, no ' or -
	static QByteArray Grammar(const QStringList &textWords);
	static QVector<HeardWord> ParseResults(const QStringList &jsonLines);

	// --- timing ---
	// where each word of the text is, in seconds from the start of the sound piece;
	// phraseOf: the phrase of each word (the words of a phrase follow each other in time), or empty
	static QVector<WordTiming> Align(const QStringList &textWords, const QVector<HeardWord> &heard,
									 const QVector<float> &envelope, double duration,
									 const QVector<int> &phraseOf = QVector<int>());
	// puts the words of these phrases (in order) at those times, the mouths spread in each word;
	// offset: start of the sound piece in seconds; returns the number of words placed
	static int Apply(const QList<LipsyncPhrase *> &phrases, const QVector<WordTiming> &timing,
					 double offset, int fps, int lastFrame);
};

#endif // AUTOSYNC_H
