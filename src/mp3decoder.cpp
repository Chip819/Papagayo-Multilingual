#include <QFile>

#include "mp3decoder.h"

// minimp3 (CC0, see src/minimp3/LICENSE): the implementation is compiled here only
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_FLOAT_OUTPUT
#include "minimp3/minimp3_ex.h"

bool DecodeMp3File(const QString &path, QVector<float> &samples, int &channels, int &sampleRate)
{
	samples.clear();
	channels = 0;
	sampleRate = 0;

	// read the file with Qt (handles Unicode paths on Windows), then decode from memory
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly))
		return false;
	QByteArray data = file.readAll();
	file.close();
	if (data.isEmpty())
		return false;

	mp3dec_t decoder;
	mp3dec_file_info_t info;
	memset(&info, 0, sizeof(info));
	int result = mp3dec_load_buf(&decoder, (const uint8_t *)data.constData(), (size_t)data.size(), &info, NULL, NULL);
	if (result != 0 || info.buffer == NULL || info.samples == 0 || info.channels <= 0 || info.hz <= 0)
	{
		free(info.buffer);
		return false;
	}

	samples.resize((int)info.samples);
	memcpy(samples.data(), info.buffer, info.samples * sizeof(float));
	channels = info.channels;
	sampleRate = info.hz;
	free(info.buffer);
	return true;
}
