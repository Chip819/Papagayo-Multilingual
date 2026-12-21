#include "autosync.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QProgressDialog>
#include <QPushButton>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <QtMath>
#include <algorithm>
#include <cmath>
#include <numeric>

#include "audioextractor.h"
#include "lipsyncdoc.h"

////////////////////////////////////////////////////////////////////////////////////////////////////
// languages and models

bool AutoSync::Supported(const QString &language)
{
	return !ModelFor(language).name.isEmpty();
}

AutoSync::Model AutoSync::ModelFor(const QString &language)
{
	Model m;
	m.language = language.toUpper();
	m.sizeMb = 0;
	// the small Vosk models: Apache 2.0, about 40 MB, they accept a list of words to listen for
	if (m.language == "EN")
	{
		m.name = "vosk-model-small-en-us-0.15";
		m.sizeMb = 40;
	}
	else if (m.language == "FR")
	{
		m.name = "vosk-model-small-fr-0.22";
		m.sizeMb = 41;
	}
	else if (m.language == "ES")
	{
		m.name = "vosk-model-small-es-0.42";
		m.sizeMb = 39;
	}
	else if (m.language == "IT")
	{
		m.name = "vosk-model-small-it-0.22";
		m.sizeMb = 48;
	}
	if (!m.name.isEmpty())
		m.url = "https://alphacephei.com/vosk/models/" + m.name + ".zip";
	return m;
}

QString AutoSync::ModelsFolder()
{
	QString env = qEnvironmentVariable("PAPAGAYO_VOSK_MODELS"); // (for the tests)
	if (!env.isEmpty())
		return env;
	return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/vosk-models";
}

static bool IsModelFolder(const QString &folder)
{
	return QFileInfo::exists(folder + "/am/final.mdl") && QFileInfo::exists(folder + "/conf/model.conf");
}

QString AutoSync::InstalledModel(const QString &language)
{
	Model m = ModelFor(language);
	if (m.name.isEmpty())
		return QString();
	QString folder = ModelsFolder() + "/" + m.name;
	if (IsModelFolder(folder))
		return folder;
	// the zip may hold the model one folder deeper
	QString deeper = folder + "/" + m.name;
	if (IsModelFolder(deeper))
		return deeper;
	return QString();
}

