#ifndef BREAKDOWNDIALOG_H
#define BREAKDOWNDIALOG_H

#include <QDialog>

namespace Ui {
class BreakdownDialog;
}

class LipsyncWord;
class QCheckBox;

class BreakdownDialog : public QDialog
{
	Q_OBJECT

public:
	explicit BreakdownDialog(LipsyncWord *word, const QString &language = "EN", QWidget *parent = 0,
							 const QString &nextWord = QString());
	~BreakdownDialog();

	QString PhonemeString();
	bool Remember() const; // "remember in my personal dictionary" is checked
	QString WordText() const; // the word, possibly corrected by the user

	// puts a mouth name into a list of mouths at the text cursor (or in place of the
	// selected text), with the spaces around it; never in the middle of a mouth name
	static void InsertMouth(class QLineEdit *edit, const QString &mouth);

public slots:
	void accept();

private slots:
	void on_aiBut();
	void on_oBut();
	void on_eBut();
	void on_uBut();
	void on_lBut();
	void on_wqBut();
	void on_mbpBut();
	void on_fvBut();
	void on_etcBut();
	void on_restBut();
	void onWordEdited(const QString &text);

private:
	void AddPhoneme(QString phoneme);

	Ui::BreakdownDialog *ui;

	LipsyncWord		*fWord;
	QCheckBox		*fRemember;
	class QLineEdit	*fWordEdit;
	QString			fLanguage, fNextWord;
};

#endif // BREAKDOWNDIALOG_H
