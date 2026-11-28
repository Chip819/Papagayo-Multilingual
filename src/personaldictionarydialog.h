#ifndef PERSONALDICTIONARYDIALOG_H
#define PERSONALDICTIONARYDIALOG_H

#include <QDialog>
#include <QList>

#include "personaldictionary.h"

class QTableWidget;
class QLineEdit;
class QCheckBox;

// Edit the personal dictionary: one row per word (language, word, mouths).
class PersonalDictionaryDialog : public QDialog
{
	Q_OBJECT
public:
	explicit PersonalDictionaryDialog(const QString &defaultLanguage, QWidget *parent = 0);
	~PersonalDictionaryDialog();

	// the entries added or changed (to apply them to the open project)
	QList<PersonalDictionary::Entry> ChangedEntries() const { return fChanged; }
	bool ApplyToProject() const;

public slots:
	void accept();
	void reject();

private slots:
	void onAdd();
	void onRemove();
	void onFilter(const QString &text);
	void onItemChanged(class QTableWidgetItem *item);

private:
	void AddRow(const PersonalDictionary::Entry &entry);
	void InsertMouth(const QString &mouth);
	void CloseOpenBox();

	QTableWidget	*fTable;
	QLineEdit		*fFilter;
	QCheckBox		*fApply;
	QString			fDefaultLanguage;
	bool			fFilling = false;	// rows being filled by the program
	QList<PersonalDictionary::Entry> fOriginal, fChanged;
};

#endif // PERSONALDICTIONARYDIALOG_H
