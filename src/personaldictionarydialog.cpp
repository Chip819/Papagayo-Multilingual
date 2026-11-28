#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "lipsyncdoc.h"
#include "personaldictionarydialog.h"
#include "breakdowndialog.h"
#include <QGridLayout>
#include <QApplication>
#include <QAbstractItemDelegate>

enum { kColLanguage = 0, kColWord, kColMouths };

PersonalDictionaryDialog::PersonalDictionaryDialog(const QString &defaultLanguage, QWidget *parent) :
	QDialog(parent)
{
	fDefaultLanguage = defaultLanguage;
	setWindowTitle(tr("Personal Dictionary"));
	resize(640, 580);

	QVBoxLayout *layout = new QVBoxLayout(this);
	QLabel *help = new QLabel(tr("Your own pronunciations, used before the built-in breakdown in every project.\n"
								 "Mouths: %1").arg(PersonalDictionary::ValidMouths().join("  ")), this);
	help->setWordWrap(true);
	layout->addWidget(help);

	fFilter = new QLineEdit(this);
	fFilter->setPlaceholderText(tr("Search a word..."));
	fFilter->setClearButtonEnabled(true);
	layout->addWidget(fFilter);

	fTable = new QTableWidget(0, 3, this);
	fTable->setHorizontalHeaderLabels(QStringList() << tr("Language") << tr("Word") << tr("Mouths"));
	fTable->horizontalHeader()->setSectionResizeMode(kColMouths, QHeaderView::Stretch);
	fTable->verticalHeader()->setVisible(false);
	fTable->setSelectionBehavior(QAbstractItemView::SelectRows);
	layout->addWidget(fTable);

	// the same mouth buttons as in the word window: they go into the Mouths box of the
	// current word, at the text cursor
	QLabel *mouthHelp = new QLabel(tr("Click a mouth to put it in the Mouths box of the selected word, at the text cursor:"), this);
	mouthHelp->setWordWrap(true);
	layout->addWidget(mouthHelp);
	QGridLayout *mouthGrid = new QGridLayout;
	const QStringList mouths = PersonalDictionary::ValidMouths();
	for (int i = 0; i < mouths.size(); i++)
	{
		QPushButton *b = new QPushButton(mouths.at(i), this);
		b->setObjectName("mouth_" + mouths.at(i));
		b->setFocusPolicy(Qt::NoFocus); // the box being edited stays open
		QString mouth = mouths.at(i);
		connect(b, &QPushButton::clicked, this, [this, mouth]() { InsertMouth(mouth); });
		if (i < 8)
			mouthGrid->addWidget(b, i / 4, i % 4);
		else // etc, rest: centered on the last line, as in the word window
			mouthGrid->addWidget(b, 2, (i - 8) + 1);
	}
	layout->addLayout(mouthGrid);

	QHBoxLayout *rowButtons = new QHBoxLayout;
	QPushButton *addButton = new QPushButton(tr("Add Word"), this);
	QPushButton *removeButton = new QPushButton(tr("Remove"), this);
	addButton->setObjectName("addButton");
	removeButton->setObjectName("removeButton");
	rowButtons->addWidget(addButton);
	rowButtons->addWidget(removeButton);
	rowButtons->addStretch();
	layout->addLayout(rowButtons);

	fApply = new QCheckBox(tr("Apply the added or changed words to the open project"), this);
	fApply->setChecked(true);
	layout->addWidget(fApply);

	QLabel *where = new QLabel(tr("File: %1").arg(QDir::toNativeSeparators(PersonalDictionary::FilePath())), this);
	where->setTextInteractionFlags(Qt::TextSelectableByMouse);
	where->setStyleSheet("color: gray;");
	where->setWordWrap(true);
	layout->addWidget(where);

	QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	layout->addWidget(buttons);

	connect(addButton, SIGNAL(clicked()), this, SLOT(onAdd()));
	connect(removeButton, SIGNAL(clicked()), this, SLOT(onRemove()));
	connect(fFilter, SIGNAL(textChanged(QString)), this, SLOT(onFilter(QString)));
	connect(fTable, &QTableWidget::itemChanged, this, &PersonalDictionaryDialog::onItemChanged);
	connect(buttons, SIGNAL(accepted()), this, SLOT(accept()));
	connect(buttons, SIGNAL(rejected()), this, SLOT(reject()));

	fOriginal = PersonalDictionary::Entries();
	fFilling = true;
	for (int i = 0; i < fOriginal.size(); i++)
		AddRow(fOriginal.at(i));
	fFilling = false;
	// the language lists are widgets in the cells: the column is sized on the widest one
	// (resizeColumnToContents does not see them)
	QComboBox sample;
	for (const QString &code : LipsyncDoc::Languages())
		sample.addItem(LipsyncDoc::LanguageName(code), code);
	sample.setSizeAdjustPolicy(QComboBox::AdjustToContents);
	fTable->setColumnWidth(kColLanguage, qMax(fTable->horizontalHeader()->sectionSizeHint(kColLanguage), sample.sizeHint().width() + 12));
	fTable->setColumnWidth(kColWord, 160);
}

