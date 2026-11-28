#include <QCheckBox>
#include <QMessageBox>
#include <QLineEdit>
#include <QLabel>
#include <QHBoxLayout>
#include <QPushButton>
#include <QDialogButtonBox>

#include "breakdowndialog.h"
#include "ui_breakdowndialog.h"
#include "lipsyncdoc.h"
#include "personaldictionary.h"

BreakdownDialog::BreakdownDialog(LipsyncWord *word, const QString &language, QWidget *parent, const QString &nextWord) :
	QDialog(parent),
	ui(new Ui::BreakdownDialog)
{
	fWord = word;
	fLanguage = language;
	fNextWord = nextWord;

	ui->setupUi(this);
	// the word itself can be corrected here: its mouths are worked out again
	// while typing (and the spoken text is changed too)
	ui->wordLabel->setText(tr("Word:"));
	fWordEdit = new QLineEdit(fWord->fText, this);
	fWordEdit->setObjectName("wordEdit");
	fWordEdit->setToolTip(tr("Correct the word: its mouths are worked out again (the spoken text is changed too)"));
	QHBoxLayout *wordRow = new QHBoxLayout;
	int labelIndex = ui->verticalLayout->indexOf(ui->wordLabel);
	ui->verticalLayout->removeWidget(ui->wordLabel);
	wordRow->addWidget(ui->wordLabel);
	wordRow->addWidget(fWordEdit, 1);
	ui->verticalLayout->insertLayout(labelIndex, wordRow);
	connect(fWordEdit, SIGNAL(textEdited(QString)), this, SLOT(onWordEdited(QString)));

	// remember this pronunciation for all projects (personal dictionary)
	QString languageName = LipsyncDoc::LanguageName(language);
	fRemember = new QCheckBox(tr("Remember in my personal dictionary (%1), and apply to every \"%2\" in this project")
							  .arg(languageName, PersonalDictionary::Key(fWord->fText)), this);
	QStringList known;
	fRemember->setChecked(PersonalDictionary::Lookup(language, fWord->fText, known)); // already in it: keep it up to date
	ui->verticalLayout->insertWidget(ui->verticalLayout->indexOf(ui->buttonBox), fRemember);

	// the mouth buttons do not take the focus: the text cursor stays where it is in the mouth field
	for (QPushButton *b : { ui->aiBut, ui->oBut, ui->eBut, ui->uBut, ui->lBut, ui->wqBut, ui->mbpBut, ui->fvBut, ui->etcBut, ui->restBut })
		b->setFocusPolicy(Qt::NoFocus);
	connect(ui->aiBut, SIGNAL(clicked()), this, SLOT(on_aiBut()));
	connect(ui->oBut, SIGNAL(clicked()), this, SLOT(on_oBut()));
	connect(ui->eBut, SIGNAL(clicked()), this, SLOT(on_eBut()));
	connect(ui->uBut, SIGNAL(clicked()), this, SLOT(on_uBut()));
	connect(ui->lBut, SIGNAL(clicked()), this, SLOT(on_lBut()));
	connect(ui->wqBut, SIGNAL(clicked()), this, SLOT(on_wqBut()));
	connect(ui->mbpBut, SIGNAL(clicked()), this, SLOT(on_mbpBut()));
	connect(ui->fvBut, SIGNAL(clicked()), this, SLOT(on_fvBut()));
	connect(ui->etcBut, SIGNAL(clicked()), this, SLOT(on_etcBut()));
	connect(ui->restBut, SIGNAL(clicked()), this, SLOT(on_restBut()));

	QString str;
	for (int i = 0; i < fWord->fPhonemes.size(); i++)
	{
		str += " ";
		str += fWord->fPhonemes[i]->fText;
	}
	ui->breakdownEdit->setText(str.trimmed());
}

BreakdownDialog::~BreakdownDialog()
{
	delete ui;
}

QString BreakdownDialog::PhonemeString()
{
	return ui->breakdownEdit->text().trimmed();
}

QString BreakdownDialog::WordText() const
{
	return fWordEdit->text().trimmed();
}

