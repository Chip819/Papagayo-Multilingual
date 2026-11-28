#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTextStream>

#include "lipsyncdoc.h"
#include "personaldictionary.h"

namespace
{
	QString				gPath;
	bool				gLoaded = false;
	QList<PersonalDictionary::Entry> gEntries;
	QHash<QString, int>	gIndex; // "FR|word" -> position in gEntries

	QString IndexKey(const QString &language, const QString &word)
	{
		return language.toUpper() + "|" + PersonalDictionary::Key(word);
	}

	void RebuildIndex()
	{
		gIndex.clear();
		for (int i = 0; i < gEntries.size(); i++)
			gIndex.insert(IndexKey(gEntries[i].language, gEntries[i].word), i);
	}

	void Load()
	{
		if (gLoaded)
			return;
		gLoaded = true;
		gEntries.clear();

		QFile f(PersonalDictionary::FilePath());
		if (!f.open(QIODevice::ReadOnly))
		{
			RebuildIndex();
			return; // no personal dictionary yet
		}
		QString text = LipsyncDoc::DecodeText(f.readAll()); // UTF-8 (or an 8-bit file edited by hand)
		f.close();

		const QStringList lines = text.split('\n');
		for (int i = 0; i < lines.size(); i++)
		{
			QString line = lines.at(i).trimmed();
			if (line.isEmpty() || line.startsWith('#'))
				continue;
			QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
			if (parts.size() < 3)
				continue;
			PersonalDictionary::Entry e;
			e.language = parts.takeFirst().toUpper();
			e.word = parts.takeFirst();
			for (int k = 0; k < parts.size(); k++)
			{
				QString mouth = PersonalDictionary::NormalizeMouth(parts.at(k));
				if (!mouth.isEmpty())
					e.mouths << mouth;
			}
			if (LipsyncDoc::Languages().contains(e.language) && !PersonalDictionary::Key(e.word).isEmpty() && !e.mouths.isEmpty())
			{
				int existing = -1;
				for (int k = 0; k < gEntries.size(); k++)
				{
					if (IndexKey(gEntries[k].language, gEntries[k].word) == IndexKey(e.language, e.word))
						existing = k;
				}
				if (existing >= 0)
					gEntries[existing] = e; // the last line wins
				else
					gEntries << e;
			}
		}
		RebuildIndex();
	}

	bool Save()
	{
		QString path = PersonalDictionary::FilePath();
		QDir().mkpath(QFileInfo(path).absolutePath());
		QSaveFile f(path); // written to a temporary file first: never left half-written
		if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
			return false;
		QTextStream out(&f);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
		out.setEncoding(QStringConverter::Utf8);
#else
		out.setCodec("UTF-8");
#endif
		out << "# Papagayo - personal dictionary (shared by all projects)\n";
		out << "# language <tab> word <tab> mouths (AI O E U L WQ MBP FV etc rest)\n";
		for (int i = 0; i < gEntries.size(); i++)
			out << gEntries[i].language << '\t' << gEntries[i].word << '\t' << gEntries[i].mouths.join(' ') << '\n';
		out.flush();
		return f.commit();
	}
}

QString PersonalDictionary::FilePath()
{
	if (gPath.isEmpty())
		gPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/personal_dictionary.txt";
	return gPath;
}

void PersonalDictionary::SetFilePath(const QString &path)
{
	gPath = path;
	gLoaded = false;
}

QString PersonalDictionary::Key(const QString &word)
{
	static const QRegularExpression punctuation(QString::fromUtf8("[.,!?;:/()\"¿¡«»…–—]"));
	QString key = word.toLower();
	key.replace(QChar(0x2019), QChar('\''));
	key.remove(punctuation);
	return key.trimmed();
}

QStringList PersonalDictionary::ValidMouths()
{
	return QStringList() << "AI" << "O" << "E" << "U" << "L" << "WQ" << "MBP" << "FV" << "etc" << "rest";
}

QString PersonalDictionary::NormalizeMouth(const QString &mouth)
{
	QStringList valid = ValidMouths();
	for (int i = 0; i < valid.size(); i++)
	{
		if (valid.at(i).compare(mouth.trimmed(), Qt::CaseInsensitive) == 0)
			return valid.at(i);
	}
	return QString();
}

bool PersonalDictionary::Lookup(const QString &language, const QString &word, QStringList &mouths)
{
	Load();
	QHash<QString, int>::const_iterator it = gIndex.constFind(IndexKey(language, word));
	if (it == gIndex.constEnd())
		return false;
	mouths = gEntries.at(it.value()).mouths;
	return true;
}

QList<PersonalDictionary::Entry> PersonalDictionary::Entries()
{
	Load();
	return gEntries;
}

bool PersonalDictionary::Set(const QString &language, const QString &word, const QStringList &mouths)
{
	Load();
	Entry e;
	e.language = language.toUpper();
	e.word = Key(word);
	for (int i = 0; i < mouths.size(); i++)
	{
		QString mouth = NormalizeMouth(mouths.at(i));
		if (!mouth.isEmpty())
			e.mouths << mouth;
	}
	if (e.word.isEmpty() || e.mouths.isEmpty())
		return false;
	QHash<QString, int>::const_iterator it = gIndex.constFind(IndexKey(e.language, e.word));
	if (it != gIndex.constEnd())
		gEntries[it.value()] = e;
	else
		gEntries << e;
	RebuildIndex();
	return Save();
}

bool PersonalDictionary::Remove(const QString &language, const QString &word)
{
	Load();
	QHash<QString, int>::const_iterator it = gIndex.constFind(IndexKey(language, word));
	if (it == gIndex.constEnd())
		return false;
	gEntries.removeAt(it.value());
	RebuildIndex();
	return Save();
}

bool PersonalDictionary::ReplaceAll(const QList<Entry> &entries)
{
	Load();
	gEntries.clear();
	QHash<QString, int> seen;
	for (int i = 0; i < entries.size(); i++)
	{
		Entry e = entries.at(i);
		e.language = e.language.toUpper();
		e.word = Key(e.word);
		if (e.word.isEmpty() || e.mouths.isEmpty())
			continue;
		QString k = IndexKey(e.language, e.word);
		if (seen.contains(k))
			gEntries[seen.value(k)] = e; // the same word twice: the last one wins
		else
		{
			seen.insert(k, gEntries.size());
			gEntries << e;
		}
	}
	RebuildIndex();
	return Save();
}

void PersonalDictionary::Reload()
{
	gLoaded = false;
	Load();
}