void PersonalDictionaryDialog::AddRow(const PersonalDictionary::Entry &entry)
{
	int row = fTable->rowCount();
	fTable->insertRow(row);
	QComboBox *language = new QComboBox(fTable);
	for (const QString &code : LipsyncDoc::Languages())
		language->addItem(LipsyncDoc::LanguageName(code), code);
	language->setCurrentIndex(qMax(0, language->findData(entry.language)));
	fTable->setCellWidget(row, kColLanguage, language);
	fTable->setItem(row, kColWord, new QTableWidgetItem(entry.word));
	fTable->setItem(row, kColMouths, new QTableWidgetItem(entry.mouths.join(' ')));
}

void PersonalDictionaryDialog::onAdd()
{
	PersonalDictionary::Entry e;
	e.language = fDefaultLanguage;
	fFilter->clear();
	AddRow(e);
	int row = fTable->rowCount() - 1;
	fTable->scrollToBottom();
	fTable->setCurrentCell(row, kColWord);
	fTable->editItem(fTable->item(row, kColWord));
}

void PersonalDictionaryDialog::onRemove()
{
	QList<int> rows;
	const QList<QTableWidgetItem *> selected = fTable->selectedItems();
	for (int i = 0; i < selected.size(); i++)
	{
		if (!rows.contains(selected.at(i)->row()))
			rows << selected.at(i)->row();
	}
	if (rows.isEmpty() && fTable->currentRow() >= 0)
		rows << fTable->currentRow();
	std::sort(rows.begin(), rows.end());
	for (int i = rows.size() - 1; i >= 0; i--)
		fTable->removeRow(rows.at(i));
}

void PersonalDictionaryDialog::onFilter(const QString &text)
{
	QString key = PersonalDictionary::Key(text);
	for (int row = 0; row < fTable->rowCount(); row++)
	{
		QTableWidgetItem *item = fTable->item(row, kColWord);
		bool show = key.isEmpty() || (item && PersonalDictionary::Key(item->text()).contains(key));
		fTable->setRowHidden(row, !show);
	}
}

// a mouth button: into the Mouths box of the current row, at the text cursor
void PersonalDictionaryDialog::InsertMouth(const QString &mouth)
{
	int row = fTable->currentRow();
	if (row < 0 || fTable->isRowHidden(row))
	{ // no word chosen: a new one
		onAdd();
		row = fTable->rowCount() - 1;
	}
	QTableWidgetItem *item = fTable->item(row, kColMouths);
	if (!item)
	{
		item = new QTableWidgetItem;
		fTable->setItem(row, kColMouths, item);
	}
	QLineEdit *editor = qobject_cast<QLineEdit *>(fTable->indexWidget(fTable->model()->index(row, kColMouths)));
	if (!editor)
	{ // open the Mouths box, the cursor at the end
		CloseOpenBox(); // the box being edited (the word) is kept and closed first
		item = fTable->item(row, kColMouths); // (its mouths may just have been proposed)
		fTable->setCurrentCell(row, kColMouths);
		fTable->editItem(item);
		editor = qobject_cast<QLineEdit *>(fTable->indexWidget(fTable->model()->index(row, kColMouths)));
		if (editor)
		{
			editor->deselect();
			editor->end(false);
		}
	}
	if (editor)
		BreakdownDialog::InsertMouth(editor, mouth);
	else
		item->setText((item->text().trimmed() + " " + mouth).trimmed());
}

// a word typed in a new row: its mouths are proposed, as in the word window
void PersonalDictionaryDialog::onItemChanged(QTableWidgetItem *item)
{
	if (fFilling || !item || item->column() != kColWord)
		return;
	int row = item->row();
	QTableWidgetItem *mouths = fTable->item(row, kColMouths);
	if (mouths && !mouths->text().trimmed().isEmpty())
		return; // mouths already there: left as they are
	QString word = item->text().trimmed();
	if (word.isEmpty() || word.contains(' '))
		return;
	QComboBox *language = qobject_cast<QComboBox *>(fTable->cellWidget(row, kColLanguage));
	QString code = language ? language->currentData().toString() : fDefaultLanguage;
	LipsyncDoc::LoadDictionaries();
	QStringList proposed = LipsyncPhrase::AutoMouths(word, QString(), code);
	fFilling = true;
	if (!mouths)
		fTable->setItem(row, kColMouths, new QTableWidgetItem(proposed.join(' ')));
	else
		mouths->setText(proposed.join(' '));
	fFilling = false;
	// the Mouths box may already be open (Tab from the word): it shows them too
	if (QLineEdit *editor = qobject_cast<QLineEdit *>(fTable->indexWidget(fTable->model()->index(row, kColMouths))))
	{
		if (editor->text().trimmed().isEmpty())
		{
			editor->setText(proposed.join(' '));
			editor->end(false);
		}
	}
}

