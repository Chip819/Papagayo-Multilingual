#include "voiceisolator.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QProcess>
#include <QProgressDialog>
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QElapsedTimer>

#include "audioextractor.h"
#include "autosync.h"

////////////////////////////////////////////////////////////////////////////////////////////////////
// the model

QString VoiceIsolator::ModelName()
{
	return "Kim_Vocal_2.onnx";
}

QString VoiceIsolator::ModelUrl()
{
	return "https://github.com/TRvlvr/model_repo/releases/download/all_public_uvr_models/Kim_Vocal_2.onnx";
}

int VoiceIsolator::ModelSizeMb()
{
	return 64;
}

QString VoiceIsolator::ModelsFolder()
{
	QString env = qEnvironmentVariable("PAPAGAYO_VOCALS_MODELS"); // (for the tests)
	if (!env.isEmpty())
		return env;
	return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/vocals-models";
}

QString VoiceIsolator::InstalledModel()
{
	QFileInfo info(ModelsFolder() + "/" + ModelName());
	// (a model is tens of megabytes: a few bytes are a broken download)
	return (info.exists() && info.size() > 1000000) ? info.absoluteFilePath() : QString();
}

bool VoiceIsolator::GetModel(QWidget *parent)
{
	QString title = QCoreApplication::translate("AutoSync", "Automatic Synchronization");
	QMessageBox box(QMessageBox::Question, title,
					QCoreApplication::translate("VoiceIsolator", "To isolate the voice, Papagayo needs the voice isolation model of Ultimate Vocal Remover "
					   "(%1, %2 MB, free, downloaded only once).\n\nIt will be kept in the Papagayo settings folder.")
						.arg(ModelName()).arg(ModelSizeMb()),
					QMessageBox::NoButton, parent);
	QPushButton *download = box.addButton(QCoreApplication::translate("AutoSync", "Download"), QMessageBox::AcceptRole);
	QPushButton *fromFile = box.addButton(QCoreApplication::translate("VoiceIsolator", "I Already Have the .onnx File..."), QMessageBox::ActionRole);
	box.addButton(QMessageBox::Cancel);
	box.setDefaultButton(download);
	box.exec();

	if (!QDir().mkpath(ModelsFolder()))
	{
		QMessageBox::warning(parent, title, QCoreApplication::translate("VoiceIsolator", "Cannot create the folder:\n%1").arg(QDir::toNativeSeparators(ModelsFolder())));
		return false;
	}
	QString target = ModelsFolder() + "/" + ModelName();
	if (box.clickedButton() == fromFile)
	{
		QString file = QFileDialog::getOpenFileName(parent, title, QString(),
													QCoreApplication::translate("VoiceIsolator", "Voice isolation model (%1)").arg(ModelName()) + ";;*.onnx");
		if (file.isEmpty())
			return false;
		QFile::remove(target);
		if (!QFile::copy(file, target))
		{
			QMessageBox::warning(parent, title, QCoreApplication::translate("VoiceIsolator", "Cannot copy the file into:\n%1").arg(QDir::toNativeSeparators(ModelsFolder())));
			return false;
		}
	}
	else if (box.clickedButton() == download)
	{
		QString part = target + ".part", error;
		int got = AutoSync::Download(parent, ModelUrl(), part, QCoreApplication::translate("VoiceIsolator", "Downloading the voice isolation model..."), &error);
		if (got == 0)
			return false;
		if (got < 0)
		{
			QMessageBox::warning(parent, title,
				QCoreApplication::translate("VoiceIsolator", "The download failed:\n%1\n\nYou can also download it with your browser:\n%2\n"
				   "then choose \"I Already Have the .onnx File...\".").arg(error, ModelUrl()));
			return false;
		}
		QFile::remove(target);
		QFile::rename(part, target);
	}
	else
		return false;
	if (InstalledModel().isEmpty())
	{
		QMessageBox::warning(parent, title, QCoreApplication::translate("VoiceIsolator", "This file is not a voice isolation model."));
		QFile::remove(target);
		return false;
	}
	return true;
}

