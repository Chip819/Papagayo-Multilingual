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
	void OfferLastProject();		// at startup: "Open the last project?"
	QString LastProject() const;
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
	void onCloneVoice();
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
	void onAutoSync();
	void SyncPhrase(LipsyncPhrase *phrase);
	void onFileNewProject();
	void onFileClose();
	void onRecentMenu();
	void onOpenRecent();
	void onClearRecent();
	void onPlayRegionChanged();
	void onOpenProjectFolder();
	void onPlayStateChanged();
	void onAutoSave();

private:
	MiniTimeline	*fMiniTimeline = nullptr; // overview of the whole song
	// texts set by the code, translated again when the interface language changes
	QAction *fUndoAction, *fRedoAction, *fAskMoveAction, *fDictionaryAction, *fAutoLanguageAction;
	QAction *fActAutoSync;			// automatic synchronization with the sound (Vosk)
	QAction *fActAskAutoSync, *fActIsolateVoice, *fActLockSelection, *fActUnlockSelection, *fActUnlockAll, *fActSpeed[4], *fActRulerTime, *fActNewProject;
	class QPushButton *fAutoSyncButton = nullptr;
	QMenu *fPlayMenu, *fViewMenu, *fInterfaceMenu;
	QList<QAction *> fLanguageActions;
	QAction *fActTutorial;
	QAction *fActStep[4];	// previous / next frame, back / forward one second
	QMenu *fThemeMenu;
	QMenu *fMouthSetsMenu = nullptr;
	class QSplitter *fMainSplitter = nullptr;
	class UpdateCheck *fUpdateCheck = nullptr;
	QAction *fActCheckUpdates = nullptr;
	QAction *fActMagnet = nullptr;
	QAction *fActUpdatesAtStart = nullptr;
	bool fPushingText = false;	// a typing step is being pushed
	bool fTextBreak = true;		// the next typing starts a new undo step (after an undo, a redo, another edit)
	LipsyncPhrase *fSyncOnly = nullptr; // Synchronize This Phrase: the only phrase placed again
	class QSplitter *fBottomSplitter = nullptr;
	QAction *fActResetLayout = nullptr;
	class QGroupBox *fMouthGroup = nullptr;
	class QLabel *fMouthSetLabel = nullptr;
	class MouthDock *fMouthDock = nullptr;
	QAction *fActOfferLast = nullptr;
	QAction *fActAddMouthSet = nullptr;
	QAction *fActRemoveMouthSet = nullptr;
	QAction *fActMouthTemplate = nullptr;
	QAction *fThemeActions[3];
	bool fStylesDark = false;
private:
	void RetranslateTexts();
	void ApplyThemeStyles();
	void SetupLayout();
	void ResetLayout();
	void UpdateMouthMinimum();
	void RebuildMouthList();
	void SelectMouthSet(int i);
	void UpdateMouthSetActions();
	void onAddMouthSet();
	void onMouthSetTemplate();
	void RetranslateUndo();
	QStringList SpokenLines(const QString &text) const;
	QList<int> MatchLines(const QStringList &lines) const;
	QStringList LockedPhrasesLost(const QString &newText) const;
	QString NoRoomFor(const QString &newText) const;
	int AudioFrames() const;
	void RefuseTextEdit(const QString &message, const QString &line);
	void UpdateLockedHighlight();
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
	void AskOpenLyrics();
	void OpenLyricsFile();
	void AskNewVoiceText();
	void ShowCurrentVoice();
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