bool AutoSync::InstallModelZip(const QString &zipPath, const QString &language, QString *error)
{
	Model m = ModelFor(language);
	QDir().mkpath(ModelsFolder());
	// the zip holds the folder <model name>/...: it is unpacked in a temporary folder of the
	// models folder, then moved in place
	QTemporaryDir tmp(ModelsFolder() + "/unpack-XXXXXX");
	if (!tmp.isValid())
	{
		*error = QCoreApplication::translate("AutoSync", "Cannot write in the folder %1.")
				 .arg(QDir::toNativeSeparators(ModelsFolder()));
		return false;
	}
	auto run = [](const QString &program, const QStringList &args) {
		QProcess p;
		p.start(program, args);
		return p.waitForStarted(10000) && p.waitForFinished(600000) && p.exitStatus() == QProcess::NormalExit
			   && p.exitCode() == 0;
	};
#ifdef Q_OS_WIN
	// tar.exe of Windows 10/11 unpacks .zip files (the one of Windows itself: another "tar" in the
	// PATH may not know .zip); PowerShell if it fails
	QString systemTar = qEnvironmentVariable("SystemRoot", "C:\\Windows") + "\\System32\\tar.exe";
	QString zipNative = QDir::toNativeSeparators(zipPath), dirNative = QDir::toNativeSeparators(tmp.path());
	bool unpacked = run(QFileInfo::exists(systemTar) ? systemTar : QString("tar"),
						QStringList() << "-xf" << zipNative << "-C" << dirNative);
	if (!unpacked)
	{
		QString quote = "'";
		auto ps = [&](QString x) { return quote + x.replace(quote, "''") + quote; };
		unpacked = run("powershell", QStringList() << "-NoProfile" << "-NonInteractive" << "-Command"
								 << QString("Expand-Archive -LiteralPath %1 -DestinationPath %2 -Force").arg(ps(zipNative), ps(dirNative)));
	}
#else
	bool unpacked = run("unzip", QStringList() << "-q" << "-o" << zipPath << "-d" << tmp.path());
#endif
	if (!unpacked)
	{
		*error = QCoreApplication::translate("AutoSync", "Could not unpack the file %1.")
				 .arg(QDir::toNativeSeparators(zipPath));
		return false;
	}
	// find the model folder in what was unpacked
	QString found;
	QStringList candidates;
	candidates << tmp.path();
	QDir t(tmp.path());
	for (const QString &d : t.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
		candidates << tmp.path() + "/" + d;
	for (const QString &c : candidates)
		if (IsModelFolder(c))
		{
			found = c;
			break;
		}
	if (found.isEmpty())
	{
		*error = QCoreApplication::translate("AutoSync", "This file does not hold a Vosk model: %1")
				 .arg(QDir::toNativeSeparators(zipPath));
		return false;
	}
	QString target = ModelsFolder() + "/" + m.name;
	QDir(target).removeRecursively();
	if (!QDir().rename(found, target))
	{
		*error = QCoreApplication::translate("AutoSync", "Cannot write in the folder %1.")
				 .arg(QDir::toNativeSeparators(ModelsFolder()));
		return false;
	}
	return true;
}

static QString LanguageName(const QString &language)
{
	QString l = language.toUpper();
	if (l == "FR")
		return QCoreApplication::translate("AutoSync", "French");
	if (l == "ES")
		return QCoreApplication::translate("AutoSync", "Spanish");
	if (l == "IT")
		return QCoreApplication::translate("AutoSync", "Italian");
	return QCoreApplication::translate("AutoSync", "English");
}

int AutoSync::Download(QWidget *parent, const QString &url, const QString &path, const QString &label, QString *error)
{
	error->clear();
	QFile out(path);
	if (!out.open(QIODevice::WriteOnly))
	{
		*error = QCoreApplication::translate("AutoSync", "Cannot write the temporary file.");
		return -1;
	}
	QNetworkAccessManager net;
	QNetworkRequest request{QUrl(url)};
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
	request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
#endif
	QNetworkReply *reply = net.get(request);
	QProgressDialog progress(label, QCoreApplication::translate("AutoSync", "Cancel"), 0, 100, parent);
	progress.setWindowTitle(QCoreApplication::translate("AutoSync", "Automatic Synchronization"));
	progress.setWindowModality(Qt::WindowModal);
	progress.setMinimumDuration(0);
	progress.setValue(0);
	QEventLoop loop;
	QObject::connect(reply, &QNetworkReply::readyRead, [&]() { out.write(reply->readAll()); });
	QObject::connect(reply, &QNetworkReply::downloadProgress, [&](qint64 got, qint64 total) {
		if (total > 0)
			progress.setValue((int)(got * 100 / total));
	});
	QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
	QObject::connect(&progress, &QProgressDialog::canceled, reply, &QNetworkReply::abort);
	loop.exec();
	out.write(reply->readAll());
	out.close();
	bool cancelled = progress.wasCanceled();
	bool failed = reply->error() != QNetworkReply::NoError;
	*error = reply->errorString();
	reply->deleteLater();
	progress.close();
	if (cancelled || failed)
	{
		QFile::remove(path);
		if (cancelled)
			error->clear();
		return cancelled ? 0 : -1;
	}
	error->clear();
	return 1;
}

bool AutoSync::GetModel(QWidget *parent, const QString &language)
{
	Model m = ModelFor(language);
	if (m.name.isEmpty())
		return false;
	QString title = QCoreApplication::translate("AutoSync", "Automatic Synchronization");
	QMessageBox box(QMessageBox::Question, title,
					QCoreApplication::translate("AutoSync",
						"To listen to a song in %1, Papagayo needs the %1 speech recognition model "
						"(%2 MB, free, downloaded only once).\n\nIt will be kept in the Papagayo settings folder.")
						.arg(LanguageName(language)).arg(m.sizeMb),
					QMessageBox::NoButton, parent);
	QPushButton *download = box.addButton(QCoreApplication::translate("AutoSync", "Download"), QMessageBox::AcceptRole);
	QPushButton *fromFile = box.addButton(QCoreApplication::translate("AutoSync", "I Already Have the .zip File..."), QMessageBox::ActionRole);
	box.addButton(QMessageBox::Cancel);
	box.setDefaultButton(download);
	box.exec();

	QString zipPath, error;
	QTemporaryDir tmp;
	if (box.clickedButton() == fromFile)
	{
		zipPath = QFileDialog::getOpenFileName(parent, title, QString(),
											   QCoreApplication::translate("AutoSync", "Vosk model (%1.zip)").arg(m.name) + ";;*.zip");
		if (zipPath.isEmpty())
			return false;
	}
	else if (box.clickedButton() == download)
	{
		zipPath = tmp.path() + "/" + m.name + ".zip";
		if (!tmp.isValid())
		{
			QMessageBox::warning(parent, title, QCoreApplication::translate("AutoSync", "Cannot write the temporary file."));
			return false;
		}
		QString netError;
		int got = Download(parent, m.url, zipPath,
						   QCoreApplication::translate("AutoSync", "Downloading the %1 model...").arg(LanguageName(language)), &netError);
		if (got == 0)
			return false;
		if (got < 0)
		{
			QMessageBox::warning(parent, title,
				QCoreApplication::translate("AutoSync",
					"The download failed:\n%1\n\nYou can also download it with your browser:\n%2\n"
					"then choose \"I Already Have the .zip File...\".").arg(netError, m.url));
			return false;
		}
	}
	else
		return false;

	QApplication::setOverrideCursor(Qt::WaitCursor);
	bool ok = InstallModelZip(zipPath, language, &error);
	QApplication::restoreOverrideCursor();
	if (!ok)
		QMessageBox::warning(parent, title, error);
	return ok;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// the listening program

QString AutoSync::HelperPath()
{
	QString env = qEnvironmentVariable("PAPAGAYO_VOSK_HELPER"); // (for the tests)
	if (!env.isEmpty())
		return env;
#ifdef Q_OS_WIN
	return QCoreApplication::applicationDirPath() + "/vosk/papagayo-vosk.exe";
#else
	return QCoreApplication::applicationDirPath() + "/vosk/papagayo-vosk";
#endif
}

bool AutoSync::Listen(QWidget *parent, const QString &modelFolder, const QVector<qint16> &sound,
					  const QByteArray &grammar, QVector<HeardWord> *heard, QString *error)
{
	error->clear();
	heard->clear();
	QTemporaryDir tmp;
	QFile soundFile(tmp.path() + "/sound.raw"), wordsFile(tmp.path() + "/words.json");
	if (!tmp.isValid() || !soundFile.open(QIODevice::WriteOnly) || !wordsFile.open(QIODevice::WriteOnly))
	{
		*error = QCoreApplication::translate("AutoSync", "Cannot write the temporary file.");
		return false;
	}
	// 16-bit little-endian samples
	QByteArray raw;
	raw.resize(sound.size() * 2);
	for (int i = 0; i < sound.size(); i++)
	{
		quint16 s = (quint16)sound[i];
		raw[2 * i] = (char)(s & 0xFF);
		raw[2 * i + 1] = (char)(s >> 8);
	}
	soundFile.write(raw);
	soundFile.close();
	wordsFile.write(grammar);
	wordsFile.close();

	QProcess process;
	process.setProgram(HelperPath());
	process.setArguments(QStringList() << QDir::toNativeSeparators(modelFolder)
										<< QDir::toNativeSeparators(soundFile.fileName())
										<< (grammar.isEmpty() ? QString("-") // free listening
															  : QDir::toNativeSeparators(wordsFile.fileName())));
	process.setProcessChannelMode(QProcess::SeparateChannels);

	QString title = QCoreApplication::translate("AutoSync", "Automatic Synchronization");
	QProgressDialog progress(QCoreApplication::translate("AutoSync", "Listening to the song..."),
							 QCoreApplication::translate("AutoSync", "Cancel"), 0, 100, parent);
	progress.setWindowTitle(title);
	progress.setWindowModality(Qt::WindowModal);
	progress.setMinimumDuration(0);
	progress.setValue(0);

	QStringList jsonLines, errors;
	QByteArray pending;
	auto readLines = [&]() {
		pending += process.readAllStandardOutput();
		int nl;
		while ((nl = pending.indexOf('\n')) >= 0)
		{
			QString line = QString::fromUtf8(pending.left(nl)).trimmed();
			pending.remove(0, nl + 1);
			if (line.startsWith("P "))
				progress.setValue(qBound(0, line.mid(2).toInt(), 99));
			else if (line.startsWith("J "))
				jsonLines << line.mid(2);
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
	if (started) // (its end is only signalled by the loop below: it cannot be missed)
		loop.exec();
	if (progress.wasCanceled())
	{
		process.kill();
		process.waitForFinished(5000);
		return false; // cancelled: no error
	}
	if (!started || process.error() == QProcess::FailedToStart)
	{
		*error = QCoreApplication::translate("AutoSync", "The listening program could not start:\n%1")
				 .arg(QDir::toNativeSeparators(HelperPath()));
		return false;
	}
	process.waitForFinished(5000);
	readLines();
	progress.setValue(100);
	if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0 || !errors.isEmpty())
	{
		*error = QCoreApplication::translate("AutoSync", "The listening program stopped with an error:\n%1")
				 .arg(errors.isEmpty() ? QString::fromLocal8Bit(process.readAllStandardError()).trimmed()
									   : errors.join("\n"));
		return false;
	}
	*heard = ParseResults(jsonLines);
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// sound

QVector<float> AutoSync::Resample(const float *samples, qint64 frames, int channels, int channel,
								  int rate, int outRate, qint64 f0, qint64 f1)
{
	QVector<float> out;
	if (!samples || channels <= 0 || rate <= 0 || outRate <= 0)
		return out;
	f0 = qBound<qint64>(0, f0, frames);
	f1 = qBound<qint64>(f0, f1, frames);
	// one channel, or all of them mixed
	QVector<double> mono(f1 - f0);
	for (qint64 i = f0; i < f1; i++)
	{
		if (channel >= 0)
			mono[i - f0] = samples[i * channels + qMin(channel, channels - 1)];
		else
		{
			double s = 0;
			for (int c = 0; c < channels; c++)
				s += samples[i * channels + c];
			mono[i - f0] = s / channels;
		}
	}
	// resampled with a windowed-sinc filter (as audio converters do): when there are fewer samples,
	// the frequencies they cannot hold are removed cleanly first. (A plain average of the samples
	// lets high frequencies fold back into the voice, and the recognition hears fewer words.)
	const double step = (double)rate / outRate;
	const qint64 n = (f1 - f0) * outRate / rate; // (in whole numbers: no rounding error)
	out.resize(n);
	const double cutoff = 0.92 * qMin(1.0, 1.0 / step); // (in cycles per input sample, x2)
	const int half = (int)std::ceil(12.0 / cutoff); // 12 zero crossings on each side
	const int size = mono.size();
	// the position of output sample k in the input is k * rate / outRate: its fractional part comes
	// back every `period` samples, so the filter weights are computed once for each phase
	const qint64 g = std::gcd((qint64)rate, (qint64)outRate);
	const qint64 num = rate / g, period = outRate / g;
	const int taps = 2 * half;
	QVector<double> weights;
	if (period <= 4096)
	{
		weights.resize(period * taps);
		for (qint64 ph = 0; ph < period; ph++)
		{
			double frac = (double)((ph * num) % period) / period;
			double wsum = 0;
			for (int t = 0; t < taps; t++)
			{
				double d = frac + half - 1 - t; // x - j, with j = c - half + 1 + t
				double u = d / half;
				double w = 0;
				if (u > -1.0 && u < 1.0)
				{
					double arg = M_PI * cutoff * d;
					double sinc = (qAbs(arg) < 1e-9) ? 1.0 : std::sin(arg) / arg;
					w = sinc * (0.42 + 0.5 * std::cos(M_PI * u) + 0.08 * std::cos(2 * M_PI * u)); // Blackman
				}
				weights[ph * taps + t] = w;
				wsum += w;
			}
			for (int t = 0; t < taps && wsum != 0; t++)
				weights[ph * taps + t] /= wsum;
		}
	}
	for (qint64 k = 0; k < n; k++)
	{
		double v = 0;
		if (!weights.isEmpty())
		{
			qint64 c = (k * num) / period;
			const double *w = weights.constData() + (k % period) * taps;
			qint64 j0 = c - half + 1;
			for (int t = 0; t < taps; t++)
			{
				qint64 j = j0 + t;
				if (j >= 0 && j < size)
					v += mono[j] * w[t];
			}
		}
		else
		{ // (an odd pair of rates: the weights are computed for each sample)
			double x = k * step, wsum = 0;
			qint64 c = (qint64)std::floor(x);
			for (qint64 j = c - half + 1; j <= c + half; j++)
			{
				double d = x - j, u = d / half;
				if (u <= -1.0 || u >= 1.0)
					continue;
				double arg = M_PI * cutoff * d;
				double w = ((qAbs(arg) < 1e-9) ? 1.0 : std::sin(arg) / arg)
						   * (0.42 + 0.5 * std::cos(M_PI * u) + 0.08 * std::cos(2 * M_PI * u));
				wsum += w;
				if (j >= 0 && j < size)
					v += mono[j] * w;
			}
			if (wsum != 0)
				v /= wsum;
		}
		out[k] = (float)v;
	}
	return out;
}

QVector<qint16> AutoSync::Sound16k(const float *samples, qint64 frames, int channels, int rate, double t0, double t1)
{
	QVector<float> mono = Resample(samples, frames, channels, -1, rate, 16000,
								   (qint64)(t0 * rate), (qint64)(t1 * rate));
	QVector<qint16> out(mono.size());
	for (int i = 0; i < mono.size(); i++)
		out[i] = (qint16)qBound(-32768.0, mono[i] * 32767.0, 32767.0);
	return out;
}

QVector<qint16> AutoSync::Sound16k(const AudioExtractor *audio, double t0, double t1)
{
	if (!audio || !audio->fSamples || audio->fSndInfo.samplerate <= 0 || audio->fSndInfo.channels <= 0)
		return QVector<qint16>();
	return Sound16k(audio->fSamples, audio->fNumFrames, audio->fSndInfo.channels, audio->fSndInfo.samplerate, t0, t1);
}

QVector<float> AutoSync::Envelope(const QVector<qint16> &sound)
{
	const int hop = 160; // 10 ms at 16 kHz
	QVector<float> env;
	for (int i = 0; i + hop <= sound.size(); i += hop)
	{
		double s = 0;
		for (int j = 0; j < hop; j++)
			s += (double)sound[i + j] * sound[i + j];
		env << (float)qSqrt(s / hop);
	}
	return env;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// words

QString AutoSync::VoskWord(const QString &word)
{
	QString w = word.toLower();
	w.replace(QChar(0x2019), '\''); // typographic apostrophe
	w.replace(QChar(0x2223), ' ');	 // "|" typed in the text
	// no punctuation around the word (inside: ' and - stay, as in "l'ami", "peut-être")
	int a = 0, b = w.size();
	while (a < b && !w.at(a).isLetterOrNumber())
		a++;
	while (b > a && !w.at(b - 1).isLetterOrNumber())
		b--;
	return w.mid(a, b - a);
}

QString AutoSync::Normalize(const QString &word)
{
	QString d = VoskWord(word).normalized(QString::NormalizationForm_D);
	QString out;
	for (const QChar &c : d)
		if (c.isLetterOrNumber() && c.category() != QChar::Mark_NonSpacing)
			out += c;
	return out;
}

QByteArray AutoSync::Grammar(const QStringList &textWords)
{
	QStringList list;
	for (const QString &t : textWords)
	{
		QString w = VoskWord(t);
		if (w.isEmpty())
			continue;
		list << w;
		// words with a hyphen: also their parts (the model may know only those)
		if (w.contains('-'))
			for (const QString &p : w.split('-', Qt::SkipEmptyParts))
				list << p;
	}
	list.removeDuplicates();
	list << "[unk]";
	QJsonArray a;
	for (const QString &w : list)
		a.append(w);
	return QJsonDocument(a).toJson(QJsonDocument::Compact); // UTF-8, accents as they are
}

QVector<AutoSync::HeardWord> AutoSync::ParseResults(const QStringList &jsonLines)
{
	QVector<HeardWord> heard;
	for (const QString &line : jsonLines)
	{
		QJsonArray result = QJsonDocument::fromJson(line.toUtf8()).object().value("result").toArray();
		for (const QJsonValue &v : result)
		{
			QJsonObject o = v.toObject();
			HeardWord h;
			h.text = o.value("word").toString();
			h.start = o.value("start").toDouble();
			h.end = o.value("end").toDouble();
			h.conf = o.value("conf").toDouble(1.0);
			if (h.text.isEmpty() || h.text == "[unk]")
				continue;
			heard << h;
		}
	}
	return heard;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// timing

static bool EndsPhrase(const QString &word)
{
	static const QRegularExpression re("[.,!?;:\\x{2026}]\\W*$");
	return re.match(word).hasMatch();
}

QVector<AutoSync::WordTiming> AutoSync::Align(const QStringList &textWords, const QVector<HeardWord> &heard,
											  const QVector<float> &envelope, double duration, const QVector<int> &phraseOf)
{
	const int n = textWords.size(), m = heard.size();
	QVector<WordTiming> timing(n);
	QVector<bool> known(n, false);
	QStringList text;
	for (const QString &w : textWords)
		text << Normalize(w);
	QStringList said;
	for (const HeardWord &h : heard)
		said << Normalize(h.text);
	// how much a matched word can be trusted: long and rare in the text ("grand", "sturdy") rather
	// than short and frequent ("a", "it's", or "christmas" in a chorus sung 6 times)
	QHash<QString, int> count;
	for (const QString &t : text)
		count[t]++;
	auto strength = [&](const QVector<int> &words) {
		double st = 0;
		for (int r : words)
			st += (double)text[r].size() / qMax(1, count.value(text[r]));
		return st;
	};
	QVector<bool> refused(m, false); // heard words that cannot belong to this text (see below)
	QVector<int> firstHeard(n, -1), lastHeard(n, -1);

	for (int pass = 0; pass < 12; pass++)
	{
		// best matching of the text words with the heard words, in order: a text word matches
		// one heard word, or the 2-3 heard words of its parts ("peut-être" heard as "peut" "être")
		QVector<QVector<int>> score(n + 1, QVector<int>(m + 1, 0));
		QVector<QVector<char>> move(n + 1, QVector<char>(m + 1, 0)); // 'u' skip text, 'l' skip heard, 1..3 match
		for (int i = 1; i <= n; i++)
		{
			score[i][0] = -i;
			move[i][0] = 'u';
		}
		for (int j = 1; j <= m; j++)
		{
			score[0][j] = -j;
			move[0][j] = 'l';
		}
		for (int i = 1; i <= n; i++)
			for (int j = 1; j <= m; j++)
			{
				int best = score[i - 1][j] - 1;
				char bm = 'u';
				if (score[i][j - 1] - 1 > best)
				{
					best = score[i][j - 1] - 1;
					bm = 'l';
				}
				QString joined;
				for (int k = 1; k <= 3 && k <= j; k++)
				{
					if (refused[j - k])
						break;
					joined = said[j - k] + joined;
					if (!text[i - 1].isEmpty() && joined == text[i - 1] && score[i - 1][j - k] + 3 > best)
					{
						best = score[i - 1][j - k] + 3;
						bm = (char)k;
					}
				}
				score[i][j] = best;
				move[i][j] = bm;
			}
		firstHeard.fill(-1);
		lastHeard.fill(-1);
		known.fill(false);
		for (int i = n, j = m; i > 0 || j > 0;)
		{
			char mv = move[i][j];
			if (i > 0 && j > 0 && mv >= 1 && mv <= 3)
			{
				timing[i - 1].start = heard[j - mv].start;
				timing[i - 1].end = heard[j - 1].end;
				timing[i - 1].guessed = false;
				known[i - 1] = true;
				firstHeard[i - 1] = j - mv;
				lastHeard[i - 1] = j - 1;
				i--;
				j -= mv;
			}
			else if (i > 0 && (mv == 'u' || j == 0))
				i--;
			else
				j--;
		}

		// the words of a phrase follow each other: a word matched far away from the others of its
		// phrase was heard elsewhere (another voice saying the same word...). In each phrase, the
		// largest group of matched words close in time is kept; the others are refused and the
		// matching is done again without them.
		if (phraseOf.size() != n)
			break;
		bool changed = false;
		for (int a = 0; a < n;)
		{
			int b = a;
			while (b < n && phraseOf[b] == phraseOf[a])
				b++;
			QVector<int> matched;
			for (int q = a; q < b; q++)
				if (known[q])
					matched << q;
			// groups of matched words with no long silence between them
			QVector<QVector<int>> groups;
			for (int k = 0; k < matched.size(); k++)
			{
				if (k > 0)
				{
					int p = matched[k - 1], q = matched[k];
					double gap = timing[q].start - timing[p].end;
					double limit = 2.0 + 0.8 * (q - p - 1); // (the words in between were not heard)
					if (gap <= limit && !groups.isEmpty())
					{
						groups.last() << q;
						continue;
					}
				}
				groups << QVector<int>({matched[k]});
			}
			int keep = 0;
			for (int g = 1; g < groups.size(); g++)
				if (groups[g].size() > groups[keep].size()
					|| (groups[g].size() == groups[keep].size() && strength(groups[g]) > strength(groups[keep])))
					keep = g;
			// one or two short, frequent words ("to", "a", "it's" of a chorus) are too weak to place a
			// long phrase: in music or a held note they are often heard by mistake; without them, the
			// phrase goes where the voice starts again
			bool weak = !groups.isEmpty() && b - a >= 5 && groups[keep].size() <= 2 && strength(groups[keep]) < 1.0;
			for (int g = 0; g < groups.size(); g++)
				if (g != keep || weak)
					for (int q : groups[g])
					{
						for (int h = firstHeard[q]; h <= lastHeard[q]; h++)
							refused[h] = true;
						known[q] = false;
						changed = true;
					}
			a = b;
		}
		// the words have to fit: two matched words too close for the words not heard between them
		// cannot both be right; the weaker side is refused (see `strength`: "it's", "a" of a chorus
		// against "grand")
		if (!changed)
		{
			QVector<int> matched;
			for (int q = 0; q < n; q++)
				if (known[q])
					matched << q;
			auto cluster = [&](int q) { // the matched words of q's phrase close to it
				QVector<int> c;
				for (int r : matched)
					if (phraseOf[r] == phraseOf[q] && qAbs(timing[r].start - timing[q].start) < 4.0)
						c << r;
				return c;
			};
			for (int k = 1; k < matched.size(); k++)
			{
				int p = matched[k - 1], q = matched[k];
				if (phraseOf[p] == phraseOf[q])
					continue; // (inside a phrase, small words can be swallowed in fast speech)
				double room = timing[q].start - timing[p].end;
				double need = 0.12 * (q - p - 1); // (a word, even short and quick, takes about 0.12 s)
				if (room >= need)
					continue;
				QVector<int> a = cluster(p), b = cluster(q);
				const QVector<int> &weak = (strength(a) <= strength(b)) ? a : b;
				for (int r : weak)
				{
					for (int h = firstHeard[r]; h <= lastHeard[r] && h >= 0; h++)
						refused[h] = true;
					known[r] = false;
				}
				changed = true;
				break; // one at a time: match again
			}
		}
		if (!changed)
			break;
	}

	// where there is sound (loudness above the background)
	QVector<float> sorted = envelope;
	std::sort(sorted.begin(), sorted.end());
	float noise = sorted.isEmpty() ? 0 : sorted[sorted.size() / 10];
	float peak = sorted.isEmpty() ? 0 : sorted[qMin(sorted.size() - 1, (int)(sorted.size() * 0.98))];
	float threshold = noise + 0.12f * (peak - noise);
	// the heard words not matched with this text were said by another voice (Vosk listens for the
	// words of every voice): that sound is not free for the words of this voice
	QVector<bool> taken(envelope.size(), false);
	{
		QVector<bool> used(m, false);
		for (int q = 0; q < n; q++)
			if (known[q])
				for (int h = firstHeard[q]; h <= lastHeard[q] && h >= 0; h++)
					used[h] = true;
		for (int h = 0; h < m; h++)
			if (!used[h])
				for (int i = qMax(0, (int)(heard[h].start * 100)); i < qMin(envelope.size(), (int)(heard[h].end * 100) + 1); i++)
					taken[i] = true;
	}
	auto voiced = [&](double t0, double t1, double *v0, double *v1) {
		*v0 = t0;
		*v1 = t1;
		int a = qMax(0, (int)(t0 * 100)), b = qMin(envelope.size(), (int)(t1 * 100));
		int first = -1, last = -1;
		for (int i = a; i < b; i++)
			if (envelope[i] > threshold && !taken[i])
			{
				if (first < 0)
					first = i;
				last = i;
			}
		if (first >= 0)
		{
			*v0 = qMax(t0, first / 100.0);
			*v1 = qMin(t1, (last + 1) / 100.0);
		}
	};
	// where the sound starts again after a pause (a breath, 0.15 s at least) between t0 and t1:
	// a new phrase begins there; -1 if there is none
	auto onset = [&](double t0, double t1) {
		int a = qMax(0, (int)(t0 * 100)), b = qMin(envelope.size(), (int)(t1 * 100));
		int quiet = 0;
		for (int i = a; i < b; i++)
		{
			bool sound = envelope[i] > threshold && !taken[i];
			if (!sound)
				quiet++;
			else
			{
				if (quiet >= 15)
					return i / 100.0;
				quiet = 0;
			}
		}
		return -1.0;
	};
	// for the sung words: where the voice starts again after a clear pause (0.3 s of quiet, all
	// voices together: a word heard there that was refused may be false) between t0 and t1, the
	// last one; -1 if there is none
	auto lastOnset = [&](double t0, double t1) {
		int a = qMax(0, (int)(t0 * 100)), b = qMin(envelope.size(), (int)(t1 * 100));
		int quiet = 0;
		double last = -1.0;
		for (int i = a; i < b; i++)
		{
			if (envelope[i] <= threshold)
				quiet++;
			else
			{
				if (quiet >= 30)
					last = i / 100.0;
				quiet = 0;
			}
		}
		return last;
	};
	// the restart closest to `target` between t0 and t1; -1 if there is none
	auto nearestOnset = [&](double t0, double t1, double target) {
		int a = qMax(0, (int)(t0 * 100)), b = qMin(envelope.size(), (int)(t1 * 100));
		int quiet = 0;
		double best = -1.0;
		for (int i = a; i < b; i++)
		{
			if (envelope[i] <= threshold)
				quiet++;
			else
			{
				if (quiet >= 30 && (best < 0 || qAbs(i / 100.0 - target) < qAbs(best - target)))
					best = i / 100.0;
				quiet = 0;
			}
		}
		return best;
	};
	// where the voice stops for a clear pause (0.3 s at least) between t0 and t1; -1 if it doesn't
	auto pause = [&](double t0, double t1) {
		int a = qMax(0, (int)(t0 * 100)), b = qMin(envelope.size(), (int)(t1 * 100));
		int quiet = 0;
		for (int i = a; i < b; i++)
		{
			if (envelope[i] > threshold)
				quiet = 0;
			else if (++quiet >= 30)
				return (i - 29) / 100.0;
		}
		return -1.0;
	};
	auto natural = [&](int q) { return qBound(0.15, 0.08 + 0.06 * qMax(1, text[q].size()), 0.6); };

	// the words not heard
	const bool usePhrases = phraseOf.size() == n;
	auto place = [&](int q, double &c, double d) {
		timing[q] = {c, c + d, true};
		c += d;
	};
	for (int k = 0; k < n;)
	{
		if (known[k])
		{
			k++;
			continue;
		}
		int e = k;
		while (e < n && !known[e])
			e++;
		double t0 = (k > 0) ? timing[k - 1].end : 0.0;
		double t1 = (e < n) ? timing[e].start : duration;
		if (t1 < t0)
			t1 = t0;
		double need = 0;
		for (int q = k; q < e; q++)
			need += natural(q);

		if (usePhrases && k > 0 && e < n && phraseOf[k - 1] == phraseOf[e])
		{
			// inside a phrase: the words fill the space between their heard neighbours, in
			// proportion (a sung word lasts as long as the note)
			double c = t0;
			for (int q = k; q < e; q++)
				place(q, c, (t1 - t0) * natural(q) / need);
		}
		else if (usePhrases)
		{
			// the end of the phrase of the previous heard word follows it; the beginning of the
			// phrase of the next heard word is glued to it; whole phrases not heard at all go in
			// the free space between, where there is sound
			int prevPhrase = (k > 0) ? phraseOf[k - 1] : -1;
			int nextPhrase = (e < n) ? phraseOf[e] : -1;
			int leftEnd = k, rightStart = e;
			while (leftEnd < e && k > 0 && phraseOf[leftEnd] == prevPhrase)
				leftEnd++;
			while (rightStart > leftEnd && e < n && phraseOf[rightStart - 1] == nextPhrase)
				rightStart--;
			double sc = qMin(1.0, qMax(0.01, t1 - t0) / need);
			double leftNeed = 0, rightNeed = 0, middleNeed = 0;
			for (int q = k; q < leftEnd; q++)
				leftNeed += natural(q) * sc;
			for (int q = rightStart; q < e; q++)
				rightNeed += natural(q) * sc;
			for (int q = leftEnd; q < rightStart; q++)
				middleNeed += natural(q) * sc;
			// sung words last as long as the voice holds them: the end of a phrase stretches until
			// the voice stops, and the beginning of the next one starts where the voice starts again
			// (at most 4 times their usual length, 3 for a beginning; clear pauses are found on a
			// voice-only track)
			double leftStretch = 1.0, rightStretch = 1.0, rightAt = -1.0;
			if (leftNeed > 0 && rightStart == leftEnd) // (whole phrases in between need the sound)
			{
				double stop = pause(t0, t1 - rightNeed - middleNeed);
				if (stop > t0 + leftNeed)
					leftStretch = qMin(4.0, (stop - t0) / leftNeed);
			}
			if (rightNeed > 0)
			{
				double from = t0 + leftNeed * leftStretch + middleNeed;
				double go = lastOnset(from, t1 - rightNeed);
				if (go >= 0 && t1 - go <= 3.0 * rightNeed)
				{
					rightAt = go;
					rightStretch = (t1 - go) / rightNeed;
				}
			}
			double c = t0;
			for (int q = k; q < leftEnd; q++)
				place(q, c, natural(q) * sc * leftStretch);
			double leftStop = c;
			double rightGo = qMax(leftStop, (rightAt >= 0) ? rightAt : t1 - rightNeed);
			c = rightGo;
			for (int q = rightStart; q < e; q++)
				place(q, c, natural(q) * sc * rightStretch);
			if (rightStart > leftEnd)
			{ // whole phrases in between: spread over the sound found between
				double v0, v1;
				voiced(leftStop, rightGo, &v0, &v1);
				QVector<int> starts;
				for (int q = leftEnd; q < rightStart; q++)
					if (q == leftEnd || phraseOf[q] != phraseOf[q - 1])
						starts << q;
				// the first one where the free sound begins, the next ones spread after it
				double free = qMax(0.0, (v1 - v0) - middleNeed);
				double space = (starts.size() > 1) ? free / starts.size() : 0.0;
				c = (v1 - v0 >= middleNeed) ? v0 : leftStop;
				double go = onset(leftStop, rightGo - middleNeed);
				if (go >= 0)
					c = go;
				for (int q = leftEnd; q < rightStart; q++)
				{
					if (starts.contains(q) && q != leftEnd)
					{
						// the next phrase starts where the voice starts again after a clear pause,
						// if there is one in time; otherwise the free space is shared out
						double rest = 0;
						for (int r = q; r < rightStart; r++)
							rest += natural(r) * sc;
						double again = nearestOnset(c, rightGo - rest, c + space);
						c = (again >= 0) ? again : c + space;
					}
					place(q, c, natural(q) * sc);
				}
			}
		}
		else
		{
			// no phrases given: punctuation tells where phrases begin
			double v0, v1;
			voiced(t0, t1, &v0, &v1);
			bool startsPhrase = (k == 0) || EndsPhrase(textWords[k - 1]);
			int cut = startsPhrase ? k : e; // words before `cut` follow the previous word
			for (int q = k; q < e - 1; q++)
				if (EndsPhrase(textWords[q]))
					cut = q + 1;
			double room = qMax(0.01, v1 - v0);
			double sc = qMin(1.0, room / need);
			double c = v0;
			for (int q = k; q < cut; q++)
				place(q, c, natural(q) * sc);
			double rightNeed = 0;
			for (int q = cut; q < e; q++)
				rightNeed += natural(q) * sc;
			c = qMax(c, v1 - rightNeed);
			for (int q = cut; q < e; q++)
				place(q, c, natural(q) * sc);
		}
		k = e;
	}
	return timing;
}

int AutoSync::Apply(const QList<LipsyncPhrase *> &phrases, const QVector<WordTiming> &timing,
					double offset, int fps, int lastFrame)
{
	QList<LipsyncWord *> words;
	for (LipsyncPhrase *p : phrases)
		for (LipsyncWord *w : p->fWords)
			words << w;
	int count = qMin(words.size(), timing.size());
	int prevEnd = -1;
	for (int i = 0; i < count; i++)
	{
		LipsyncWord *w = words[i];
		int start = qRound((timing[i].start + offset) * fps);
		int end = qRound((timing[i].end + offset) * fps) - 1;
		// in order, without overlapping, long enough for its mouths
		start = qMax(start, prevEnd + 1);
		end = qMax(end, start + qMax(0, w->MinLength() - 1));
		if (end > lastFrame)
		{
			end = lastFrame;
			start = qMin(start, qMax(prevEnd + 1, end - qMax(0, w->MinLength() - 1)));
		}
		w->fStartFrame = start;
		w->fEndFrame = qMax(start, end);
		w->fAutoGuessed = timing[i].guessed;
		prevEnd = w->fEndFrame;
	}
	// each phrase spans its words; the mouths are spread in each word
	for (LipsyncPhrase *p : phrases)
	{
		if (p->fWords.isEmpty())
			continue;
		p->fStartFrame = p->fWords.first()->fStartFrame;
		p->fEndFrame = p->fWords.last()->fEndFrame;
		for (LipsyncWord *w : p->fWords)
			p->RepositionWord(w);
	}
	return count;
}