QString VoiceIsolator::HelperPath()
{
	QString env = qEnvironmentVariable("PAPAGAYO_VOCALS_HELPER"); // (for the tests)
	if (!env.isEmpty())
		return env;
#ifdef Q_OS_WIN
	return QCoreApplication::applicationDirPath() + "/vocals/papagayo-vocals.exe";
#else
	return QCoreApplication::applicationDirPath() + "/vocals/papagayo-vocals";
#endif
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// the saved voice

QString VoiceIsolator::VoicePath(const QString &songPath)
{
	QFileInfo song(songPath);
	return song.absolutePath() + "/" + song.completeBaseName() + " (" + QCoreApplication::translate("VoiceIsolator", "voice") + ").wav";
}

QString VoiceIsolator::OtherVoicePath(const QString &songPath)
{
	// in the settings folder, one file per song (its folder and name make the key)
	QFileInfo song(songPath);
	QByteArray key = QCryptographicHash::hash(song.absoluteFilePath().toUtf8(), QCryptographicHash::Md5).toHex().left(10);
	return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/voices/"
		   + song.completeBaseName() + " (" + QCoreApplication::translate("VoiceIsolator", "voice") + ") " + QString::fromLatin1(key) + ".wav";
}

static void Put32(QByteArray &b, quint32 v)
{
	for (int i = 0; i < 4; i++)
		b.append((char)((v >> (8 * i)) & 0xFF));
}

static void Put16(QByteArray &b, quint16 v)
{
	b.append((char)(v & 0xFF));
	b.append((char)(v >> 8));
}

bool VoiceIsolator::WriteWav(const QString &path, const QVector<float> &stereo)
{
	QDir().mkpath(QFileInfo(path).absolutePath());
	QFile file(path);
	if (!file.open(QIODevice::WriteOnly))
		return false;
	quint32 bytes = (quint32)(stereo.size() * 2);
	QByteArray head("RIFF");
	Put32(head, 36 + bytes);
	head += "WAVEfmt ";
	Put32(head, 16);
	Put16(head, 1);			// PCM
	Put16(head, 2);			// stereo
	Put32(head, 44100);
	Put32(head, 44100 * 4);
	Put16(head, 4);
	Put16(head, 16);
	head += "data";
	Put32(head, bytes);
	QByteArray data;
	data.resize(bytes);
	for (int i = 0; i < stereo.size(); i++)
	{
		quint16 v = (quint16)(qint16)qBound(-32768.0, stereo[i] * 32767.0, 32767.0);
		data[2 * i] = (char)(v & 0xFF);
		data[2 * i + 1] = (char)(v >> 8);
	}
	bool ok = file.write(head) == head.size() && file.write(data) == data.size();
	file.close();
	if (!ok)
		file.remove();
	return ok;
}

bool VoiceIsolator::ReadWav(const QString &path, QVector<float> *stereo)
{
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly))
		return false;
	QByteArray all = file.readAll();
	// (only the files written above: 44-byte header, 16-bit stereo 44 100 Hz)
	if (all.size() < 44 || !all.startsWith("RIFF") || all.mid(8, 8) != "WAVEfmt " || all.mid(36, 4) != "data")
		return false;
	const uchar *h = (const uchar *)all.constData();
	auto u16 = [&](int at) { return (quint32)h[at] | ((quint32)h[at + 1] << 8); };
	auto u32 = [&](int at) { return u16(at) | (u16(at + 2) << 16); };
	if (u16(20) != 1 || u16(22) != 2 || u32(24) != 44100 || u16(34) != 16)
		return false;
	quint32 bytes = qMin<quint32>(u32(40), (quint32)(all.size() - 44));
	stereo->resize(bytes / 2);
	for (int i = 0; i < stereo->size(); i++)
		(*stereo)[i] = (qint16)u16(44 + 2 * i) / 32767.0f;
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// isolating