void BreakdownDialog::onWordEdited(const QString &text)
{
	QString word = text.trimmed();
	bool hasLetter = false;
	for (int i = 0; i < word.length() && !hasLetter; i++)
		hasLetter = word.at(i).isLetterOrNumber();
	if (!hasLetter)
		ui->breakdownEdit->clear(); // word erased: no mouths left over from the old one
	else if (!word.contains(' '))
		ui->breakdownEdit->setText(LipsyncPhrase::AutoMouths(word, fNextWord, fLanguage).join(' '));
	// nothing to confirm or to remember without a word
	if (QPushButton *ok = ui->buttonBox->button(QDialogButtonBox::Ok))
		ok->setEnabled(hasLetter);
	fRemember->setEnabled(hasLetter);
	fRemember->setText(tr("Remember in my personal dictionary (%1), and apply to every \"%2\" in this project")
					   .arg(LipsyncDoc::LanguageName(fLanguage), PersonalDictionary::Key(word)));
}

bool BreakdownDialog::Remember() const
{
	return fRemember->isChecked();
}

void BreakdownDialog::accept()
{
	QString word = WordText();
	bool hasLetter = false;
	for (int i = 0; i < word.length() && !hasLetter; i++)
		hasLetter = word.at(i).isLetterOrNumber();
	if (!hasLetter || word.contains(' '))
	{
		QMessageBox::warning(this, tr("Papagayo"), word.contains(' ')
							 ? tr("Only one word here: to add or split words, change the spoken text.")
							 : tr("Enter a word."));
		fWordEdit->setFocus();
		return;
	}
	if (fRemember->isChecked())
	{ // only real mouth names go into the dictionary
		QStringList mouths = PhonemeString().split(' ', Qt::SkipEmptyParts);
		QStringList wrong;
		for (int i = 0; i < mouths.size(); i++)
		{
			if (PersonalDictionary::NormalizeMouth(mouths.at(i)).isEmpty())
				wrong << mouths.at(i);
		}
		if (mouths.isEmpty() || !wrong.isEmpty())
		{
			QMessageBox::warning(this, tr("Papagayo"),
								 (mouths.isEmpty() ? tr("Enter at least one mouth.") : tr("Unknown mouth: %1").arg(wrong.join(", "))) +
								 "\n" + tr("Mouths: %1").arg(PersonalDictionary::ValidMouths().join(" ")));
			return;
		}
	}
	QDialog::accept();
}

void BreakdownDialog::on_aiBut()
{
	AddPhoneme("AI");
}

void BreakdownDialog::on_oBut()
{
	AddPhoneme("O");
}

void BreakdownDialog::on_eBut()
{
	AddPhoneme("E");
}

void BreakdownDialog::on_uBut()
{
	AddPhoneme("U");
}

void BreakdownDialog::on_lBut()
{
	AddPhoneme("L");
}

void BreakdownDialog::on_wqBut()
{
	AddPhoneme("WQ");
}

void BreakdownDialog::on_mbpBut()
{
	AddPhoneme("MBP");
}

void BreakdownDialog::on_fvBut()
{
	AddPhoneme("FV");
}

void BreakdownDialog::on_etcBut()
{
	AddPhoneme("etc");
}

void BreakdownDialog::on_restBut()
{
	AddPhoneme("rest");
}

void BreakdownDialog::AddPhoneme(QString phoneme)
{
	InsertMouth(ui->breakdownEdit, phoneme);
}

void BreakdownDialog::InsertMouth(QLineEdit *edit, const QString &mouth)
{
	if (!edit)
		return;
	QString text = edit->text();
	int pos = edit->cursorPosition();
	if (edit->hasSelectedText() && edit->selectedText().trimmed() == text.trimmed())
		pos = text.length(); // all selected (a box just opened): added at the end, nothing lost
	else if (edit->hasSelectedText())
	{ // a part is selected: it is replaced
		pos = edit->selectionStart();
		text.remove(pos, edit->selectedText().length());
	}
	pos = qBound(0, pos, (int)text.length());
	// inside a mouth name: after it
	while (pos > 0 && pos < text.length() && !text.at(pos - 1).isSpace() && !text.at(pos).isSpace())
		pos++;
	QString left = text.left(pos), right = text.mid(pos);
	while (left.endsWith(' '))
		left.chop(1);
	while (right.startsWith(' '))
		right.remove(0, 1);
	QString result = left;
	if (!result.isEmpty())
		result += ' ';
	result += mouth;
	int cursor = result.length();
	if (!right.isEmpty())
		result += ' ' + right;
	edit->setText(result);
	edit->setCursorPosition(cursor); // the next mouth goes after this one
	edit->setFocus();
}
