#ifdef _WIN32
#include <windows.h>
#define ENABLE_SNDFILE_WINDOWS_PROTOTYPES 1 // gives sf_wchar_open()
#endif
#include <QFile>

#include "audioextractor.h"
#include "mp3decoder.h"

#define MAX_AUDIO_FRAMES	53000000

AudioExtractor::AudioExtractor(const QString &path, bool reverse)
{
	fNumFrames = 0;
	fNumSamples = 0;
	fSamples = NULL;
	memset(&fSndInfo, 0, sizeof(fSndInfo));

	if (path.isEmpty())
		return;
	
	// The sound file might already be in the right format (AIFF or WAV), try and read it. 
    bool soundRead = ReadSoundFile(path);
	if (!soundRead)
		soundRead = ReadMp3File(path); // not a format libsndfile knows: maybe an MP3
    
	if (soundRead && reverse)
	{
		int32	revI;
		float	temp;

		for (int32 i = 0; i < fSndInfo.frames / 2; i++)
		{
			revI = (int32)fSndInfo.frames - 1 - i;
			for (int32 j = 0; j < fSndInfo.channels; j++)
			{
				temp = fSamples[i * fSndInfo.channels + j];
				fSamples[i * fSndInfo.channels + j] = fSamples[revI * fSndInfo.channels + j];
				fSamples[revI * fSndInfo.channels + j] = temp;
			}
		}
	}
}

AudioExtractor::~AudioExtractor()
{
	if (fSamples)
		delete [] fSamples;
}

bool AudioExtractor::IsValid() const
{
	if (fSamples == NULL)
		return false;
	return true;
}

real AudioExtractor::Duration() const
{
	if (fSamples == NULL)
		return 0.0f;

	return (real)fSndInfo.frames / (real)fSndInfo.samplerate;
}

real AudioExtractor::GetAmplitude(real startTime, real duration) const
{
	if (fSamples == NULL || duration < 0.0f)
		return 0.0f;

	uint32	i, start, end;
	real	sample, total = 0.0f;

	start = TimeToSample(startTime, true);
	end = TimeToSample(startTime + duration, true);
	if (end == start)
		return 0.0f;
	for (i = start; i < end; i++)
	{
		sample = PG_FABS(fSamples[i]);
		if (sample > 1.001f)
			continue;
		total += sample;
	}
	total = total / (real)(end - start);
	return total;
}

real AudioExtractor::GetRMSAmplitude(real startTime, real duration) const
{
	if (fSamples == NULL || duration < 0.0f)
		return 0.0f;

	uint32	i, start, end;
	real	sample, total = 0.0f;

	start = TimeToSample(startTime, true);
	end = TimeToSample(startTime + duration, true);
	if (end == start)
		return 0.0f;
	for (i = start; i < end; i++)
	{
		sample = PG_FABS(fSamples[i]);
		if (sample > 1.001f)
			continue;
		total += sample * sample;
	}
	total = total / (real)(end - start);
	return (real)sqrt(total);
}

real AudioExtractor::GetMaxAmplitude(real startTime, real duration) const
{
	if (fSamples == NULL || duration < 0.0f)
		return 0.0f;

	uint32	i, start, end;
	real	sample, max = -PG_HUGE;

	start = TimeToSample(startTime, true);
	end = TimeToSample(startTime + duration, true);
	if (end == start)
		return 0.0f;
	for (i = start; i < end; i++)
	{
		sample = PG_FABS(fSamples[i]);
		if (sample > 1.001f)
			continue;
		max = PG_MAX(max, sample);
	}
	return max;
}

uint32 AudioExtractor::NumSamples() const
{
	return fNumSamples;
}

int32 AudioExtractor::SampleRate() const
{
	return fSndInfo.samplerate;
}

real *AudioExtractor::Buffer() const
{
	return fSamples;
}

uint32 AudioExtractor::TimeToSample(real time, bool clamped) const
{
	if (fSamples == NULL)
		return 0;

	// computed with a signed 64-bit integer: a negative time used to wrap around
	// to a huge unsigned value (and the "< 0" clamp could never work)
	qint64	sample = (qint64)PG_ROUND(time * (real)(fSndInfo.samplerate * fSndInfo.channels));
	if (fSndInfo.channels > 0)
		sample -= sample % fSndInfo.channels; // start of a frame (all channels)
	if (clamped)
	{
		if (sample < 0)
			sample = 0;
		if (sample > (qint64)fNumSamples - 1)
			sample = PG_MAX((qint64)0, (qint64)fNumSamples - 1);
	}
	return (uint32)sample;
}

bool AudioExtractor::ReadMp3File(const QString &soundFilePath)
{
	QVector<float> decoded;
	int channels = 0, sampleRate = 0;
	if (!DecodeMp3File(soundFilePath, decoded, channels, sampleRate))
		return false;

	sf_count_t frames = decoded.size() / channels;
	if (frames <= 0)
		return false;
	if (frames > MAX_AUDIO_FRAMES)
		frames = MAX_AUDIO_FRAMES;
	memset(&fSndInfo, 0, sizeof(fSndInfo));
	fSndInfo.frames = frames;
	fSndInfo.channels = channels;
	fSndInfo.samplerate = sampleRate;
	fNumSamples = (uint32)(frames * channels);
	fSamples = new float[fNumSamples];
	memcpy(fSamples, decoded.constData(), fNumSamples * sizeof(float));
	fNumFrames = frames;
	return true;
}

bool AudioExtractor::ReadSoundFile(const QString &soundFilePath)
{
#ifdef _WIN32
	// Windows: open with the Unicode file name, so that paths containing
	// accents (e.g. C:\Users\Hélène\...) work
	SNDFILE *sndFile = sf_wchar_open((LPCWSTR)soundFilePath.utf16(), SFM_READ, &fSndInfo);
#else
	SNDFILE *sndFile = sf_open(QFile::encodeName(soundFilePath).constData(), SFM_READ, &fSndInfo);
#endif
	if (!sndFile)
		return false;
	if (fSndInfo.frames <= 0 || fSndInfo.channels <= 0)
	{ // empty or unusable file
		sf_close(sndFile);
		return false;
	}

    if (fSndInfo.frames > MAX_AUDIO_FRAMES)
        fSndInfo.frames = MAX_AUDIO_FRAMES;
    fNumSamples = (int32)(fSndInfo.frames * fSndInfo.channels);
    fSamples = new float[fNumSamples];
/*	if (sndFormat == (SF_FORMAT_OGG | SF_FORMAT_VORBIS))
	{
		float		*bufPtr = fSamples;
		sf_count_t	sampleCount = fNumSamples;
		sf_count_t	chunkSize = 65536;
		sf_count_t	readCount;
		
		while (sampleCount > chunkSize)
		{
			readCount = sf_read_float(sndFile, bufPtr, chunkSize);
			if (readCount == 0)
				break;
			bufPtr += readCount;
			sampleCount -= readCount;
		}
		if (sampleCount > 0)
			sf_read_float(sndFile, bufPtr, chunkSize);
		fNumFrames = fSndInfo.frames;
	}
	else*/
	{
		fNumFrames = sf_readf_float(sndFile, fSamples, fSndInfo.frames);
	}
    sf_close(sndFile);
    return true;
}