// runs the program; false if it failed (error set) or was cancelled (error empty)
static bool RunHelper(QWidget *parent, const QString &model, const QVector<float> &song, QVector<float> *voice, QString *error)
{
	QTemporaryDir tmp;
	QFile in(tmp.path() + "/song.f32");
	QString outPath = tmp.path() + "/voice.f32";
	if (!tmp.isValid() || !in.open(QIODevice::WriteOnly))
	{
		*error = QCoreApplication::translate("AutoSync", "Cannot write the temporary file.");
		return false;
	}
	// raw 32-bit floats (little-endian, as on every PC)
	in.write((const char *)song.constData(), song.size() * (qint64)sizeof(float));
	in.close();

	QProcess process;
	process.setProgram(VoiceIsolator::HelperPath());
	process.setArguments(QStringList() << QDir::toNativeSeparators(model) << QDir::toNativeSeparators(in.fileName())
									   << QDir::toNativeSeparators(outPath));
	process.setProcessChannelMode(QProcess::SeparateChannels);
	QProgressDialog progress(QCoreApplication::translate("VoiceIsolator", "Isolating the voice of the song (only the first time for this song)..."),
							 QCoreApplication::translate("AutoSync", "Cancel"), 0, 100, parent);
	progress.setWindowTitle(QCoreApplication::translate("AutoSync", "Automatic Synchronization"));
	progress.setWindowModality(Qt::WindowModal);
	progress.setMinimumDuration(0);
	progress.setValue(0);

	// the time left, measured as it goes (it depends on the computer and the length of the song)
	QString device;
	QElapsedTimer clock;
	auto showTime = [&](int percent) {
		QString left;
		if (percent < 3 || !clock.isValid())
			left = QCoreApplication::translate("VoiceIsolator", "Time left: being estimated...");
		else
		{
			qint64 seconds = clock.elapsed() / 1000 * (100 - percent) / percent + 1;
			left = seconds < 60 ? QCoreApplication::translate("VoiceIsolator", "Time left: less than a minute")
								: QCoreApplication::translate("VoiceIsolator", "Time left: about %1 min").arg((seconds + 30) / 60);
		}
		progress.setLabelText(QCoreApplication::translate("VoiceIsolator", "Isolating the voice of the song (only the first time for this song)...")
							  + "\n" + device + "\n" + left);
	};
	QStringList errors;
	bool done = false;
	QByteArray pending;
	auto readLines = [&]() {
		pending += process.readAllStandardOutput();
		int nl;
		while ((nl = pending.indexOf('\n')) >= 0)
		{
			QString line = QString::fromUtf8(pending.left(nl)).trimmed();
			pending.remove(0, nl + 1);
			if (line.startsWith("D "))
			{ // where the model runs; the time is counted from here (the model is loaded)
				device = line.startsWith("D GPU")
						 ? QCoreApplication::translate("VoiceIsolator", "On the graphics card: %1").arg(line.mid(6).trimmed())
						 : QCoreApplication::translate("VoiceIsolator", "On the processor (no graphics card usable)");
				clock.start();
				showTime(0);
			}
			else if (line.startsWith("P "))
			{
				int percent = qBound(0, line.mid(2).toInt(), 99);
				progress.setValue(percent);
				showTime(percent);
			}
			else if (line == "OK")
				done = true;
			else if (line.startsWith("E "))
				errors << line.mid(2);
		}
	};
	QEventLoop loop;
	QObject::connect(&process, &QProcess::readyReadStandardOutput, readLines);
	QObject::connect(&process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), &loop, &QEventLoop::quit);
	QObject::connect(&process, &QProcess::errorOccurred, &loop, [&](QProcess::ProcessError e) {
		if (e == QProcess::FailedToStart)
			loop.quit();
	});
	QObject::connect(&progress, &QProgressDialog::canceled, &loop, &QEventLoop::quit);
	process.start();
	bool started = process.waitForStarted(10000);
	if (started)
		loop.exec();
	if (progress.wasCanceled())
	{
		process.kill();
		process.waitForFinished(5000);
		return false;
	}
	if (!started || process.error() == QProcess::FailedToStart)
	{
		*error = QCoreApplication::translate("VoiceIsolator", "The voice isolation program could not start:\n%1").arg(QDir::toNativeSeparators(VoiceIsolator::HelperPath()));
		return false;
	}
	process.waitForFinished(5000);
	readLines();
	progress.setValue(100);
	if (!errors.isEmpty() && errors.first().startsWith("VCRUNTIME"))
	{
		*error = QCoreApplication::translate("VoiceIsolator", "Isolating the voice needs the Microsoft Visual C++ Redistributable (x64), free:\n%1\n\n"
					"Install it, then synchronize again.").arg("https://aka.ms/vs/17/release/vc_redist.x64.exe");
		return false;
	}
	if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0 || !errors.isEmpty() || !done)
	{
		*error = QCoreApplication::translate("VoiceIsolator", "The voice isolation program stopped with an error:\n%1")
				 .arg(errors.isEmpty() ? QString::fromLocal8Bit(process.readAllStandardError()).trimmed() : errors.join("\n"));
		return false;
	}
	QFile out(outPath);
	if (!out.open(QIODevice::ReadOnly) || out.size() != song.size() * (qint64)sizeof(float))
	{
		*error = QCoreApplication::translate("VoiceIsolator", "The voice isolation program stopped with an error:\n%1").arg(outPath);
		return false;
	}
	voice->resize(song.size());
	out.read((char *)voice->data(), song.size() * (qint64)sizeof(float));
	return true;
}

bool VoiceIsolator::Voice(QWidget *parent, const AudioExtractor *audio, const QString &songPath,
						  QVector<float> *voice, QString *error)
{
	error->clear();
	voice->clear();
	if (!audio || !audio->fSamples || audio->fSndInfo.samplerate <= 0 || audio->fSndInfo.channels <= 0)
		return false;
	const int channels = audio->fSndInfo.channels, rate = audio->fSndInfo.samplerate;
	const qint64 frames = audio->fNumFrames;
	const qint64 frames44 = frames * 44100 / rate; // (as AutoSync::Resample counts them)

	// isolated before (and the song has not changed since)
	QDateTime songTime = QFileInfo(songPath).lastModified();
	for (const QString &path : {VoicePath(songPath), OtherVoicePath(songPath)})
	{
		QFileInfo info(path);
		if (info.exists() && info.lastModified() >= songTime && ReadWav(path, voice) && voice->size() == frames44 * 2)
			return true;
	}
	voice->clear();

	// the song at 44 100 Hz, stereo (what the model takes)
	QVector<float> song(frames44 * 2);
	for (int c = 0; c < 2; c++)
	{
		int from = qMin(c, channels - 1); // (mono: the same on both sides)
		if (rate == 44100)
			for (qint64 i = 0; i < frames; i++)
				song[i * 2 + c] = audio->fSamples[i * channels + from];
		else
		{
			QVector<float> one = AutoSync::Resample(audio->fSamples, frames, channels, from, rate, 44100, 0, frames);
			for (qint64 i = 0; i < frames44 && i < one.size(); i++)
				song[i * 2 + c] = one[i];
		}
	}
	if (!RunHelper(parent, InstalledModel(), song, voice, error))
		return false;
	// kept for the next times (it is a sound file the user can listen to, too)
	if (!WriteWav(VoicePath(songPath), *voice))
		WriteWav(OtherVoicePath(songPath), *voice);
	return true;
}
