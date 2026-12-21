#ifndef VOICEISOLATOR_H
#define VOICEISOLATOR_H

#include <QString>
#include <QVector>

class AudioExtractor;
class QWidget;

//
// Isolation of the voice of a song, before automatic synchronization: the music is removed, so the
// recognition hears the words better and the pauses of the voice are clear.
//
// The work is done by a separate small program, vocals/papagayo-vocals(.exe), with ONNX Runtime
// (MIT, Microsoft) and the free MDX-Net model Kim_Vocal_2 of Ultimate Vocal Remover (about 64 MB,
// downloaded once into the Papagayo settings folder). It takes 2 to 4 minutes for a song.
//
// The project keeps the real song: the voice only serves the listening. It is saved next to the
// song, "<song> (voice).wav" (or in the settings folder if that folder cannot be written), and
// used again the next times, as long as the song has not changed.
//
class VoiceIsolator
{
public:
	static QString ModelName();		// Kim_Vocal_2.onnx
	static QString ModelUrl();
	static int ModelSizeMb();
	static QString ModelsFolder();
	static QString InstalledModel();	// its path, or empty
	// asks, then downloads the model (or takes the .onnx file the user already has)
	static bool GetModel(QWidget *parent);
	static QString HelperPath();

	// where the voice of this song is kept (next to it), and the other place if not writable
	static QString VoicePath(const QString &songPath);
	static QString OtherVoicePath(const QString &songPath);

	// the voice of the song, 44 100 Hz stereo, interleaved: read from the saved file if it was
	// isolated before, otherwise isolated now (with a progress window) and saved. False if it
	// failed (error set) or was cancelled (error empty).
	static bool Voice(QWidget *parent, const AudioExtractor *audio, const QString &songPath,
					  QVector<float> *voice, QString *error);

	// 16-bit stereo 44 100 Hz WAV files (the saved voice)
	static bool WriteWav(const QString &path, const QVector<float> &stereo);
	static bool ReadWav(const QString &path, QVector<float> *stereo);
};

#endif // VOICEISOLATOR_H