bool PersonalDictionaryDialog::ApplyToProject() const
{
	return fApply->isChecked();
}

PersonalDictionaryDialog::~PersonalDictionaryDialog()
{
	// the list is destroyed after this part of the window: a box still being edited must
	// not call back into it while it is going away
	disconnect(fTable, nullptr, this, nullptr);
}

// a box of the list still open (being typed in): its text is kept and the box closed
void PersonalDictionaryDialog::CloseOpenBox()
{
	QWidget *editor = fTable->indexWidget(fTable->currentIndex()); // (the box being typed in, if any)
	if (editor && editor->isVisible())
	{
		QMetaObject::invokeMethod(fTable, "commitData", Qt::DirectConnection, Q_ARG(QWidget *, editor));
		QMetaObject::invokeMethod(fTable, "closeEditor", Qt::DirectConnection, Q_ARG(QWidget *, editor),
								  Q_ARG(QAbstractItemDelegate::EndEditHint, QAbstractItemDelegate::NoHint));
	}
}

void PersonalDictionaryDialog::reject()
{
	CloseOpenBox();
	QDialog::reject();
}

void PersonalDictionaryDialog::accept()
{
	CloseOpenBox(); // what was just typed or added with the mouth buttons counts
	QList<PersonalDictionary::Entry> entries;
	for (int row = 0; row < fTable->rowCount(); row++)
	{
		QComboBox *language = qobject_cast<QComboBox *>(fTable->cellWidget(row, kColLanguage));
		QString word = fTable->item(row, kColWord) ? fTable->item(row, kColWord)->text().trimmed() : QString();
		QString mouthText = fTable->item(row, kColMouths) ? fTable->item(row, kColMouths)->text() : QString();
		if (word.isEmpty() && mouthText.trimmed().isEmpty())
			continue; // empty row: ignored

		PersonalDictionary::Entry e;
		e.language = language ? language->currentData().toString() : fDefaultLanguage;
		e.word = PersonalDictionary::Key(word);
		QStringList wrong;
		const QStringList parts = mouthText.split(' ', Qt::SkipEmptyParts);
		for (int i = 0; i < parts.size(); i++)
		{
			QString mouth = PersonalDictionary::NormalizeMouth(parts.at(i));
			if (mouth.isEmpty())
				wrong << parts.at(i);
			else
				e.mouths << mouth;
		}
		if (e.word.isEmpty() || e.mouths.isEmpty() || !wrong.isEmpty())
		{ // show the faulty row and stay in the dialog
			fFilter->clear();
			fTable->setCurrentCell(row, e.word.isEmpty() ? kColWord : kColMouths);
			QString problem = e.word.isEmpty() ? tr("The word is missing.")
							: e.mouths.isEmpty() ? tr("\"%1\" has no mouths.").arg(e.word)
							: tr("\"%1\": unknown mouth %2").arg(e.word, wrong.join(", "));
			QMessageBox::warning(this, tr("Personal Dictionary"),
								 problem + "\n" + tr("Mouths: %1").arg(PersonalDictionary::ValidMouths().join(" ")));
			return;
		}
		entries << e;
	}

	if (!PersonalDictionary::ReplaceAll(entries))
	{
		QMessageBox::warning(this, tr("Personal Dictionary"), tr("Could not save the personal dictionary:\n%1")
							 .arg(QDir::toNativeSeparators(PersonalDictionary::FilePath())));
		return;
	}

	// what is new or different (to apply it to the open project)
	fChanged.clear();
	for (int i = 0; i < entries.size(); i++)
	{
		bool same = false;
		for (int k = 0; k < fOriginal.size() && !same; k++)
		{
			same = fOriginal.at(k).language == entries.at(i).language &&
				   PersonalDictionary::Key(fOriginal.at(k).word) == entries.at(i).word &&
				   fOriginal.at(k).mouths == entries.at(i).mouths;
		}
		if (!same)
			fChanged << entries.at(i);
	}
	QDialog::accept();
}
