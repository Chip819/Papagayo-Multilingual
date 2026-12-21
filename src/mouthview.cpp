#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QPainter>
#include <QSettings>
#include <QTextStream>

#include "mouthview.h"

MouthView::MouthView(QWidget *parent) :
	QWidget(parent)
{
	fDoc = NULL;
	fMouthID = 0;
	fFrame = 0;

	LipsyncDoc::LoadDictionaries();

	const char *builtIn[kBuiltInSets][2] = {
		{ "Mouth 1", "1_Mouth_1" }, { "Mouth 2", "2_Mouth_2" },
		{ "Gary C Martin", "3_Gary_C_Martin" }, { "Preston Blair", "4_Preston_Blair" } };
	for (int32 mouth = 0; mouth < kBuiltInSets; mouth++)
	{
		MouthSet set;
		set.name = builtIn[mouth][0];
		QString basePath = QString(":/mouths/mouths/") + builtIn[mouth][1] + "/";
		for (int32 i = 0; i < LipsyncDoc::Phonemes.size(); i++)
			set.images.insert(LipsyncDoc::Phonemes[i], QImage(basePath + LipsyncDoc::Phonemes[i] + ".jpg"));
		fSets << set;
	}

	// the sets added by the user (a folder that cannot be found is left out this time,
	// but kept in the settings, so that it comes back with its folder)
	QSettings settings;
	int n = settings.beginReadArray("mouthSets");
	for (int i = 0; i < n; i++)
	{
		settings.setArrayIndex(i);
		MouthSet set;
		set.name = settings.value("name").toString();
		set.folder = settings.value("folder").toString();
		if (!set.folder.isEmpty() && LoadFolder(set.folder, set.images, nullptr))
			fSets << set;
	}
	settings.endArray();
}

MouthView::~MouthView()
{
}

QStringList MouthView::ImageSuffixes()
{
	QStringList s;
	for (const char *x : { "png", "jpg", "jpeg", "bmp", "gif", "webp", "tif", "tiff" })
		if (QImageReader::supportedImageFormats().contains(QByteArray(x)))
			s << x;
	return s;
}

bool MouthView::LoadFolder(const QString &folder, QHash<QString, QImage> &images, QStringList *missing)
{
	images.clear();
	QDir dir(folder);
	if (!dir.exists())
	{
		if (missing)
			*missing = LipsyncDoc::Phonemes;
		return false;
	}
	// the names of the files, whatever their case: "ai.PNG" is the picture of AI
	QHash<QString, QString> files;
	QStringList suffixes = ImageSuffixes();
	for (const QFileInfo &f : dir.entryInfoList(QDir::Files))
		if (suffixes.contains(f.suffix().toLower()) && !files.contains(f.completeBaseName().toLower()))
			files.insert(f.completeBaseName().toLower(), f.absoluteFilePath());
	QStringList lacking;
	for (const QString &ph : LipsyncDoc::Phonemes)
	{
		QImage img(files.value(ph.toLower()));
		if (img.isNull())
			lacking << ph;
		else
			images.insert(ph, img);
	}
	if (missing)
		*missing = lacking;
	return lacking.isEmpty();
}

int32 MouthView::AddSet(const QString &folder)
{
	MouthSet set;
	set.folder = QDir::cleanPath(QFileInfo(folder).absoluteFilePath());
	if (!LoadFolder(set.folder, set.images, nullptr))
		return -1;
	// the same folder again: its pictures are read again
	for (int32 i = kBuiltInSets; i < fSets.size(); i++)
		if (QDir::cleanPath(fSets[i].folder) == set.folder)
		{
			fSets[i].images = set.images;
			update();
			return i;
		}
	// the name of the folder, made different from the names in the list
	QString base = QDir(set.folder).dirName(), name = base;
	auto taken = [this](const QString &n) {
		for (const MouthSet &s : fSets)
			if (s.name.compare(n, Qt::CaseInsensitive) == 0)
				return true;
		return false;
	};
	for (int k = 2; taken(name); k++)
		name = QString("%1 (%2)").arg(base).arg(k);
	set.name = name;
	fSets << set;
	SaveSets();
	emit setsChanged();
	return fSets.size() - 1;
}

