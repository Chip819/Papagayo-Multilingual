#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include "lipsyncdoc.h"

class QListWidgetItem;
class QUndoStack;
class QComboBox;
class QAction;
class QMenu;

class MiniTimeline;

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
	Q_OBJECT

public:
	explicit MainWindow(QWidget *parent = 0);
	~MainWindow();

public:
	void OpenFile(QString filePath);
	bool IsOKToCloseDocument();
	void RestoreSettings();
	void SaveSettings();

	// undo/redo support
	void ApplyState(const QString &state);
	QUndoStack *UndoStack() { return fUndoStack; }
	LipsyncDoc *Document() { return fDoc; }

protected:
	void closeEvent(QCloseEvent *event);
	void dragEnterEvent(QDragEnterEvent *event);
	void dropEvent(QDropEvent *event);

public slots:
	void updateActions();

private slots:
	void onHelpAboutPapagayo();
	void onFileOpen();
	void onFileSave();
	void onFileSaveAs();
	void onPlay();
	void onStop();
	void onFpsEdited();
	void onNewVoice();
	void onDeleteVoice();
	void onVoiceSelected(QListWidgetItem *item);
	void onVoiceItemChanged(QListWidgetItem *item);
	void onVoiceNameChanged();
	void onVoiceTextChanged();
	void onBreakdown();
	void onExport();
	void onDocumentEdited(const QString &before, const QString &actionName);
	void UpdateDirtyState();
	void onEditCut();
	void onEditCopy();
	void onEditPaste();
	void onLanguageChanged(int index);
	void onSpeedChanged(int index);
	void onPersonalDictionary();
	void onFileClose();
	void onRecentMenu();
	void onOpenRecent();
	void onClearRecent();
	void onPlayRegionChanged();
	void onOpenProjectFolder();
	void onPlayStateChanged();
	void onAutoSave();

private:
	MiniTimeline	*fMiniTimeline; // overview of the whole song
	// texts set by the code, translated again when the interface language changes
	QAction *fUndoAction, *fRedoAction, *fAskMoveAction, *fDictionaryAction, *fAutoLanguageAction;
	QMenu *fPlayMenu, *fViewMenu, *fInterfaceMenu;
	QList<QAction *> fLanguageActions;
	class HelpWindow *fHelpWindow;
	QAction *fActTutorial;
public:
	HelpWindow *Help() const { return fHelpWindow; } // (for the tests)
private:
	void RetranslateTexts();
	void RetranslateUndo();
protected:
	void changeEvent(QEvent *event);
private:
	QAction			*fActOpenFolder;
	QAction			*fActAutoSave;
	class QTimer	*fAutoSaveTimer;
public:
	static const int AutoSaveIntervalMs = 5 * 60 * 1000;
	static bool AutoSaveEnabled();
	QTimer *AutoSaveTimer() const { return fAutoSaveTimer; } // (for the tests)
private:
	void RebuildVoiceList();
	void DoBreakdown(bool keepExistingTiming);
	void PushUndo(const QString &before, const QString &actionName, int mergeId = -1);
	void SetDocumentTitle();
	void AddRecentFile(const QString &path);
	int LocateMissingAudio(LipsyncDoc *doc);
	int AskNewProjectFps(const QString &audioName);
	void SaveAsDialog(const QString &title);
	void CloseDocument();
	void ShowCurrentVoiceLanguage();

	LipsyncDoc			*fDoc;
	bool				fEnableAutoBreakdown;
	bool				fRebuildingList;
	int					fDefaultFps;
	QString				fDefaultLanguage;
	QUndoStack			*fUndoStack;
	bool				fApplyingUndo;
	bool				fInFpsEdit;
	bool				fPlayRegionDirty;	// In/Out moved since the last save
	bool				fAudioRelinked;		// audio file located again since the last save
	QAction				*fActStart, *fActPause, *fActEnd, *fActLoop, *fActToggle, *fActFit, *fActZoomSel, *fActClearRegion, *fActGoIn, *fActGoOut, *fActClose;
	QMenu				*fRecentMenu;
	QComboBox			*fSpeedChoice;

	Ui::MainWindow *ui;
};

#endif // MAINWINDOW_H
