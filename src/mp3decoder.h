#ifndef MP3DECODER_H
#define MP3DECODER_H

#include <QString>
#include <QVector>

// Decodes a whole MP3 file into interleaved float samples (-1..1).
// Returns false if the file cannot be read or is not an MP3 file.
bool DecodeMp3File(const QString &path, QVector<float> &samples, int &channels, int &sampleRate);

#endif // MP3DECODER_H