void MouthView::RemoveSet(int32 i)
{
	if (i < kBuiltInSets || i >= fSets.size())
		return;
	fSets.removeAt(i);
	if (fMouthID >= fSets.size() || fMouthID == i)
		fMouthID = 0;
	else if (fMouthID > i)
		fMouthID--;
	// (a set left out because its folder was not found stays in the settings)
	SaveSets();
	emit setsChanged();
	update();
}

void MouthView::SaveSets()
{
	QSettings settings;
	// keep the sets whose folder is missing now
	QList<QPair<QString, QString>> kept;
	int n = settings.beginReadArray("mouthSets");
	for (int i = 0; i < n; i++)
	{
		settings.setArrayIndex(i);
		QString folder = settings.value("folder").toString();
		if (!QDir(folder).exists())
			kept << qMakePair(settings.value("name").toString(), folder);
	}
	settings.endArray();
	for (int32 i = kBuiltInSets; i < fSets.size(); i++)
		kept << qMakePair(fSets[i].name, fSets[i].folder);
	settings.beginWriteArray("mouthSets", kept.size());
	for (int i = 0; i < kept.size(); i++)
	{
		settings.setArrayIndex(i);
		settings.setValue("name", kept[i].first);
		settings.setValue("folder", kept[i].second);
	}
	settings.endArray();
}

void MouthView::WriteTemplate(const QString &folder)
{
	QDir().mkpath(folder);
	for (const QString &ph : LipsyncDoc::Phonemes)
	{
		QImage img(":/mouths/mouths/1_Mouth_1/" + ph + ".jpg");
		img.save(QDir(folder).filePath(ph + ".png"));
	}
	QFile f(QDir(folder).filePath(tr("README.txt")));
	if (f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
	{
		QTextStream out(&f);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
		out.setCodec("UTF-8");
#endif
		out.setGenerateByteOrderMark(true);
		out << tr("Papagayo mouth set\n"
				  "\n"
				  "Replace these 10 pictures with your own drawings, keeping their names\n"
				  "(PNG or JPG, all the same size, square if possible, e.g. 200 x 200 pixels;\n"
				  "a transparent background shows as white). Then rename this folder with the\n"
				  "name of your set, and choose it in View > Mouth Sets > Add a Mouth Set...\n"
				  "\n"
				  "AI    open: the A and short I sounds (cat, father, hut, hide, it)\n"
				  "E     open, the teeth showing: E and EE (bed, ate, eat, hurt)\n"
				  "O     round and open: O (ought, go, cow)\n"
				  "U     small and round: OO (hood, two)\n"
				  "WQ    the lips pushed forward: W (we, toy)\n"
				  "MBP   the lips closed: M, B, P\n"
				  "FV    the upper teeth on the lower lip: F, V\n"
				  "L     the tongue behind the upper teeth: L\n"
				  "etc   the other consonants: C, D, G, H, J, K, N, R, S, SH, T, TH, Y, Z\n"
				  "rest  the mouth at rest, between the phrases\n").replace("\n", "\r\n");
	}
}

void MouthView::SetDocument(LipsyncDoc *doc)
{
	fDoc = doc;
	update();
}

void MouthView::SetMouth(int32 id)
{
	fMouthID = PG_CLAMP(id, 0, fSets.size() - 1);
}

void MouthView::onMouthChanged(int id)
{
	SetMouth(id);
	update();
}

void MouthView::onFrameChanged(int frame)
{
	fFrame = frame;
	update();
}

void MouthView::paintEvent(QPaintEvent *event)
{
	PG_UNUSED(event);

	QString		phoneme;
	QPainter	dc(this);

	if (fDoc && fDoc->fCurrentVoice)
		phoneme = fDoc->fCurrentVoice->GetPhonemeAtFrame(fFrame);
	else
		phoneme = "etc";
	if (phoneme.isEmpty() && fDoc)
		phoneme = fDoc->GetVolumePhonemeAtFrame(fFrame);

	// white behind the picture (the drawings are black lines; a transparent picture shows on white)
	dc.fillRect(rect(), Qt::white);
	QImage img = fSets[fMouthID].images.value(phoneme);
	if (img.isNull())
		return;
	// the whole picture, as large as possible, centered, with its proportions
	QSize s = img.size().scaled(size(), Qt::KeepAspectRatio);
	QRect r(QPoint((width() - s.width()) / 2, (height() - s.height()) / 2), s);
	dc.setRenderHint(QPainter::SmoothPixmapTransform);
	dc.drawImage(r, img);
}
