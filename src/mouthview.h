#ifndef MOUTHVIEW_H
#define MOUTHVIEW_H

#include <QImage>
#include <QWidget>

#include "lipsyncdoc.h"

// The mouth for the frame of the cursor (a preview: the export holds only the names
// of the mouth shapes). Four sets are built in; the user can add his own: a folder
// with one picture per mouth shape (AI, E, O, U, L, WQ, MBP, FV, etc, rest).
class MouthView : public QWidget
{
	Q_OBJECT
public:
	struct MouthSet
	{
		QString					name;
		QString					folder;		// "" for a built-in set
		QHash<QString, QImage>	images;		// mouth shape -> picture
	};

	explicit MouthView(QWidget *parent = 0);
	~MouthView();

	void SetDocument(LipsyncDoc *doc);
	void SetMouth(int32 id);
	int32 Mouth() const { return fMouthID; }

	int32 SetCount() const { return fSets.size(); }
	const MouthSet &Set(int32 i) const { return fSets[i]; }
	static const int32 kBuiltInSets = 4;

	// the pictures of a folder: missing gets the mouth shapes without a picture
	static bool LoadFolder(const QString &folder, QHash<QString, QImage> &images, QStringList *missing);
	static QStringList ImageSuffixes();		// png, jpg...
	int32 AddSet(const QString &folder);		// index of the set, -1 if pictures are missing
	void RemoveSet(int32 i);					// (a set added by the user)
	static void WriteTemplate(const QString &folder);	// the pictures of "Mouth 1" and a guide

signals:
	void setsChanged();

public slots:
	void onMouthChanged(int id);
	void onFrameChanged(int frame);

protected:
	void paintEvent(QPaintEvent *event);

private:
	void SaveSets();

	LipsyncDoc					*fDoc;
	int32						fMouthID;
	int32						fFrame;
	QList<MouthSet>				fSets;
};

#endif // MOUTHVIEW_H
