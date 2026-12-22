#include <QtWidgets>

#include "mainwindow.h"
#include "updatecheck.h"
#include <QUndoStack>
#include <QKeyEvent>
#include <QTextEdit>
#include <QTextBlock>
#include <QStatusBar>
#include <QToolTip>
#include "minitimeline.h"
#include "uilanguage.h"
#include "helpwindow.h"
#include <QActionGroup>
#include <QDesktopServices>
#include <QScrollBar>
#include <QTextCursor>
#include <QProcess>
#include <QUrl>
#include "ui_mainwindow.h"
#include "personaldictionarydialog.h"
#include "autosync.h"
#include "voiceisolator.h"
#include <QCheckBox>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QImage>
#include <QIcon>
#include <QSplitter>
#include <QLabel>
#include <QGroupBox>
#include "theme.h"
#include "mouthdock.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Undo/redo: each step stores the document state before and after the change
// (see LipsyncDoc::SaveState). Consecutive edits of the same kind (typing in the
// text box, renaming a voice, typing a frame rate) are merged into one step.

enum
{
	kMergeText = 1000,	// + voice index
	kMergeName = 2000,	// + voice index
	kMergeTextNew = 100000	// + 100 * serial + voice index: typing after a phrase was added or deleted
};

// the version number, given by Papagayo.pro (PAPAGAYO_VERSION)
#define PG_STRINGIFY2(x) #x
#define PG_STRINGIFY(x) PG_STRINGIFY2(x)
static QString PapagayoVersion()
{
#ifdef PAPAGAYO_VERSION_NUMBER
	return QString(PG_STRINGIFY(PAPAGAYO_VERSION_NUMBER));
#else
	return QString("3.1");
#endif
}

class DocStateCommand : public QUndoCommand
{
public:
	DocStateCommand(MainWindow *window, const QString &before, const QString &after, const QString &text, int mergeId)
		: QUndoCommand(text), fWindow(window), fBefore(before), fAfter(after), fMergeId(mergeId), fFirstRedo(true)
	{
	}

	void undo() override
	{
		fWindow->ApplyState(fBefore);
	}

	void redo() override
	{
		if (fFirstRedo)
		{ // the change has already been made when the command is pushed
			fFirstRedo = false;
			return;
		}
		fWindow->ApplyState(fAfter);
	}

	int id() const override
	{
		return fMergeId;
	}

	bool mergeWith(const QUndoCommand *other) override
	{
		const DocStateCommand *cmd = static_cast<const DocStateCommand *>(other);
		fAfter = cmd->fAfter;
		if (fAfter == fBefore)
			setObsolete(true); // e.g. a letter typed then erased: nothing left to undo
		return true;
	}

private:
	MainWindow	*fWindow;
	QString		fBefore, fAfter;
	int			fMergeId;
	bool		fFirstRedo;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// Ctrl+Z / Ctrl+Y in the spoken text use the undo of the project, not the text box's own:
// the text box would only bring the text back, and the phrase would then be broken down
// again as a new one (its timing, words and mouths lost).
class ProjectUndoKeys : public QObject
{
public:
	ProjectUndoKeys(QUndoStack *stack, QObject *parent) : QObject(parent), fStack(stack) {}
protected:
	bool eventFilter(QObject *watched, QEvent *event) override
	{
		if (event->type() == QEvent::ShortcutOverride || event->type() == QEvent::KeyPress)
		{
			QKeyEvent *key = static_cast<QKeyEvent *>(event);
			bool undo = key->matches(QKeySequence::Undo);
			bool redo = key->matches(QKeySequence::Redo) || (key->key() == Qt::Key_Y && key->modifiers() == Qt::ControlModifier);
			if (undo || redo)
			{
				if (event->type() == QEvent::KeyPress)
				{
					if (undo)
						fStack->undo();
					else
						fStack->redo();
				}
				event->accept();
				return true;
			}
		}
		return QObject::eventFilter(watched, event);
	}
private:
	QUndoStack *fStack;
};

MainWindow::MainWindow(QWidget *parent) :
	QMainWindow(parent),
	ui(new Ui::MainWindow)
{
	fDoc = NULL;
	fEnableAutoBreakdown = true;
	fRebuildingList = false;
	fDefaultFps = 24;
	fDefaultLanguage = "EN";
	fApplyingUndo = false;
	fInFpsEdit = false;
	fPlayRegionDirty = false;
	fAudioRelinked = false;

	ui->setupUi(this);

	// Edit menu: real Undo/Redo actions (their text and enabled state follow the
	// history), and Cut/Copy/Paste that act on the text field being edited
	fUndoStack = new QUndoStack(this);
	ui->voiceText->setUndoRedoEnabled(false); // (see ProjectUndoKeys)
	ui->voiceText->installEventFilter(new ProjectUndoKeys(fUndoStack, this));
	connect(fUndoStack, &QUndoStack::indexChanged, this, [this] {
		if (!fPushingText)
			fTextBreak = true; // an undo, a redo or another change: typing will start a new step
	});
	fUndoStack->setUndoLimit(200);
	QAction *undoAction = new QAction(this);
	fUndoAction = undoAction;
	connect(undoAction, SIGNAL(triggered()), fUndoStack, SLOT(undo()));
	connect(fUndoStack, SIGNAL(canUndoChanged(bool)), undoAction, SLOT(setEnabled(bool)));
	connect(fUndoStack, &QUndoStack::undoTextChanged, this, [this](const QString &) { RetranslateUndo(); });
	undoAction->setEnabled(false);
	undoAction->setShortcuts(QKeySequence::Undo);
	QAction *redoAction = new QAction(this);
	fRedoAction = redoAction;
	connect(redoAction, SIGNAL(triggered()), fUndoStack, SLOT(redo()));
	connect(fUndoStack, SIGNAL(canRedoChanged(bool)), redoAction, SLOT(setEnabled(bool)));
	connect(fUndoStack, &QUndoStack::redoTextChanged, this, [this](const QString &) { RetranslateUndo(); });
	redoAction->setEnabled(false);
	// Ctrl+Y and Ctrl+Shift+Z on every platform (Qt's default differs between systems)
	redoAction->setShortcuts(QList<QKeySequence>() << QKeySequence(Qt::CTRL | Qt::Key_Y)
							 << QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Z));
	ui->menuEdit->insertAction(ui->actionUndo, undoAction);
	ui->menuEdit->insertAction(ui->actionUndo, redoAction);
	ui->menuEdit->insertSeparator(ui->actionUndo);
	ui->menuEdit->removeAction(ui->actionUndo);
	ui->actionUndo->setShortcut(QKeySequence()); // replaced by undoAction
	connect(fUndoStack, SIGNAL(cleanChanged(bool)), this, SLOT(UpdateDirtyState()));
	connect(ui->actionCut, SIGNAL(triggered()), this, SLOT(onEditCut()));
	connect(ui->actionCopy, SIGNAL(triggered()), this, SLOT(onEditCopy()));
	connect(ui->actionPaste, SIGNAL(triggered()), this, SLOT(onEditPaste()));
	ui->menuEdit->addSeparator();
	QAction *askMoveAction = ui->menuEdit->addAction(tr("Ask Before Moving a Phrase"));
	fAskMoveAction = askMoveAction;
	askMoveAction->setObjectName("actionAskMovePhrase");
	askMoveAction->setCheckable(true);
	askMoveAction->setChecked(WaveformView::AskBeforeMovingPhrase());
	connect(askMoveAction, &QAction::toggled, [](bool on) { WaveformView::SetAskBeforeMovingPhrase(on); });
	connect(ui->menuEdit, &QMenu::aboutToShow, [askMoveAction]() { // "Don't ask again" may have changed it
		askMoveAction->setChecked(WaveformView::AskBeforeMovingPhrase());
	});
	QAction *dictionaryAction = ui->menuEdit->addAction(tr("Personal Dictionary..."));
	fDictionaryAction = dictionaryAction;
	dictionaryAction->setObjectName("actionPersonalDictionary");
	connect(dictionaryAction, SIGNAL(triggered()), this, SLOT(onPersonalDictionary()));

	// automatic synchronization: the words are placed where they are heard (Vosk)
	fActAutoSync = new QAction(tr("Synchronize With the Sound..."), this);
	fActAutoSync->setObjectName("actionAutoSync");
	connect(fActAutoSync, SIGNAL(triggered()), this, SLOT(onAutoSync()));
	ui->menuEdit->insertAction(dictionaryAction, fActAutoSync);
	fActAskAutoSync = new QAction(tr("Ask Before Synchronizing"), this);
	fActAskAutoSync->setObjectName("actionAskAutoSync");
	fActAskAutoSync->setCheckable(true);
	fActAskAutoSync->setChecked(QSettings().value("askBeforeAutoSync", true).toBool());
	connect(fActAskAutoSync, &QAction::toggled, this, [](bool on) { QSettings().setValue("askBeforeAutoSync", on); });
	connect(ui->menuEdit, &QMenu::aboutToShow, this, [this]() { // "Don't ask again" may have changed it
		fActAskAutoSync->setChecked(QSettings().value("askBeforeAutoSync", true).toBool());
	});
	ui->menuEdit->insertAction(dictionaryAction, fActAskAutoSync);
	connect(ui->cloneVoiceButton, &QPushButton::clicked, this, &MainWindow::onCloneVoice);
	fActIsolateVoice = new QAction(tr("Isolate the Voice Before Synchronizing"), this);
	fActIsolateVoice->setObjectName("actionIsolateVoice");
	fActIsolateVoice->setCheckable(true);
	fActIsolateVoice->setChecked(QSettings().value("isolateVoice", false).toBool());
	fActIsolateVoice->setStatusTip(tr("Songs with music: the voice is isolated first, so the words are heard better "
									  "(it takes a while, only the first time for a song; on the graphics card if possible)."));
	connect(fActIsolateVoice, &QAction::toggled, this, [](bool on) { QSettings().setValue("isolateVoice", on); });
	connect(ui->menuEdit, &QMenu::aboutToShow, this, [this]() { // (the warning may have changed it)
		fActIsolateVoice->setChecked(QSettings().value("isolateVoice", false).toBool());
	});
	ui->menuEdit->insertAction(dictionaryAction, fActIsolateVoice);
	// padlocks: the phrases already checked after the synchronization cannot move by mistake
	fActLockSelection = new QAction(tr("Lock the Phrases of the Selection"), this);
	fActLockSelection->setObjectName("actionLockSelection");
	fActLockSelection->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_L));
	connect(fActLockSelection, &QAction::triggered, ui->waveformView, &WaveformView::LockSelection);
	fActUnlockSelection = new QAction(tr("Unlock the Phrases of the Selection"), this);
	fActUnlockSelection->setObjectName("actionUnlockSelection");
	fActUnlockSelection->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_L));
	connect(fActUnlockSelection, &QAction::triggered, ui->waveformView, &WaveformView::UnlockSelection);
	fActUnlockAll = new QAction(tr("Unlock All Phrases"), this);
	fActUnlockAll->setObjectName("actionUnlockAll");
	connect(fActUnlockAll, &QAction::triggered, ui->waveformView, &WaveformView::UnlockAll);
	connect(ui->waveformView, &WaveformView::syncPhraseRequested, this, &MainWindow::SyncPhrase);
	ui->menuEdit->insertSeparator(dictionaryAction);
	ui->menuEdit->insertAction(dictionaryAction, fActLockSelection);
	ui->menuEdit->insertAction(dictionaryAction, fActUnlockSelection);
	ui->menuEdit->insertAction(dictionaryAction, fActUnlockAll);
	ui->menuEdit->insertSeparator(dictionaryAction);
	connect(ui->waveformView, &WaveformView::locksChanged, this, &MainWindow::updateActions);
	fAutoSyncButton = new QPushButton(QString::fromUtf8("\u266A  ") + tr("Synchronize With the Sound..."), this);
	fAutoSyncButton->setObjectName("autoSyncButton");
	fAutoSyncButton->setToolTip(tr("Listens to the song and places the phrases, words and mouths where they are heard\n"
								   "(English, French, Spanish, Italian). With an In/Out selection: only the phrases in it."));
	connect(fAutoSyncButton, SIGNAL(clicked()), this, SLOT(onAutoSync()));
	ui->horizontalLayout_3->insertWidget(ui->horizontalLayout_3->indexOf(ui->breakdownButton) + 1, fAutoSyncButton);

	// ---------- playback tools ----------
	fActStart = new QAction(QIcon(":/images/images/start.png"), tr("Go to Start"), this);
	fActStart->setShortcut(QKeySequence(Qt::Key_Home));
	fActPause = new QAction(QIcon(":/images/images/pause.png"), tr("Pause"), this);
	fActPause->setCheckable(true); // stays pressed while paused
	fActEnd = new QAction(QIcon(":/images/images/end.png"), tr("Go to End"), this);
	fActEnd->setShortcut(QKeySequence(Qt::Key_End));
	QIcon loopIcon(":/images/images/loop.png");
	loopIcon.addFile(":/images/images/loop_on.png", QSize(), QIcon::Normal, QIcon::On); // green while looping
	fActLoop = new QAction(loopIcon, tr("Loop Selection"), this);
	fActLoop->setCheckable(true);
	fActLoop->setShortcut(QKeySequence(Qt::Key_L));
	// the magnet: stretched or moved edges stick to In, Out and the play cursor
	QIcon magnetIcon(":/images/images/magnet.png");
	magnetIcon.addFile(":/images/images/magnet_on.png", QSize(), QIcon::Normal, QIcon::On);
	fActMagnet = new QAction(magnetIcon, QString(), this);
	fActMagnet->setObjectName("actionMagnet");
	fActMagnet->setCheckable(true);
	fActMagnet->setShortcut(QKeySequence(Qt::Key_M));
	fActMagnet->setChecked(QSettings().value("magnet", false).toBool());
	// arrows: the cursor moves by a frame (Shift: a second) and the sound there is heard
	const QKeySequence stepKeys[4] = { QKeySequence(Qt::Key_Left), QKeySequence(Qt::Key_Right),
									   QKeySequence(Qt::SHIFT | Qt::Key_Left), QKeySequence(Qt::SHIFT | Qt::Key_Right) };
	const char *stepNames[4] = { "actionPreviousFrame", "actionNextFrame", "actionBackOneSecond", "actionForwardOneSecond" };
	for (int i = 0; i < 4; i++)
	{
		fActStep[i] = new QAction(this);
		fActStep[i]->setObjectName(stepNames[i]);
		fActStep[i]->setShortcut(stepKeys[i]);
		fActStep[i]->setEnabled(false);
		connect(fActStep[i], &QAction::triggered, this, [this, i]() {
			int32 n = i < 2 ? 1 : (fDoc ? fDoc->Fps() : 24);
			ui->waveformView->StepFrames(i % 2 == 0 ? -n : n);
		});
	}
	fActToggle = new QAction(tr("Play / Pause"), this);
	fActToggle->setShortcut(QKeySequence(Qt::Key_Space));
	fActFit = new QAction(QIcon(":/images/images/zoom_fit.png"), tr("Whole Waveform"), this);
	fActGoIn = new QAction(QIcon(":/images/images/goto_in.png"), tr("Go to In Point"), this);
	fActGoIn->setShortcut(QKeySequence(Qt::SHIFT | Qt::Key_I));
	fActGoIn->setToolTip(tr("Move the cursor to the In point (Shift+I)"));
	fActGoOut = new QAction(QIcon(":/images/images/goto_out.png"), tr("Go to Out Point"), this);
	fActGoOut->setShortcut(QKeySequence(Qt::SHIFT | Qt::Key_O));
	fActGoOut->setToolTip(tr("Move the cursor to the Out point (Shift+O)"));
	fActOpenFolder = new QAction(QIcon(":/images/images/open_folder.png"), tr("Open Project Folder"), this);
	fActOpenFolder->setObjectName("actionOpenFolder");
	fActOpenFolder->setToolTip(tr("Open the folder of the project in the file explorer"));
	connect(fActOpenFolder, SIGNAL(triggered()), this, SLOT(onOpenProjectFolder()));
	fActZoomSel = new QAction(QIcon(":/images/images/zoom_sel.png"), tr("Zoom to Selection"), this);
	fActZoomSel->setShortcut(QKeySequence(Qt::Key_Z));
	fActZoomSel->setToolTip(tr("Zoom to the In/Out selection (Z)"));
	fActClearRegion = new QAction(tr("Clear In/Out Points"), this);
	ui->actionAutoZoom->setText(tr("Normal Zoom"));
	ui->actionAutoZoom->setToolTip(tr("Normal Zoom"));
	ui->actionSave->setToolTip(tr("Save"));
	ui->actionPlay->setToolTip(tr("Play (from the In point)"));
	ui->actionStop->setToolTip(tr("Stop"));
	ui->actionZoomIn->setShortcut(QKeySequence::ZoomIn);
	ui->actionZoomOut->setShortcut(QKeySequence::ZoomOut);
	fActStart->setToolTip(tr("Go to Start (Home)"));
	fActEnd->setToolTip(tr("Go to End (End)"));
	fActLoop->setToolTip(tr("Loop the selection (L)"));
	fActFit->setToolTip(tr("Whole Waveform"));

	fSpeedChoice = new QComboBox(this);
	fSpeedChoice->setToolTip(tr("Playback speed (keys 1, 2, 3, 4)"));
	fSpeedChoice->setFocusPolicy(Qt::NoFocus); // the space bar must stay for Play/Stop
	fSpeedChoice->addItem(QString::fromUtf8("1×"), 1.0);
	fSpeedChoice->addItem(QString::fromUtf8("¾×"), 0.75);
	fSpeedChoice->addItem(QString::fromUtf8("½×"), 0.5);
	fSpeedChoice->addItem(QString::fromUtf8("¼×"), 0.25);
	connect(fSpeedChoice, SIGNAL(activated(int)), this, SLOT(onSpeedChanged(int)));
	// the 4 speeds also in the Playback menu, with the keys 1 2 3 4 (in a text field, the keys
	// type their digit)
	QActionGroup *speeds = new QActionGroup(this);
	for (int i = 0; i < 4; i++)
	{
		fActSpeed[i] = new QAction(tr("Speed %1").arg(fSpeedChoice->itemText(i)), this);
		fActSpeed[i]->setObjectName(QString("actionSpeed%1").arg(i + 1));
		fActSpeed[i]->setCheckable(true);
		fActSpeed[i]->setShortcut(QKeySequence(Qt::Key_1 + i));
		speeds->addAction(fActSpeed[i]);
		connect(fActSpeed[i], &QAction::triggered, this, [this, i]() {
			fSpeedChoice->setCurrentIndex(i);
			onSpeedChanged(i);
		});
	}
	fActSpeed[0]->setChecked(true);

	// toolbar: [Open][Save] | [Start][Play][Pause][Stop][End][Loop][Speed] | [Zoom+][Zoom-][Zoom 100%][Whole]
	QList<QAction *> barActions = ui->mainToolBar->actions();
	int stopIndex = barActions.indexOf(ui->actionStop);
	QAction *afterStop = (stopIndex >= 0 && stopIndex + 1 < barActions.size()) ? barActions.at(stopIndex + 1) : NULL;
	{ // [Open][Save][Folder]: right after Save
		QList<QAction *> fileActions = ui->mainToolBar->actions();
		int saveIndex = fileActions.indexOf(ui->actionSave);
		QAction *afterSave = (saveIndex >= 0 && saveIndex + 1 < fileActions.size()) ? fileActions.at(saveIndex + 1) : NULL;
		ui->mainToolBar->insertAction(afterSave, fActOpenFolder);
	}
	ui->mainToolBar->insertAction(ui->actionPlay, fActStart);
	ui->mainToolBar->insertAction(ui->actionStop, fActPause);
	if (QWidget *pauseButton = ui->mainToolBar->widgetForAction(fActPause))
		pauseButton->setObjectName("pauseButton"); // (its own color when pressed, see the style below)
	ui->mainToolBar->insertAction(afterStop, fActEnd);
	ui->mainToolBar->insertAction(afterStop, fActLoop);
	ui->mainToolBar->insertWidget(afterStop, fSpeedChoice);
	ui->mainToolBar->addAction(fActFit);
	ui->mainToolBar->addSeparator(); // selection group
	ui->mainToolBar->addAction(fActGoIn);
	ui->mainToolBar->addAction(fActZoomSel);
	ui->mainToolBar->addAction(fActGoOut);
	ui->mainToolBar->addAction(fActMagnet);
	// right-click on "Zoom to Selection": the same choices as the timeline to remove the selection
	if (QWidget *zoomSelButton = ui->mainToolBar->widgetForAction(fActZoomSel))
	{
		zoomSelButton->setContextMenuPolicy(Qt::CustomContextMenu);
		connect(zoomSelButton, &QWidget::customContextMenuRequested, this, [this, zoomSelButton](const QPoint &pos) {
			if (!fDoc)
				return;
			QMenu menu(this);
			QAction *removeIn = menu.addAction(tr("Remove In Point"));
			QAction *removeOut = menu.addAction(tr("Remove Out Point"));
			QAction *clear = menu.addAction(tr("Clear Selection"));
			removeIn->setEnabled(fDoc->fInFrame >= 0);
			removeOut->setEnabled(fDoc->fOutFrame >= 0);
			clear->setEnabled(fDoc->fInFrame >= 0 || fDoc->fOutFrame >= 0);
			QAction *chosen = menu.exec(zoomSelButton->mapToGlobal(pos));
			if (chosen == removeIn)
				ui->waveformView->RemoveInPoint();
			else if (chosen == removeOut)
				ui->waveformView->RemoveOutPoint();
			else if (chosen == clear)
				ui->waveformView->ClearPlayRegion();
		});
	}
	// The toolbar stays where it is: no right-click menu that hides it (it was
	// hard to get back), no grip to drag it away from the window.
	setContextMenuPolicy(Qt::PreventContextMenu);
	ui->mainToolBar->setMovable(false);
	ui->mainToolBar->setFloatable(false);
	ui->mainToolBar->toggleViewAction()->setEnabled(false);
	// visible vertical lines between the groups of buttons (the default style
	// draws them very faintly, or not at all on Windows 11), and a clear green
	// frame around a button that is switched on (Loop)
	// (the style sheets: ApplyThemeStyles)

	// Playback menu (also makes the keyboard shortcuts work)
	QMenu *playMenu = new QMenu(tr("Playback"), this);
	fPlayMenu = playMenu;
	playMenu->addAction(fActToggle);
	playMenu->addAction(ui->actionPlay);
	playMenu->addAction(fActPause);
	playMenu->addAction(ui->actionStop);
	playMenu->addSeparator();
	playMenu->addAction(fActStart);
	playMenu->addAction(fActEnd);
	playMenu->addAction(fActGoIn);
	playMenu->addAction(fActGoOut);
	playMenu->addSeparator();
	for (int i = 0; i < 4; i++)
		playMenu->addAction(fActStep[i]);
	playMenu->addSeparator();
	playMenu->addAction(fActLoop);
	playMenu->addAction(fActClearRegion);
	playMenu->addSeparator();
	for (int i = 0; i < 4; i++)
		playMenu->addAction(fActSpeed[i]);
	QMenu *viewMenu = new QMenu(tr("View"), this);
	fViewMenu = viewMenu;
	viewMenu->addAction(ui->actionZoomIn);
	viewMenu->addAction(ui->actionZoomOut);
	viewMenu->addAction(ui->actionAutoZoom);
	viewMenu->addAction(fActFit);
	viewMenu->addAction(fActZoomSel);
	viewMenu->addSeparator();
	viewMenu->addAction(fActMagnet);
	viewMenu->addSeparator();
	fActRulerTime = new QAction(tr("Ruler in Minutes:Seconds"), this);
	fActRulerTime->setObjectName("actionRulerTime");
	fActRulerTime->setCheckable(true);
	fActRulerTime->setChecked(QSettings().value("rulerTime", false).toBool());
	ui->waveformView->SetRulerTime(fActRulerTime->isChecked());
	connect(fActRulerTime, &QAction::toggled, this, [this](bool on) {
		QSettings().setValue("rulerTime", on);
		ui->waveformView->SetRulerTime(on);
	});
	viewMenu->addAction(fActRulerTime);
	// language of the interface: automatic (the language of Windows) or chosen
	viewMenu->addSeparator();
	fInterfaceMenu = viewMenu->addMenu(QString());
	fInterfaceMenu->setObjectName("menuInterfaceLanguage");
	QActionGroup *languages = new QActionGroup(this);
	fAutoLanguageAction = fInterfaceMenu->addAction(QString());
	fAutoLanguageAction->setData(QString());
	fInterfaceMenu->addSeparator();
	QList<QAction *> languageActions;
	languageActions << fAutoLanguageAction;
	for (const QString &code : UiLanguage::Codes())
	{
		QAction *a = fInterfaceMenu->addAction(UiLanguage::NativeName(code)); // always in its own language
		a->setData(code);
		languageActions << a;
	}
	fInterfaceMenu->setToolTipsVisible(true); // hovering a language shows its name in the current language
	fLanguageActions = languageActions;
	for (QAction *a : languageActions)
	{
		a->setCheckable(true);
		a->setChecked(a->data().toString() == UiLanguage::Saved());
		languages->addAction(a);
		connect(a, &QAction::triggered, this, [a]() {
			UiLanguage::Save(a->data().toString());
			UiLanguage::Apply(a->data().toString()); // every text changes at once
		});
	}
	// mouth sets of the user: a folder with one picture per mouth shape
	fMouthSetsMenu = viewMenu->addMenu(QString());
	fMouthSetsMenu->setObjectName("menuMouthSets");
	fActAddMouthSet = fMouthSetsMenu->addAction(QString(), this, &MainWindow::onAddMouthSet);
	fActAddMouthSet->setObjectName("actionAddMouthSet");
	fActRemoveMouthSet = fMouthSetsMenu->addAction(QString(), this, [this]() {
		int i = ui->mouthView->Mouth();
		if (i < MouthView::kBuiltInSets)
			return;
		ui->mouthView->RemoveSet(i);
		QSettings().setValue("mouthSet", ui->mouthView->Set(ui->mouthView->Mouth()).name);
	});
	fActRemoveMouthSet->setObjectName("actionRemoveMouthSet");
	fMouthSetsMenu->addSeparator();
	fActMouthTemplate = fMouthSetsMenu->addAction(QString(), this, &MainWindow::onMouthSetTemplate);
	fActMouthTemplate->setObjectName("actionMouthSetTemplate");
	fActResetLayout = viewMenu->addAction(QString(), this, [this]() { ResetLayout(); });
	fActResetLayout->setObjectName("actionResetLayout");
	// light or dark interface: automatic (like Windows), light or dark
	fThemeMenu = viewMenu->addMenu(QString());
	fThemeMenu->setObjectName("menuTheme");
	QActionGroup *themes = new QActionGroup(this);
	const char *themeModes[] = { "", "light", "dark" };
	for (int i = 0; i < 3; i++)
	{
		fThemeActions[i] = fThemeMenu->addAction(QString());
		fThemeActions[i]->setObjectName(QString("actionTheme") + (i == 0 ? "Auto" : i == 1 ? "Light" : "Dark"));
		fThemeActions[i]->setData(QString(themeModes[i]));
		fThemeActions[i]->setCheckable(true);
		fThemeActions[i]->setChecked(Theme::Saved() == themeModes[i]);
		themes->addAction(fThemeActions[i]);
		QAction *a = fThemeActions[i];
		connect(a, &QAction::triggered, this, [this, a]() {
			Theme::Save(a->data().toString());
			Theme::Apply(a->data().toString());
			ApplyThemeStyles();
		});
		if (i == 0)
			fThemeMenu->addSeparator();
	}
	// the user guide (F1): the PDF of the interface language, in the web browser
	fActTutorial = new QAction(this);
	fActTutorial->setObjectName("actionTutorial");
	fActTutorial->setShortcut(QKeySequence::HelpContents);
	connect(fActTutorial, &QAction::triggered, this, [this]() { UserGuide::Open(this); });
	ui->menuHelp->insertAction(ui->actionAbout_Papagayo, fActTutorial);
	// new versions, on GitHub
	fUpdateCheck = new UpdateCheck(this, PapagayoVersion());
	fActCheckUpdates = new QAction(this);
	fActCheckUpdates->setObjectName("actionCheckUpdates");
	connect(fActCheckUpdates, &QAction::triggered, this, [this]() { fUpdateCheck->CheckNow(); });
	ui->menuHelp->insertAction(ui->actionAbout_Papagayo, fActCheckUpdates);
	fActUpdatesAtStart = new QAction(this);
	fActUpdatesAtStart->setObjectName("actionUpdatesAtStart");
	fActUpdatesAtStart->setCheckable(true);
	connect(fActUpdatesAtStart, &QAction::toggled, this, [](bool on) { UpdateCheck::SetEnabled(on); });
	connect(ui->menuHelp, &QMenu::aboutToShow, this, [this]() { fActUpdatesAtStart->setChecked(UpdateCheck::Enabled()); });
	ui->menuHelp->insertAction(ui->actionAbout_Papagayo, fActUpdatesAtStart);
	ui->menuHelp->insertSeparator(ui->actionAbout_Papagayo);
	fUpdateCheck->CheckAtStartup();
	ui->menuBar->insertMenu(ui->menuHelp->menuAction(), viewMenu);
	ui->menuBar->insertMenu(ui->menuHelp->menuAction(), playMenu);

	connect(fActStart, SIGNAL(triggered()), ui->waveformView, SLOT(GoToStart()));
	connect(fActPause, SIGNAL(triggered()), ui->waveformView, SLOT(TogglePause())); // pressed again: resumes
	connect(fActEnd, SIGNAL(triggered()), ui->waveformView, SLOT(GoToEnd()));
	connect(fActLoop, SIGNAL(toggled(bool)), ui->waveformView, SLOT(SetLoop(bool)));
	ui->waveformView->SetMagnet(fActMagnet->isChecked());
	connect(fActMagnet, &QAction::toggled, this, [this](bool on) {
		ui->waveformView->SetMagnet(on);
		QSettings().setValue("magnet", on);
	});
	// switched on by the user (button, menu or L): with a selection, it plays the selection
	connect(fActLoop, &QAction::triggered, this, [this](bool on) {
		if (on)
			ui->waveformView->PlaySelectionLoop();
	});
	connect(fActToggle, SIGNAL(triggered()), ui->waveformView, SLOT(TogglePlay()));
	connect(fActFit, SIGNAL(triggered()), ui->waveformView, SLOT(onZoomFit()));
	connect(fActZoomSel, SIGNAL(triggered()), ui->waveformView, SLOT(onZoomSelection()));
	connect(fActGoIn, SIGNAL(triggered()), ui->waveformView, SLOT(GoToIn()));
	connect(fActGoOut, SIGNAL(triggered()), ui->waveformView, SLOT(GoToOut()));

	// File menu: Open Recent, Close
	fRecentMenu = new QMenu(tr("Open Recent"), this);
	fRecentMenu->setObjectName("menuRecent");
	connect(fRecentMenu, SIGNAL(aboutToShow()), this, SLOT(onRecentMenu()));
	ui->menuFile->insertMenu(ui->actionSave, fRecentMenu);
	// at startup, offer to open the last project (can be turned off here)
	fActOfferLast = new QAction(this);
	fActOfferLast->setObjectName("actionOfferLastProject");
	fActOfferLast->setCheckable(true);
	fActOfferLast->setChecked(QSettings().value("offerLastProject", true).toBool());
	connect(fActOfferLast, &QAction::toggled, this, [](bool on) { QSettings().setValue("offerLastProject", on); });
	connect(ui->menuFile, &QMenu::aboutToShow, this, [this]() { // "Don't ask again" may have changed it
		fActOfferLast->setChecked(QSettings().value("offerLastProject", true).toBool());
	});
	ui->menuFile->insertAction(ui->actionSave, fActOfferLast);
	// new project: choose the song (then the frame rate and the save are asked, as for any song)
	fActNewProject = new QAction(tr("New Project..."), this);
	fActNewProject->setObjectName("actionNewProject");
	fActNewProject->setShortcut(QKeySequence::New);
	connect(fActNewProject, SIGNAL(triggered()), this, SLOT(onFileNewProject()));
	ui->menuFile->insertAction(ui->actionOpen, fActNewProject);
	fActClose = new QAction(tr("Close"), this);
	fActClose->setObjectName("actionClose");
	fActClose->setShortcut(QKeySequence::Close);
	connect(fActClose, SIGNAL(triggered()), this, SLOT(onFileClose()));
	ui->menuFile->insertSeparator(ui->actionSave);
	ui->menuFile->insertAction(ui->actionSave, fActOpenFolder);
	ui->menuFile->insertSeparator(ui->actionSave);
	// automatic save, every 5 minutes, of a project with unsaved changes
	fActAutoSave = new QAction(tr("Auto-Save Every 5 Minutes"), this);
	fActAutoSave->setObjectName("actionAutoSave");
	fActAutoSave->setCheckable(true);
	fActAutoSave->setChecked(AutoSaveEnabled());
	connect(fActAutoSave, &QAction::toggled, this, [](bool on) { QSettings().setValue("autoSave", on); });
	ui->menuFile->addAction(fActAutoSave);
	fAutoSaveTimer = new QTimer(this);
	fAutoSaveTimer->setInterval(AutoSaveIntervalMs);
	connect(fAutoSaveTimer, SIGNAL(timeout()), this, SLOT(onAutoSave()));
	fAutoSaveTimer->start();
	ui->menuFile->addSeparator();
	ui->menuFile->addAction(fActClose);
	connect(fActClearRegion, SIGNAL(triggered()), ui->waveformView, SLOT(ClearPlayRegion()));
	connect(ui->waveformView, SIGNAL(playRegionChanged()), this, SLOT(onPlayRegionChanged()));
	connect(ui->waveformView, SIGNAL(playStateChanged()), this, SLOT(onPlayStateChanged()));

	// languages that have a phonetic breakdown (each voice has its own)
	ui->languageChoice->clear();
	for (const QString &code : LipsyncDoc::Languages())
		ui->languageChoice->addItem(LipsyncDoc::LanguageName(code), code);
	connect(ui->languageChoice, SIGNAL(activated(int)), this, SLOT(onLanguageChanged(int)));

	setAcceptDrops(true);

	ui->waveformView->SetScrollArea(ui->scrollArea);

	// overview of the whole song, to the right of a shorter "Voice name" field:
	// [Voice name: ____ ] [ overview ]
	// [Spoken text:     ] [          ]
	{
		ui->verticalLayout_3->removeItem(ui->horizontalLayout_4);
		ui->horizontalLayout_4->removeWidget(ui->label_2);
		ui->horizontalLayout_4->removeWidget(ui->voiceName);
		delete ui->horizontalLayout_4; // (and its spacer)
		ui->horizontalLayout_4 = nullptr;
		ui->verticalLayout_3->removeWidget(ui->label_3);
		ui->voiceName->setMaximumWidth(170);
		fMiniTimeline = new MiniTimeline(ui->groupBox_2);
		fMiniTimeline->setObjectName("miniTimeline");
		fMiniTimeline->SetView(ui->waveformView);
		QGridLayout *top = new QGridLayout;
		top->setHorizontalSpacing(10);
		top->addWidget(ui->label_2, 0, 0);
		top->addWidget(ui->voiceName, 0, 1);
		top->addWidget(ui->label_3, 1, 0, 1, 2, Qt::AlignBottom);
		top->addWidget(fMiniTimeline, 0, 2, 2, 1);
		top->setColumnStretch(2, 1);
		ui->verticalLayout_3->insertLayout(0, top);
	}
	// steel blue frames around the waveform, the mouth, "Current Voice" and
	// "Voice List" (the default grey ones were hard to see); titles in a darker blue
	ApplyThemeStyles();
	ui->fpsEdit->setValidator(new QIntValidator(1, 120));

	connect(ui->actionZoomIn, SIGNAL(triggered()), ui->waveformView, SLOT(onZoomIn()));
	connect(ui->actionZoomOut, SIGNAL(triggered()), ui->waveformView, SLOT(onZoomOut()));
	connect(ui->actionAutoZoom, SIGNAL(triggered()), ui->waveformView, SLOT(onAutoZoom()));
	// the frame rate is applied when the field is validated (Enter, or leaving the
	// field), not on every key: typing "40" must not go through 4 fps
	connect(ui->fpsEdit, SIGNAL(editingFinished()), this, SLOT(onFpsEdited()));
	connect(ui->waveformView, SIGNAL(frameChanged(int)), ui->mouthView, SLOT(onFrameChanged(int)));
	// the mouth sets: the 4 built in, then the user's own (View > Mouth Sets); the
	// chosen one is remembered
	RebuildMouthList();
	{
		QString chosen = QSettings().value("mouthSet").toString();
		for (int i = 0; i < ui->mouthView->SetCount(); i++)
			if (ui->mouthView->Set(i).name == chosen)
				SelectMouthSet(i);
	}
	connect(ui->mouthView, &MouthView::setsChanged, this, &MainWindow::RebuildMouthList);
	connect(ui->comboBox, QOverload<int>::of(&QComboBox::activated), this, [this](int i) {
		QSettings().setValue("mouthSet", ui->mouthView->Set(i).name);
		UpdateMouthSetActions();
	});
	ui->mouthView->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(ui->mouthView, &QWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
		fMouthSetsMenu->exec(ui->mouthView->mapToGlobal(pos));
	});
	connect(ui->waveformView, SIGNAL(documentEdited(QString,QString)), this, SLOT(onDocumentEdited(QString,QString)));

	SetupLayout();
	RestoreSettings();
	RetranslateTexts();
	updateActions();
}

// texts set by the code (the ones of the .ui file are done by retranslateUi);
// called again when the language of the interface changes
void MainWindow::RetranslateTexts()
{
	QTimer::singleShot(0, this, [this]() { UpdateMouthMinimum(); }); // (the texts change the widths)
	ui->voiceList->setToolTip(tr("Double-click a voice (or F2) to rename it"));
	// (retranslateUi also puts back the shortcuts of the .ui file: keep ours)
	ui->actionUndo->setShortcut(QKeySequence()); // replaced by the undo action of the history
	ui->actionZoomIn->setShortcut(QKeySequence::ZoomIn);
	ui->actionZoomOut->setShortcut(QKeySequence::ZoomOut);
	ui->menuEdit->setTitle(tr("Edit"));
	fAskMoveAction->setText(tr("Ask Before Moving a Phrase"));
	fActAutoSync->setText(tr("Synchronize With the Sound..."));
	fActAskAutoSync->setText(tr("Ask Before Synchronizing"));
	fActIsolateVoice->setText(tr("Isolate the Voice Before Synchronizing"));
	fActLockSelection->setText(tr("Lock the Phrases of the Selection"));
	fActUnlockSelection->setText(tr("Unlock the Phrases of the Selection"));
	fActUnlockAll->setText(tr("Unlock All Phrases"));
	fActIsolateVoice->setStatusTip(tr("Songs with music: the voice is isolated first, so the words are heard better "
									  "(it takes a while, only the first time for a song; on the graphics card if possible)."));
	fActNewProject->setText(tr("New Project..."));
	fAutoSyncButton->setText(QString::fromUtf8("\u266A  ") + tr("Synchronize With the Sound..."));
	fAutoSyncButton->setToolTip(tr("Listens to the song and places the phrases, words and mouths where they are heard\n"
								   "(English, French, Spanish, Italian). With an In/Out selection: only the phrases in it."));
	fActAutoSave->setText(tr("Auto-Save Every 5 Minutes"));
	fDictionaryAction->setText(tr("Personal Dictionary..."));
	fActStart->setText(tr("Go to Start"));
	fActPause->setText(tr("Pause"));
	fActEnd->setText(tr("Go to End"));
	fActStep[0]->setText(tr("Previous Frame"));
	fActStep[1]->setText(tr("Next Frame"));
	fActStep[2]->setText(tr("Back One Second"));
	fActStep[3]->setText(tr("Forward One Second"));
	fActLoop->setText(tr("Loop Selection"));
	fActMagnet->setText(tr("Magnet"));
	fActMagnet->setToolTip(tr("Magnet (M): stretched or moved edges stick to In, Out and the play cursor; the In and Out points stick to the edges of the phrases. Hold Alt to drag without it."));
	for (int i = 0; i < 4; i++)
		fActSpeed[i]->setText(tr("Speed %1").arg(fSpeedChoice->itemText(i)));
	fActToggle->setText(tr("Play / Pause"));
	fActFit->setText(tr("Whole Waveform"));
	fActGoIn->setText(tr("Go to In Point"));
	fActGoIn->setToolTip(tr("Move the cursor to the In point (Shift+I)"));
	fActGoOut->setText(tr("Go to Out Point"));
	fActGoOut->setToolTip(tr("Move the cursor to the Out point (Shift+O)"));
	fActOpenFolder->setText(tr("Open Project Folder"));
	fActOpenFolder->setToolTip(tr("Open the folder of the project in the file explorer"));
	fActZoomSel->setText(tr("Zoom to Selection"));
	fActRulerTime->setText(tr("Ruler in Minutes:Seconds"));
	fActZoomSel->setToolTip(tr("Zoom to the In/Out selection (Z)"));
	fActClearRegion->setText(tr("Clear In/Out Points"));
	ui->actionAutoZoom->setText(tr("Normal Zoom"));
	ui->actionAutoZoom->setToolTip(tr("Normal Zoom"));
	ui->actionSave->setToolTip(tr("Save"));
	ui->actionPlay->setToolTip(tr("Play (from the In point)"));
	ui->actionStop->setToolTip(tr("Stop"));
	fActStart->setToolTip(tr("Go to Start (Home)"));
	fActEnd->setToolTip(tr("Go to End (End)"));
	fActLoop->setToolTip(tr("Loop the selection (L)"));
	fActFit->setToolTip(tr("Whole Waveform"));
	fSpeedChoice->setToolTip(tr("Playback speed (keys 1, 2, 3, 4)"));
	fPlayMenu->setTitle(tr("Playback"));
	fViewMenu->setTitle(tr("View"));
	fRecentMenu->setTitle(tr("Open Recent"));
	fActOfferLast->setText(tr("Offer the Last Project at Startup"));
	fActClose->setText(tr("Close"));
	fInterfaceMenu->setTitle(tr("Interface Language"));
	fThemeMenu->setTitle(tr("Theme"));
	fMouthSetsMenu->setTitle(tr("Mouth Sets"));
	fActResetLayout->setText(tr("Reset the Layout"));
	if (fMouthGroup)
		fMouthGroup->setTitle(tr("Mouth"));
	if (fMouthDock)
		fMouthDock->Retranslate();
	if (fMouthSetLabel)
		fMouthSetLabel->setText(tr("Mouth set:"));
	fActAddMouthSet->setText(tr("Add a Mouth Set..."));
	fActMouthTemplate->setText(tr("Create a Mouth Set Template..."));
	UpdateMouthSetActions();
	fThemeActions[0]->setText(tr("Automatic (like Windows)"));
	fThemeActions[1]->setText(tr("Light"));
	fThemeActions[2]->setText(tr("Dark"));
	fActTutorial->setText(tr("User Guide (PDF)"));
	if (fActCheckUpdates)
	{
		fActCheckUpdates->setText(tr("Check for Updates..."));
		fActUpdatesAtStart->setText(tr("Check for Updates at Startup"));
	}
	fAutoLanguageAction->setText(tr("Automatic (%1)").arg(UiLanguage::NativeName(UiLanguage::Effective())));
	fAutoLanguageAction->setToolTip(tr("The language of Windows"));
	for (QAction *a : fLanguageActions)
		if (!a->data().toString().isEmpty())
			a->setToolTip(UiLanguage::TranslatedName(a->data().toString())); // "Українська" -> "Ukrainien" in French
	// the voice languages keep their own names (retranslateUi put the old English ones back)
	for (int i = 0; i < ui->languageChoice->count(); i++)
		ui->languageChoice->setItemText(i, LipsyncDoc::LanguageName(ui->languageChoice->itemData(i).toString()));
	RetranslateUndo();
	SetDocumentTitle();
}

void MainWindow::RetranslateUndo()
{
	QString undo = fUndoStack->undoText(), redo = fUndoStack->redoText();
	fUndoAction->setText(undo.isEmpty() ? tr("&Undo") : tr("&Undo %1").arg(undo));
	fRedoAction->setText(redo.isEmpty() ? tr("&Redo") : tr("&Redo %1").arg(redo));
}

// the panels of the window: the waveform on the whole width, then the current voice,
// the voice list and the mouth side by side; the bars between them can be dragged
// (the sizes are kept; View > Reset the Layout). The frame rate and the mouth set are
// at the right end of the toolbar.
void MainWindow::SetupLayout()
{
	QWidget *spacer = new QWidget(ui->mainToolBar);
	spacer->setObjectName("toolbarSpacer");
	spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	ui->mainToolBar->addWidget(spacer);
	QWidget *fpsBox = new QWidget(ui->mainToolBar);
	fpsBox->setObjectName("fpsBox");
	QHBoxLayout *fpsLayout = new QHBoxLayout(fpsBox);
	fpsLayout->setContentsMargins(4, 0, 8, 0);
	fpsLayout->setSpacing(6);
	ui->fpsEdit->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
	ui->fpsEdit->setFixedWidth(fontMetrics().horizontalAdvance("0000000"));
	fpsLayout->addWidget(ui->label);
	fpsLayout->addWidget(ui->fpsEdit);
	ui->mainToolBar->addWidget(fpsBox);

	// the mouth set, at the top of the voice list
	fMouthSetLabel = new QLabel(ui->groupBox);
	fMouthSetLabel->setObjectName("mouthSetLabel");
	fMouthSetLabel->setBuddy(ui->comboBox);
	ui->comboBox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	ui->comboBox->setMinimumWidth(60);
	QHBoxLayout *setRow = new QHBoxLayout;
	setRow->addWidget(fMouthSetLabel);
	setRow->addWidget(ui->comboBox, 1);
	ui->verticalLayout_2->insertLayout(0, setRow);

	// the mouth grows with its panel (it keeps its proportions)
	ui->frame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	ui->mouthView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	ui->mouthView->setMinimumSize(80, 80);
	// the spoken text follows the height of its panel (it had a fixed height)
	ui->voiceText->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	ui->groupBox_2->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
	ui->voiceText->setMinimumHeight(48);
	ui->voiceList->setMinimumHeight(48);
	ui->voiceList->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	ui->voiceList->setMaximumWidth(QWIDGETSIZE_MAX);
	// rename a voice in the list: double-click, F2, or right-click > Rename
	ui->voiceList->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
	ui->voiceList->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(ui->voiceList, &QWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
		QListWidgetItem *item = ui->voiceList->itemAt(pos);
		if (!item || !fDoc)
			return;
		ui->voiceList->setCurrentItem(item);
		QMenu menu(this);
		QAction *rename = menu.addAction(tr("Rename"));
		rename->setShortcut(QKeySequence(Qt::Key_F2));
		QAction *clone = menu.addAction(ui->cloneVoiceButton->text().remove('&'));
		QAction *del = menu.addAction(ui->deleteVoiceButton->text().remove('&'));
		del->setEnabled(ui->deleteVoiceButton->isEnabled());
		connect(rename, &QAction::triggered, this, [this, item] { ui->voiceList->editItem(item); }, Qt::QueuedConnection);
		connect(clone, &QAction::triggered, ui->cloneVoiceButton, &QPushButton::click, Qt::QueuedConnection);
		connect(del, &QAction::triggered, ui->deleteVoiceButton, &QPushButton::click, Qt::QueuedConnection);
		menu.exec(ui->voiceList->viewport()->mapToGlobal(pos));
	});

	delete ui->centralWidget->layout(); // (the panels stay: they are children of centralWidget)
	fBottomSplitter = new QSplitter(Qt::Horizontal);
	fBottomSplitter->setObjectName("bottomSplitter");
	fBottomSplitter->addWidget(ui->groupBox_2);	// current voice
	fBottomSplitter->addWidget(ui->groupBox);	// voice list
	fMouthGroup = new QGroupBox;					// mouth, in a frame with a title like the others
	fMouthGroup->setObjectName("mouthGroup");
	QVBoxLayout *mouthLayout = new QVBoxLayout(fMouthGroup);
	mouthLayout->setContentsMargins(9, 9, 9, 9);
	mouthLayout->addWidget(ui->frame);
	fBottomSplitter->addWidget(fMouthGroup);
	fMainSplitter = new QSplitter(Qt::Vertical);
	fMainSplitter->setObjectName("mainSplitter");
	fMainSplitter->addWidget(ui->scrollArea);
	fMainSplitter->addWidget(fBottomSplitter);
	for (QSplitter *s : { fMainSplitter, fBottomSplitter })
	{
		s->setChildrenCollapsible(false);
		s->setHandleWidth(9);
	}
	QHBoxLayout *layout = new QHBoxLayout(ui->centralWidget);
	layout->setContentsMargins(9, 6, 9, 9);
	layout->addWidget(fMainSplitter);
	// the mouth can float in its own window
	fMouthDock = new MouthDock(fMouthGroup, ui->frame, fBottomSplitter, this);
	QTimer::singleShot(0, this, [this]() { fMouthDock->Restore(); });
	ResetLayout();
	QSettings settings;
	fMainSplitter->restoreState(settings.value("layout/main").toByteArray());
	fBottomSplitter->restoreState(settings.value("layout/bottom").toByteArray());
	UpdateMouthMinimum();
}

// The mouth is never narrower than the Voice List at its smallest: below that, the picture
// would be too small to read (in its place or in its own window).
void MainWindow::UpdateMouthMinimum()
{
	if (!fMouthGroup || !fMouthDock)
		return;
	int width = ui->groupBox->minimumSizeHint().width();
	fMouthGroup->setMinimumWidth(width);
	fMouthDock->SetMinimumWidth(width);
}

void MainWindow::ResetLayout()
{
	if (fMouthDock)
		fMouthDock->Attach();
	fMainSplitter->setSizes({ 450, 550 });
	fBottomSplitter->setSizes({ 560, 220, 220 });
}

// the list of mouth sets under the mouth: the 4 built in (named by the .ui, in the
// language of the interface), then the sets of the user
void MainWindow::RebuildMouthList()
{
	QTimer::singleShot(0, this, [this]() { UpdateMouthMinimum(); }); // (a longer name widens the list)
	while (ui->comboBox->count() > MouthView::kBuiltInSets)
		ui->comboBox->removeItem(ui->comboBox->count() - 1);
	for (int i = MouthView::kBuiltInSets; i < ui->mouthView->SetCount(); i++)
		ui->comboBox->addItem(ui->mouthView->Set(i).name);
	ui->comboBox->setCurrentIndex(ui->mouthView->Mouth());
	UpdateMouthSetActions();
}

void MainWindow::SelectMouthSet(int i)
{
	ui->comboBox->setCurrentIndex(i);
	ui->mouthView->onMouthChanged(i);
	QSettings().setValue("mouthSet", ui->mouthView->Set(i).name);
	UpdateMouthSetActions();
}

void MainWindow::UpdateMouthSetActions()
{
	if (!fActRemoveMouthSet)
		return;
	int i = ui->mouthView->Mouth();
	bool own = i >= MouthView::kBuiltInSets;
	fActRemoveMouthSet->setEnabled(own);
	fActRemoveMouthSet->setText(own ? tr("Remove the Mouth Set \"%1\"").arg(ui->mouthView->Set(i).name)
									: tr("Remove the Mouth Set"));
}

void MainWindow::onAddMouthSet()
{
	QSettings settings;
	QString folder = QFileDialog::getExistingDirectory(this, tr("Choose the folder of the mouth set"),
		settings.value("mouthSetFolder", QDir::homePath()).toString());
	if (folder.isEmpty())
		return;
	settings.setValue("mouthSetFolder", QFileInfo(folder).absolutePath());
	QHash<QString, QImage> images;
	QStringList missing;
	if (!MouthView::LoadFolder(folder, images, &missing))
	{
		QStringList all;
		for (const QString &ph : LipsyncDoc::Phonemes)
			all << ph;
		QMessageBox::warning(this, tr("Add a Mouth Set"),
			tr("The folder \"%1\" must hold one picture (PNG or JPG) for each mouth shape, named:\n%2\n\n"
			   "Missing: %3\n\nView > Mouth Sets > Create a Mouth Set Template... makes a folder ready to fill.")
			.arg(QDir::toNativeSeparators(folder), all.join(", "), missing.join(", ")));
		return;
	}
	int i = ui->mouthView->AddSet(folder);
	if (i >= 0)
		SelectMouthSet(i);
}

void MainWindow::onMouthSetTemplate()
{
	QSettings settings;
	QString parent = QFileDialog::getExistingDirectory(this, tr("Where to create the template folder"),
		settings.value("mouthSetFolder", QDir::homePath()).toString());
	if (parent.isEmpty())
		return;
	settings.setValue("mouthSetFolder", parent);
	QString base = QDir(parent).filePath(tr("My Mouths")), folder = base;
	for (int k = 2; QFileInfo::exists(folder); k++)
		folder = QString("%1 %2").arg(base).arg(k);
	MouthView::WriteTemplate(folder);
	QMessageBox::information(this, tr("Create a Mouth Set Template"),
		tr("The folder \"%1\" holds the 10 mouth shapes of \"Mouth 1\" and a guide (README.txt).\n\n"
		   "Replace the pictures with your own drawings, keeping their names, then choose the folder in "
		   "View > Mouth Sets > Add a Mouth Set...").arg(QDir::toNativeSeparators(folder)));
	if (!qEnvironmentVariableIsSet("PAPAGAYO_NO_BROWSER")) // (for the tests)
		QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
}

// the colors of the frames, the toolbar and the Synchronize button, for the light or the
// dark interface (View > Theme)
void MainWindow::ApplyThemeStyles()
{
	QTimer::singleShot(0, this, [this]() { UpdateMouthMinimum(); });
	if (fDoc)
		UpdateLockedHighlight();
	bool dark = Theme::IsDark();
	fStylesDark = dark;
	QString frame = dark ? "#5b8ac8" : "#4a78b5", title = dark ? "#9cc0f0" : "#2a4f86";
	// steel blue frames around the waveform, the mouth, "Current Voice" and
	// "Voice List" (the default grey ones were hard to see); titles in a darker blue
	// (the mouth drawings are black lines: their frame stays white)
	ui->centralWidget->setStyleSheet(QString(
		"QGroupBox { border: 1px solid %1; border-radius: 5px; margin-top: 0.9em; padding-top: 6px; }"
		"QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 9px; padding: 0 4px; color: %2; }"
		"QScrollArea#scrollArea { border: 1px solid %1; border-radius: 3px; }"
		"QFrame#frame { border: 1px solid %1; border-radius: 3px; background: white; }").arg(frame, title));
	fAutoSyncButton->setStyleSheet(QString("QPushButton#autoSyncButton { font-weight: bold; color: %1; }"
										   "QPushButton#autoSyncButton:disabled { color: %2; }")
								   .arg(dark ? "#9cc0f0" : "#1d3f73", dark ? "#6a7280" : "#9aa5b5"));
	// visible vertical lines between the groups of buttons (the default style
	// draws them very faintly, or not at all on Windows 11), and a clear green
	// frame around a button that is switched on (Loop); every button keeps the same
	// size in all states, so that switching Loop on or off does not shift the others
	QStringList c = dark
		? QStringList{ "#6a6a70", "#3a4656", "#5b7aa6", "#2e4766", "#6f9ad6", "#24452e", "#4cbf6b", "#2c5537", "#553a20", "#f3851e", "#66462a" }
		: QStringList{ "#a8a8a8", "#e8f0fb", "#a9c4e8", "#d4e3f7", "#7fa6db", "#dff3e4", "#34a853", "#cdebd5", "#fdebd8", "#f3851e", "#fbdcbd" };
	ui->mainToolBar->setStyleSheet(QString(
		"QToolBar::separator { background: %1; width: 1px; margin: 5px 7px; }"
		"QToolButton { border: 1px solid transparent; border-radius: 3px; padding: 2px; background: transparent; }"
		"QToolButton:hover { background: %2; border-color: %3; }"
		"QToolButton:pressed { background: %4; border-color: %5; }"
		"QToolButton:checked { background: %6; border-color: %7; }"
		"QToolButton:checked:hover { background: %8; }"
		"QToolButton#pauseButton:checked { background: %9; border-color: %10; }"	// paused: orange frame
		"QToolButton#pauseButton:checked:hover { background: %11; }")
		.arg(c[0], c[1], c[2], c[3], c[4], c[5], c[6], c[7], c[8]).arg(c[9], c[10]));
	if (fMouthDock)
		fMouthDock->Retranslate();
	ui->waveformView->update();
	if (fMiniTimeline)
		fMiniTimeline->update();
}

void MainWindow::changeEvent(QEvent *event)
{
	if (event->type() == QEvent::LanguageChange)
	{
		ui->retranslateUi(this);
		RetranslateTexts();
	}
	// Windows switched between light and dark (automatic theme)
	if ((event->type() == QEvent::PaletteChange || event->type() == QEvent::ThemeChange) && fAutoSyncButton
		&& Theme::IsDark() != fStylesDark)
		ApplyThemeStyles();
	QMainWindow::changeEvent(event);
}

MainWindow::~MainWindow()
{
	if (fDoc)
		delete fDoc;
	delete ui;
}

void MainWindow::OpenFile(QString filePath)
{
	// the undo history belongs to the document being closed
	fUndoStack->clear();
	fPlayRegionDirty = false;
	fAudioRelinked = false;

	// Detach the views from the current document *before* deleting it:
	// otherwise they keep a dangling pointer and crash on the next repaint.
	ui->waveformView->SetDocument(NULL);
	ui->mouthView->SetDocument(NULL);
	if (fDoc)
	{
		delete fDoc;
		fDoc = NULL;
	}

	LipsyncDoc *doc = new LipsyncDoc;
	QFileInfo info(filePath);
	bool opened = true;
	bool cancelled = false;
	bool newFromAudio = false;
	if (info.suffix().toLower() == "pgo")
	{
		opened = doc->Open(filePath);
		if (opened && !QFileInfo::exists(doc->AudioPath()))
		{
			// the sound was moved or renamed: offer to find it instead of
			// refusing the whole project
			int res = LocateMissingAudio(doc);
			if (res < 0)
				cancelled = true;
			else
				fAudioRelinked = (res > 0);
		}
	}
	else
	{
		doc->OpenAudio(filePath);
		int fps = fDefaultFps;
		if (doc->GetAudioPlayer() && doc->GetAudioExtractor())
		{
			// a new project: ask for its frame rate instead of silently using the last one
			fps = AskNewProjectFps(info.fileName());
			if (fps <= 0)
				cancelled = true;
			else
				newFromAudio = true;
		}
		doc->SetFps(fps > 0 ? fps : fDefaultFps);
		for (int i = 0; i < doc->fVoices.size(); i++)
			doc->fVoices[i]->fLanguage = fDefaultLanguage; // the language last chosen by the user
	}

	// The audio must be both playable (QMediaPlayer) and readable (libsndfile,
	// for the waveform): a damaged or unsupported file used to give an empty,
	// unusable document.
	if (cancelled || !opened || doc->GetAudioPlayer() == NULL || doc->GetAudioExtractor() == NULL)
	{
		delete doc;

		// leave the window in a clean, empty state
		RebuildVoiceList();
		ui->voiceName->clear();
		fEnableAutoBreakdown = false;
		ui->voiceText->clear();
		fEnableAutoBreakdown = true;
		SetDocumentTitle();
		updateActions();

		if (cancelled)
		{
			fAudioRelinked = false;
			return;
		}
		QMessageBox::warning(this, tr("Papagayo"),
							 opened ? tr("Error opening audio file.\nPapagayo can read WAV, AIFF and MP3 files.")
									: tr("Error opening file:\n%1").arg(info.fileName()),
							 QMessageBox::Ok);
		return; // fDoc is NULL here: nothing below may use it
	}

	fDoc = doc;
	ui->waveformView->SetDocument(fDoc);
	ui->mouthView->SetDocument(fDoc);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
	fDoc->GetAudioPlayer()->setNotifyInterval(17); // 60 fps (Qt 6 updates the position on its own)
#endif
	connect(fDoc->GetAudioPlayer(), SIGNAL(positionChanged(qint64)), ui->waveformView, SLOT(positionChanged(qint64)));

	RebuildVoiceList();
	if (fDoc->fCurrentVoice)
	{
		ui->voiceName->setText(fDoc->fCurrentVoice->fName);
		fEnableAutoBreakdown = false;
		ui->voiceText->setPlainText(fDoc->fCurrentVoice->fText);
		fEnableAutoBreakdown = true;
	}
	fApplyingUndo = true; // setting the field must not create an undo step
	ui->fpsEdit->setText(QString::number(fDoc->Fps()));
	fApplyingUndo = false;
	SetDocumentTitle();
	UpdateDirtyState();
	updateActions();
	AddRecentFile(filePath);

	if (newFromAudio)
	{
		fDefaultFps = fDoc->Fps(); // proposed again for the next new project
		// then save the new project right away (next to the song, same name, by default)
		SaveAsDialog(tr("Save the New Project"));
		// and the lyrics, from a text file
		if (fDoc && fDoc->fCurrentVoice && fDoc->fCurrentVoice->fText.trimmed().isEmpty())
			AskOpenLyrics();
	}
}

// After a new project: the lyrics can come from a text file (one phrase per line), into the voice.
void MainWindow::AskOpenLyrics()
{
	QMessageBox box(QMessageBox::Question, tr("New Project"),
					tr("Open a lyrics file (.txt) for this song?\n\nIts text goes into the voice, one phrase per line."),
					QMessageBox::Yes | QMessageBox::No, this);
	box.setObjectName("lyricsQuestion");
	box.setDefaultButton(QMessageBox::Yes);
	box.exec();
	if (box.clickedButton() != box.button(QMessageBox::Yes) || !fDoc || !fDoc->fCurrentVoice)
		return;
	OpenLyricsFile();
}

// A text file of lyrics (one phrase per line) into the current voice.
void MainWindow::OpenLyricsFile()
{
	if (!fDoc || !fDoc->fCurrentVoice)
		return;
	QString folder = QFileInfo(fDoc->AudioPath()).absolutePath();
	QString path = QFileDialog::getOpenFileName(this, tr("Open the Lyrics"), folder, tr("Text files (*.txt);;All files (*)"));
	if (path.isEmpty())
		return;
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly))
	{
		QMessageBox::warning(this, tr("Papagayo"), tr("Error opening file:\n%1").arg(QFileInfo(path).fileName()));
		return;
	}
	QString text = LipsyncDoc::DecodeText(file.readAll()); // (UTF-8, or the older 8-bit files)
	if (text.startsWith(QChar(0xFEFF)))
		text.remove(0, 1);
	text.replace("\r\n", "\n").replace('\r', '\n');
	QStringList lost = LockedPhrasesLost(text.trimmed());
	QString noRoom = NoRoomFor(text.trimmed());
	if (lost.isEmpty() && !noRoom.isEmpty())
	{
		QMessageBox::information(this, tr("Open the Lyrics"),
								 tr("No room in the timeline for this phrase: make room first "
									"(move or shorten the phrases next to it).") + "\n\u201c" + noRoom + "\u201d");
		return;
	}
	if (!lost.isEmpty())
	{
		QMessageBox::information(this, tr("Open the Lyrics"),
								 tr("These lyrics would remove or change locked phrases (%1).\n"
									"Unlock them first: right-click on the phrase, or Unlock All Phrases.").arg(lost.size()));
		return;
	}
	ui->voiceText->setPlainText(text.trimmed()); // (broken down into phrases, one undo step)
}

// Frame rate of a new project, with the usual choices. Returns 0 if cancelled.
int MainWindow::AskNewProjectFps(const QString &audioName)
{
	QDialog dlg(this);
	dlg.setObjectName("newProjectFpsDialog");
	dlg.setWindowTitle(tr("New Project: Frames per Second"));
	QVBoxLayout *layout = new QVBoxLayout(&dlg);
	QLabel *label = new QLabel(tr("How many frames per second for \"%1\"?\nYou can change it later in the FPS field.").arg(audioName));
	layout->addWidget(label);
	struct Choice { int fps; QString what; };
	const QList<Choice> choices = {
		{ 20, tr("xLights, 50 ms timing") },
		{ 24, tr("film, animation") },
		{ 25, tr("PAL video (Europe)") },
		{ 30, tr("NTSC video (America)") },
		{ 40, tr("xLights, 25 ms timing") },
		{ 50, tr("high frame rate video") },
		{ 60, tr("high frame rate video") } };
	QButtonGroup *group = new QButtonGroup(&dlg);
	bool found = false;
	for (const Choice &c : choices)
	{
		QRadioButton *b = new QRadioButton(QString("%1  \u2014  %2").arg(c.fps).arg(c.what));
		b->setObjectName(QString("fps%1").arg(c.fps));
		group->addButton(b, c.fps);
		layout->addWidget(b);
		if (c.fps == fDefaultFps)
		{
			b->setChecked(true);
			found = true;
		}
	}
	QHBoxLayout *otherRow = new QHBoxLayout;
	QRadioButton *other = new QRadioButton(tr("Other:"));
	other->setObjectName("fpsOther");
	group->addButton(other, 0);
	QSpinBox *spin = new QSpinBox;
	spin->setObjectName("fpsOtherValue");
	spin->setRange(1, 120);
	spin->setValue(fDefaultFps);
	spin->setEnabled(!found);
	otherRow->addWidget(other);
	otherRow->addWidget(spin);
	otherRow->addStretch();
	layout->addLayout(otherRow);
	if (!found)
		other->setChecked(true);
	connect(other, &QRadioButton::toggled, spin, &QSpinBox::setEnabled);
	connect(spin, QOverload<int>::of(&QSpinBox::valueChanged), other, [other]() { other->setChecked(true); });
	QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
	connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
	layout->addSpacing(6);
	layout->addWidget(buttons);
	if (dlg.exec() != QDialog::Accepted)
		return 0;
	return other->isChecked() ? spin->value() : group->checkedId();
}

bool MainWindow::IsOKToCloseDocument()
{
	if (fDoc && fDoc->fDirty)
	{
		int res = QMessageBox::warning(this, tr("Papagayo"),
				tr("The document has been modified.\n"
				"Do you want to save your changes?"),
				QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);

		if (res == QMessageBox::Yes)
		{
			onFileSave();
			if (fDoc->fDirty)
				return false;
			else
				return true;
		}
		else if (res == QMessageBox::No)
		{
			return true;
		}
		else if (res == QMessageBox::Cancel)
		{
			return false;
		}
	}

	return true;
}

void MainWindow::RestoreSettings()
{
	QSettings settings;

	restoreGeometry(settings.value("MainWindow/geometry").toByteArray());
	restoreState(settings.value("MainWindow/windowState").toByteArray());

	fDefaultFps = settings.value("defaultFps").toInt();
	if (fDefaultFps < 1)
		fDefaultFps = 24;
	fDefaultFps = PG_CLAMP(fDefaultFps, 1, 120);

	fDefaultLanguage = settings.value("defaultLanguage", "EN").toString();
	if (!LipsyncDoc::Languages().contains(fDefaultLanguage))
		fDefaultLanguage = "EN";
}

void MainWindow::SaveSettings()
{
	QSettings settings;

	settings.setValue("MainWindow/geometry", saveGeometry());
	settings.setValue("MainWindow/windowState", saveState());
	if (fMouthDock)
		fMouthDock->Save();
	if (fMainSplitter)
	{
		settings.setValue("layout/main", fMainSplitter->saveState());
		settings.setValue("layout/bottom", fBottomSplitter->saveState());
	}
	settings.setValue("defaultFps", fDefaultFps);
	settings.setValue("defaultLanguage", fDefaultLanguage);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
	if (IsOKToCloseDocument())
	{
		if (fDoc)
		{
			ui->waveformView->SetDocument(NULL); // remembers the zoom and position of this song
			ui->mouthView->SetDocument(NULL);
			delete fDoc;
			fDoc = NULL;
		}
		SaveSettings();
		event->accept();
	}
	else
	{
		event->ignore();
	}
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
	QList<QUrl>	urls = event->mimeData()->urls();
	if (urls.isEmpty())
		return;

	QString filePath = urls.first().toLocalFile();

	if (filePath.isEmpty())
		return;

	QFileInfo info(filePath);
	QString extn = info.suffix().toLower();
	if (extn == "wav" || extn == "pgo" || extn == "aif" || extn == "aiff" || extn == "mp3")
		event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent *event)
{
	QList<QUrl>	urls = event->mimeData()->urls();
	if (urls.isEmpty())
		return;

	QString filePath = urls.first().toLocalFile();

	if (filePath.isEmpty())
		return;

	QFileInfo info(filePath);
	QString extn = info.suffix().toLower();
	if (extn == "wav" || extn == "pgo" || extn == "aif" || extn == "aiff" || extn == "mp3")
	{
		event->acceptProposedAction();
		if (IsOKToCloseDocument())
			OpenFile(filePath);
	}
}

void MainWindow::updateActions()
{
	UpdateLockedHighlight();
	ShowCurrentVoiceLanguage();
	if (fDoc)
	{
		ui->actionSave->setEnabled(true);
		ui->actionSave_As->setEnabled(true);
		ui->actionPlay->setEnabled(true);
		ui->actionStop->setEnabled(true);
		ui->actionZoomIn->setEnabled(true);
		ui->actionZoomOut->setEnabled(true);
		ui->actionAutoZoom->setEnabled(true);
		fActStart->setEnabled(true);
		fActEnd->setEnabled(true);
		for (QAction *a : fActStep)
			a->setEnabled(true);
		onPlayStateChanged();
		fActToggle->setEnabled(true);
		fActLoop->setEnabled(true);
		fActFit->setEnabled(true);
		fActZoomSel->setEnabled(fDoc->fInFrame >= 0 || fDoc->fOutFrame >= 0); // only with a selection
		fActOpenFolder->setEnabled(true);
		fActGoIn->setEnabled(fDoc->fInFrame >= 0);
		fActGoOut->setEnabled(fDoc->fOutFrame >= 0);
		fActClose->setEnabled(true);
		fActClearRegion->setEnabled(fDoc->fInFrame >= 0 || fDoc->fOutFrame >= 0);
		fSpeedChoice->setEnabled(true);
		for (QAction *a : fActSpeed)
			a->setEnabled(true);

		ui->voiceName->setEnabled(true);
		ui->voiceText->setEnabled(true);
		ui->languageChoice->setEnabled(fDoc->fCurrentVoice != NULL);
		ui->breakdownButton->setEnabled(fDoc->fCurrentVoice && !fDoc->fCurrentVoice->fText.isEmpty());
		{
			bool canSync = fDoc->fCurrentVoice && !fDoc->fCurrentVoice->fText.trimmed().isEmpty() && fDoc->GetAudioExtractor()
						   && AutoSync::Supported(fDoc->fCurrentVoice->fLanguage);
			// locked phrases: no more synchronization (unlock them, or Breakdown removes the padlocks)
			bool locked = fDoc->fCurrentVoice && fDoc->fCurrentVoice->HasLockedPhrase();
			fAutoSyncButton->setEnabled(canSync && !locked);
			fActAutoSync->setEnabled(canSync && !locked);
			fAutoSyncButton->setToolTip(locked ? tr("Some phrases are locked: synchronization is no longer possible.\n"
													"Unlock them (right-click on a phrase, or Edit menu), or use Breakdown.")
											   : tr("Listens to the song and places the phrases, words and mouths where they are heard\n"
													"(English, French, Spanish, Italian). With an In/Out selection: only the phrases in it."));
			fActLockSelection->setEnabled(ui->waveformView->CanLock() && ui->waveformView->SelectionHasPhrase());
			fActUnlockSelection->setEnabled(ui->waveformView->SelectionHasLocked());
			fActUnlockAll->setEnabled(locked);
		}
		ui->exportChoice->setEnabled(true);
		ui->exportButton->setEnabled(fDoc->fCurrentVoice && !fDoc->fCurrentVoice->fText.isEmpty());
		ui->fpsEdit->setEnabled(true);
		ui->voiceList->setEnabled(true);
		ui->newVoiceButton->setEnabled(true);
		ui->deleteVoiceButton->setEnabled(fDoc->fCurrentVoice && fDoc->fVoices.size() > 1);
		ui->cloneVoiceButton->setEnabled(fDoc->fCurrentVoice != NULL);
	}
	else
	{
		ui->actionSave->setEnabled(false);
		ui->actionSave_As->setEnabled(false);
		ui->actionPlay->setEnabled(false);
		ui->actionStop->setEnabled(false);
		ui->actionZoomIn->setEnabled(false);
		ui->actionZoomOut->setEnabled(false);
		ui->actionAutoZoom->setEnabled(false);
		fActStart->setEnabled(false);
		fActEnd->setEnabled(false);
		for (QAction *a : fActStep)
			a->setEnabled(false);
		fActPause->setEnabled(false);
		fActToggle->setEnabled(false);
		fActLoop->setEnabled(false);
		fActFit->setEnabled(false);
		fActZoomSel->setEnabled(false);
		fActOpenFolder->setEnabled(false);
		fActGoIn->setEnabled(false);
		fActGoOut->setEnabled(false);
		fActClose->setEnabled(false);
		fActClearRegion->setEnabled(false);
		fSpeedChoice->setEnabled(false);
		for (QAction *a : fActSpeed)
			a->setEnabled(false);

		ui->voiceName->setEnabled(false);
		ui->voiceText->setEnabled(false);
		ui->languageChoice->setEnabled(false);
		ui->breakdownButton->setEnabled(false);
		fAutoSyncButton->setEnabled(false);
		fActAutoSync->setEnabled(false);
		ui->exportChoice->setEnabled(false);
		ui->exportButton->setEnabled(false);
		ui->fpsEdit->setEnabled(false);
		ui->voiceList->setEnabled(false);
		ui->newVoiceButton->setEnabled(false);
		ui->deleteVoiceButton->setEnabled(false);
		ui->cloneVoiceButton->setEnabled(false);
	}
}

void MainWindow::onHelpAboutPapagayo()
{
	QString msg = QString("<center><font size=+3><b>Papagayo</b></font>"
			"<br><font size=-1><i>%1</i></font>"
			"<br><font size=-1>&copy; 2005-2014 Mike Clifton</font>"
			"<br><font size=-1>%9</font>"
			"<br><font size=-1><a href=\"http://www.gnu.org/licenses/gpl.html\">%2</a></font>"
			"<br><br><img src=\":/images/images/papagayo.png\"><br>"
			"<br>%3<br>%4<br>%10"
			"<br><font size=-1>%5</font>"
			"<br><font size=-1>%6</font>"
			"<br><font size=-1>%7</font>"
			"<br><font size=-1>%8</font></center>")
		.arg(tr("Version: %1").arg(PapagayoVersion()), tr("License: GPLv3"),
			 tr("A lip-sync tool for use with %1").arg("<a href=\"http://anime.smithmicro.com/\">Anime Studio Pro</a>"),
			 tr("(formerly %1)").arg("<a href=\"http://www.lostmarble.com\">Lost Marble's Moho</a>"),
			 tr("English pronunciation: the Carnegie Mellon %1").arg("<a href=\"http://www.speech.cs.cmu.edu/cgi-bin/cmudict\">Pronouncing Dictionary</a>"),
			 tr("3D mouth shapes provided by %1").arg("<a href=\"http://www.garycmartin.com\">Gary C. Martin</a>"),
			 tr("Automatic synchronization: %1").arg("<a href=\"https://alphacephei.com/vosk/\">Vosk</a> (Alpha Cephei)"),
			 tr("Voice isolation: the %1 model and %2")
				 .arg("<a href=\"https://github.com/Anjok07/ultimatevocalremovergui\">Kim Vocal 2 (Ultimate Vocal Remover)</a>",
					  "<a href=\"https://onnxruntime.ai\">ONNX Runtime</a>"))
		.arg(tr("Version %1: %2").arg(PapagayoVersion(), QString::fromUtf8("St\u00e9phan Lemaire")) + " &copy; 2026")
		.arg(tr("and with %1, which opens its .pgo files directly").arg("<a href=\"https://xlights.org\">xLights</a>"));

	QMessageBox::about(this, tr("About Papagayo"), msg);
}

void MainWindow::onFileOpen()
{
	if (!IsOKToCloseDocument())
		return;

	QSettings settings;
	QString filePath = QFileDialog::getOpenFileName(this,
													tr("Open"), settings.value("default_dir", "").toString(),
													tr("Papagayo and Audio files (*.pgo *.wav *.aif *.aiff *.mp3)"));
	if (filePath.isEmpty())
		return;

	QFileInfo info(filePath);
	settings.setValue("default_dir", info.dir().absolutePath());

	OpenFile(filePath);
}

void MainWindow::onFileNewProject()
{
	if (!IsOKToCloseDocument())
		return;
	QSettings settings;
	QString filePath = QFileDialog::getOpenFileName(this, tr("New Project: Choose the Song"),
													settings.value("default_dir", "").toString(),
													tr("Audio files (*.wav *.aif *.aiff *.mp3)"));
	if (filePath.isEmpty())
		return;
	settings.setValue("default_dir", QFileInfo(filePath).dir().absolutePath());
	OpenFile(filePath); // asks the frame rate, then offers to save the project
}

void MainWindow::onFileSave()
{
	if (!fDoc)
		return;

	if (fDoc->fPath.isEmpty())
	{
		onFileSaveAs();
		return;
	}

	if (!fDoc->Save())
	{
		QMessageBox::warning(this, tr("Papagayo"),
							 tr("Could not save the file:\n%1").arg(QDir::toNativeSeparators(fDoc->fPath)),
							 QMessageBox::Ok);
		return;
	}
	fUndoStack->setClean();
	fPlayRegionDirty = false;
	fAudioRelinked = false;
	UpdateDirtyState();
	SetDocumentTitle();
	AddRecentFile(fDoc->fPath);
}

bool MainWindow::AutoSaveEnabled()
{
	return QSettings().value("autoSave", true).toBool();
}

// Every 5 minutes: saves the project if it has unsaved changes. A project that was
// never saved (no file name yet) is left alone, and nothing is saved while the mouse
// button is down (a drag in progress) or while a dialog is open: it is tried again
// 15 seconds later.
void MainWindow::onAutoSave()
{
	fAutoSaveTimer->setInterval(AutoSaveIntervalMs);
	if (!fDoc || !AutoSaveEnabled() || fDoc->fPath.isEmpty())
		return;
	UpdateDirtyState();
	if (!fDoc->fDirty)
		return;
	if (QApplication::mouseButtons() != Qt::NoButton || QApplication::activeModalWidget() || QApplication::activePopupWidget())
	{
		fAutoSaveTimer->setInterval(15000);
		return;
	}
	if (!fDoc->Save())
	{
		// no dialog: it would interrupt the work. The next try is in 5 minutes.
		statusBar()->showMessage(tr("Auto-save failed: could not save the file %1").arg(QDir::toNativeSeparators(fDoc->fPath)), 15000);
		return;
	}
	fUndoStack->setClean();
	fPlayRegionDirty = false;
	fAudioRelinked = false;
	UpdateDirtyState();
	SetDocumentTitle();
	statusBar()->showMessage(tr("Saved automatically at %1").arg(QTime::currentTime().toString("HH:mm")), 10000);
}

void MainWindow::onFileSaveAs()
{
	SaveAsDialog(tr("Save"));
}

void MainWindow::SaveAsDialog(const QString &title)
{
	if (!fDoc)
		return;

	QSettings settings;
	QString name = tr("Untitled.pgo");
	if (!fDoc->fPath.isEmpty())
	{
		name = fDoc->fPath;
	}
	else if (!fDoc->AudioPath().isEmpty())
	{
		// a new project: next to the song, with the song's name
		QFileInfo audio(fDoc->AudioPath());
		name = audio.dir().absoluteFilePath(audio.completeBaseName() + ".pgo");
	}
	else
	{
		QDir dir(settings.value("default_dir", "").toString());
		name = dir.absoluteFilePath(name);
	}
	QString filePath = QFileDialog::getSaveFileName(this,
													title, name,
													tr("Papagayo files (*.pgo)"));
	if (filePath.isEmpty())
		return;

	QFileInfo info(filePath);
	settings.setValue("default_dir", info.dir().absolutePath());

	fDoc->fPath = filePath;
	onFileSave();
}

void MainWindow::onPlay()
{
	ui->waveformView->Play();
}

void MainWindow::onStop()
{
	ui->waveformView->Stop();
}

void MainWindow::onFpsEdited()
{
	// (the question box takes the focus away from the field, which would
	// "validate" it a second time while the box is open)
	if (!fDoc || fApplyingUndo || fInFpsEdit)
		return;
	fInFpsEdit = true;
	struct Reset { bool &flag; ~Reset() { flag = false; } } reset{fInFpsEdit};

	int32 fps = PG_CLAMP(ui->fpsEdit->text().toInt(), 1, 120);
	if (fps == fDoc->Fps())
	{
		ui->fpsEdit->setText(QString::number(fps));
		return;
	}

	bool hasTiming = false;
	for (int i = 0; i < fDoc->fVoices.size() && !hasTiming; i++)
		hasTiming = !fDoc->fVoices[i]->fPhrases.isEmpty();

	bool convert = true;
	if (hasTiming)
	{
		QMessageBox box(QMessageBox::Question, tr("Papagayo"),
						tr("Change the frame rate from %1 to %2 fps.\n\n"
						   "Convert the timing: phrases, words and mouths stay at the same moment of the audio "
						   "(recommended).\n"
						   "Keep frame numbers: everything keeps its frame number, so it moves in time.")
						.arg(fDoc->Fps()).arg(fps), QMessageBox::NoButton, this);
		QPushButton *convertButton = box.addButton(tr("Convert the Timing"), QMessageBox::AcceptRole);
		QPushButton *keepButton = box.addButton(tr("Keep Frame Numbers"), QMessageBox::DestructiveRole);
		box.addButton(QMessageBox::Cancel);
		box.setDefaultButton(convertButton);
		box.exec();
		if (box.clickedButton() == convertButton)
			convert = true;
		else if (box.clickedButton() == keepButton)
			convert = false;
		else
		{ // cancelled: put the current frame rate back in the field
			fApplyingUndo = true;
			ui->fpsEdit->setText(QString::number(fDoc->Fps()));
			fApplyingUndo = false;
			return;
		}
	}

	QString before = fDoc->SaveState();
	fDefaultFps = fps;
	int32 squeezed = 0;
	if (convert)
		squeezed = fDoc->ConvertFps(fps);
	else
		fDoc->SetFps(fps);
	ui->waveformView->SetDocument(NULL);
	ui->waveformView->SetDocument(fDoc);
	fApplyingUndo = true;
	ui->fpsEdit->setText(QString::number(fps));
	fApplyingUndo = false;
	PushUndo(before, tr("Change FPS"));
	updateActions();
	if (squeezed > 0)
	{ // say it instead of silently moving things around
		QMessageBox::information(this, tr("Papagayo"),
								 tr("At %1 fps, %2 phrase(s) have more sounds than frames.\n"
									"Their words were spread evenly over the phrase: please check them.\n"
									"(Ctrl+Z goes back to the previous frame rate.)").arg(fps).arg(squeezed));
	}
}

void MainWindow::onNewVoice()
{
	if (!fDoc)
		return;

	QString		before = fDoc->SaveState();
	QString		newVoiceName = tr("Voice");
	newVoiceName += " ";
	newVoiceName += QString::number(fDoc->fVoices.size() + 1);
	fDoc->fCurrentVoice = new LipsyncVoice(newVoiceName);
	fDoc->fCurrentVoice->fLanguage = fDefaultLanguage;
	fDoc->fVoices << fDoc->fCurrentVoice;
	RebuildVoiceList();
	if (fDoc->fCurrentVoice)
	{
		fApplyingUndo = true; // filling the fields is part of this step, not a new one
		ui->voiceName->setText(fDoc->fCurrentVoice->fName);
		fEnableAutoBreakdown = false;
		ui->voiceText->setPlainText(fDoc->fCurrentVoice->fText);
		fEnableAutoBreakdown = true;
		fApplyingUndo = false;
	}
	PushUndo(before, tr("New Voice"));
	updateActions();
	ShowCurrentVoice();
	AskNewVoiceText();
	ShowCurrentVoice(); // (the new voice, with its text, is the one on screen)
}

// The current voice everywhere: selected in the list, its name, text and language, its waveform
// and mouths.
void MainWindow::ShowCurrentVoice()
{
	if (!fDoc || !fDoc->fCurrentVoice)
		return;
	RebuildVoiceList();
	if (QListWidgetItem *item = ui->voiceList->currentItem())
		ui->voiceList->scrollToItem(item);
	fApplyingUndo = true; // (showing is not an edit)
	if (ui->voiceName->text() != fDoc->fCurrentVoice->fName)
		ui->voiceName->setText(fDoc->fCurrentVoice->fName);
	if (ui->voiceText->toPlainText() != fDoc->fCurrentVoice->fText)
	{
		fEnableAutoBreakdown = false;
		ui->voiceText->setPlainText(fDoc->fCurrentVoice->fText);
		fEnableAutoBreakdown = true;
	}
	fApplyingUndo = false;
	ShowCurrentVoiceLanguage();
	ui->waveformView->update();
	ui->mouthView->update();
	updateActions();
}

// A copy of the current voice: text, phrases, words, mouths, their places, language and padlocks.
void MainWindow::onCloneVoice()
{
	if (!fDoc || !fDoc->fCurrentVoice)
		return;
	QString before = fDoc->SaveState();
	LipsyncVoice *source = fDoc->fCurrentVoice;
	QString saved;
	{
		QTextStream out(&saved);
		source->Save(out);
	}
	QTextStream in(&saved);
	LipsyncVoice *copy = new LipsyncVoice(QString());
	copy->Open(in);
	copy->fName = tr("%1 (copy)").arg(source->fName);
	copy->fLanguage = source->fLanguage;
	copy->fSynchronized = source->fSynchronized;
	for (int p = 0; p < copy->fPhrases.size() && p < source->fPhrases.size(); p++)
	{
		copy->fPhrases[p]->fLocked = source->fPhrases[p]->fLocked;
		for (int w = 0; w < copy->fPhrases[p]->fWords.size() && w < source->fPhrases[p]->fWords.size(); w++)
		{
			copy->fPhrases[p]->fWords[w]->fAutoGuessed = source->fPhrases[p]->fWords[w]->fAutoGuessed;
			copy->fPhrases[p]->fWords[w]->fEdited = source->fPhrases[p]->fWords[w]->fEdited;
		}
	}
	fDoc->fVoices.insert(fDoc->fVoices.indexOf(source) + 1, copy); // (right after it in the list)
	fDoc->fCurrentVoice = copy;
	fDoc->fDirty = true;
	ShowCurrentVoice();
	PushUndo(before, tr("Clone Voice"));
	updateActions();
}

// The text of a new voice: from a lyrics file, or the same as another voice (often the same
// words, sung by a second character), or nothing for now.
void MainWindow::AskNewVoiceText()
{
	if (!fDoc || !fDoc->fCurrentVoice)
		return;
	QList<LipsyncVoice *> withText;
	for (LipsyncVoice *v : fDoc->fVoices)
		if (v != fDoc->fCurrentVoice && !v->fText.trimmed().isEmpty())
			withText << v;

	QDialog dlg(this);
	dlg.setObjectName("newVoiceTextDialog");
	dlg.setWindowTitle(tr("New Voice"));
	QVBoxLayout *layout = new QVBoxLayout(&dlg);
	layout->addWidget(new QLabel(tr("The text of the new voice \"%1\":").arg(fDoc->fCurrentVoice->fName)));
	QRadioButton *fromFile = new QRadioButton(tr("Open a lyrics file (.txt)..."));
	fromFile->setObjectName("fromFileChoice");
	QRadioButton *fromVoice = new QRadioButton(tr("Copy the text of the voice:"));
	fromVoice->setObjectName("fromVoiceChoice");
	QComboBox *voices = new QComboBox;
	voices->setObjectName("sourceVoiceCombo");
	for (LipsyncVoice *v : withText)
		voices->addItem(v->fName);
	QRadioButton *empty = new QRadioButton(tr("Leave it empty (type it later)"));
	empty->setObjectName("emptyChoice");
	QHBoxLayout *copyRow = new QHBoxLayout;
	copyRow->addWidget(fromVoice);
	copyRow->addWidget(voices, 1);
	layout->addWidget(fromFile);
	layout->addLayout(copyRow);
	layout->addWidget(empty);
	if (withText.isEmpty())
	{ // (no other voice has text yet)
		fromVoice->setEnabled(false);
		voices->setEnabled(false);
		voices->addItem(tr("(no voice has text yet)"));
	}
	fromFile->setChecked(true);
	connect(voices, QOverload<int>::of(&QComboBox::activated), fromVoice, [fromVoice]() { fromVoice->setChecked(true); });
	QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
	connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
	layout->addWidget(buttons);
	if (dlg.exec() != QDialog::Accepted || empty->isChecked())
		return;
	if (fromFile->isChecked())
		OpenLyricsFile();
	else if (fromVoice->isChecked() && voices->currentIndex() >= 0 && voices->currentIndex() < withText.size())
	{
		LipsyncVoice *source = withText.at(voices->currentIndex());
		// the same text in the same language (the breakdown uses it)
		if (source->fLanguage != fDoc->fCurrentVoice->fLanguage)
		{
			LipsyncDoc::LoadDictionaries();
			fDoc->fCurrentVoice->fLanguage = source->fLanguage;
			ShowCurrentVoiceLanguage();
		}
		ui->voiceText->setPlainText(source->fText); // (broken down into phrases, one undo step)
	}
}

void MainWindow::onDeleteVoice()
{
	if (!fDoc || fDoc->fVoices.size() < 2 || fDoc->fCurrentVoice == NULL)
		return;
	QMessageBox box(QMessageBox::Question, tr("Delete Voice"),
					tr("Delete the voice \"%1\", with its text, phrases, words and mouths?\n\n(Ctrl+Z brings it back.)")
						.arg(fDoc->fCurrentVoice->fName),
					QMessageBox::Yes | QMessageBox::No, this);
	box.setObjectName("deleteVoiceQuestion");
	box.setDefaultButton(QMessageBox::No);
	box.exec();
	if (box.clickedButton() != box.button(QMessageBox::Yes))
		return;

	QString before = fDoc->SaveState();
	int id = fDoc->fVoices.indexOf(fDoc->fCurrentVoice);
	fDoc->fVoices.removeAt(id);
	delete fDoc->fCurrentVoice;
	if (id > 0)
		id--;
	fDoc->fCurrentVoice = fDoc->fVoices[id];
	RebuildVoiceList();
	if (fDoc->fCurrentVoice)
	{
		fApplyingUndo = true;
		ui->voiceName->setText(fDoc->fCurrentVoice->fName);
		fEnableAutoBreakdown = false;
		ui->voiceText->setPlainText(fDoc->fCurrentVoice->fText);
		fEnableAutoBreakdown = true;
		fApplyingUndo = false;
	}
	PushUndo(before, tr("Delete Voice"));
	updateActions();
}

void MainWindow::onVoiceSelected(QListWidgetItem *item)
{
	if (fRebuildingList || !fDoc)
		return;

	int id = ui->voiceList->row(item);
	if (id >= 0 && id < fDoc->fVoices.size())
	{
		fDoc->fCurrentVoice = fDoc->fVoices[id];
		if (fDoc->fCurrentVoice)
		{
			fApplyingUndo = true; // showing another voice is not an edit
			ui->voiceName->setText(fDoc->fCurrentVoice->fName);
			fEnableAutoBreakdown = false;
			ui->voiceText->setPlainText(fDoc->fCurrentVoice->fText);
			fEnableAutoBreakdown = true;
			fApplyingUndo = false;
		}
	}
	ui->waveformView->update();
	ui->mouthView->update();
	updateActions();
}

void MainWindow::onVoiceItemChanged(QListWidgetItem *item)
{
	if (fRebuildingList || !fDoc || fApplyingUndo)
		return;

	int id = ui->voiceList->row(item);
	if (id >= 0 && id < fDoc->fVoices.size())
	{
		if (item->text().trimmed().isEmpty())
		{ // a voice keeps a name
			fRebuildingList = true;
			item->setText(fDoc->fVoices[id]->fName);
			fRebuildingList = false;
			return;
		}
		QString before = fDoc->SaveState();
		fDoc->fCurrentVoice = fDoc->fVoices[id];
		if (fDoc->fCurrentVoice)
		{
			fDoc->fCurrentVoice->fName = item->text().trimmed();
			fApplyingUndo = true;
			ui->voiceName->setText(fDoc->fCurrentVoice->fName);
			fApplyingUndo = false;
		}
		PushUndo(before, tr("Rename Voice"));
	}
}

void MainWindow::onVoiceNameChanged()
{
	if (!fDoc || !fDoc->fCurrentVoice || fApplyingUndo)
		return;

	QString before = fDoc->SaveState();
	fDoc->fCurrentVoice->fName = ui->voiceName->text();
	RebuildVoiceList();
	PushUndo(before, tr("Rename Voice"), kMergeName + fDoc->fVoices.indexOf(fDoc->fCurrentVoice));
}

// The lines of a spoken text, as RunBreakdown makes phrases of them
// (a space after punctuation, blank lines left out).
QStringList MainWindow::SpokenLines(const QString &newText) const
{
	QString text = newText;
	const QString punctuation = ".,!?;";
	for (int i = text.length() - 2; i >= 0; i--)
		if (punctuation.contains(text[i]) && !text[i + 1].isSpace())
			text.insert(i + 1, ' ');
	QStringList lines;
	for (const QString &line : text.split('\n', Qt::SkipEmptyParts))
		if (!line.trimmed().isEmpty())
			lines << line.trimmed();
	return lines;
}

// For each line, the phrase of the current voice that RunBreakdown would keep
// for it (same text, same order), or -1 for a line that becomes a new phrase.
QList<int> MainWindow::MatchLines(const QStringList &lines) const
{
	QList<int> match;
	if (!fDoc || !fDoc->fCurrentVoice)
		return match;
	const QList<LipsyncPhrase *> &phrases = fDoc->fCurrentVoice->fPhrases;
	int searchFrom = 0;
	for (const QString &line : lines)
	{
		int found = -1;
		for (int k = searchFrom; k < phrases.size(); k++)
			if (phrases[k]->fText.simplified() == line.simplified() && !phrases[k]->fWords.isEmpty())
			{
				found = k;
				searchFrom = k + 1;
				break;
			}
		match << found;
	}
	return match;
}

// The locked phrases that a new spoken text would destroy (deleted, or changed:
// a changed line is broken down again as a new phrase, without its padlock).
QStringList MainWindow::LockedPhrasesLost(const QString &newText) const
{
	QStringList lost;
	if (!fDoc || !fDoc->fCurrentVoice || !fDoc->fCurrentVoice->HasLockedPhrase())
		return lost;
	const QList<LipsyncPhrase *> &phrases = fDoc->fCurrentVoice->fPhrases;
	QList<int> match = MatchLines(SpokenLines(newText));
	for (int k = 0; k < phrases.size(); k++)
		if (phrases[k]->fLocked && !match.contains(k))
			lost << phrases[k]->fText;
	return lost;
}

int MainWindow::AudioFrames() const
{
	int32 duration = fDoc->Fps() * 10;
	if (fDoc->GetAudioExtractor())
		duration = PG_ROUND(fDoc->GetAudioExtractor()->Duration() * fDoc->Fps());
	return duration;
}

// Once the voice is synchronized with the sound, a new (or changed) line must
// fit in the free space of the timeline between the phrases that stay: at
// least one frame per word and two per phrase. Returns the first line that
// does not fit (empty if all fit). Before synchronization the phrases are only
// spread evenly over the sound, so there is no rule.
QString MainWindow::NoRoomFor(const QString &newText) const
{
	if (!fDoc || !fDoc->fCurrentVoice || !fDoc->fCurrentVoice->fSynchronized)
		return QString();
	const QList<LipsyncPhrase *> &phrases = fDoc->fCurrentVoice->fPhrases;
	QStringList lines = SpokenLines(newText);
	QList<int> match = MatchLines(lines);
	if (!match.isEmpty() && !match.contains(-1))
		return QString();
	bool anyKept = false;
	for (int m : match)
		anyKept = anyKept || m >= 0;
	if (!anyKept) // everything new: spread over the whole sound, as before
		return QString();

	int audio = AudioFrames();
	int i = 0;
	while (i < lines.size())
	{
		if (match[i] >= 0)
		{
			i++;
			continue;
		}
		int j = i;
		int needed = 0;
		while (j < lines.size() && match[j] < 0)
		{
			int words = 0;
			for (const QString &w : lines[j].split(' ', Qt::SkipEmptyParts))
				for (const QChar &c : w)
					if (c.isLetterOrNumber())
					{
						words++;
						break;
					}
			if (words > 0)
				needed += qMax(2, words);
			j++;
		}
		int gapStart = (i > 0) ? phrases[match[i - 1]]->fEndFrame + 1 : 0;
		int gapEnd = (j < lines.size()) ? phrases[match[j]]->fStartFrame - 1 : qMax(audio, gapStart);
		if (needed > 0 && gapEnd - gapStart + 1 < needed)
			return lines[i];
		i = j;
	}
	return QString();
}

// Put the spoken text back as it was and say why.
void MainWindow::RefuseTextEdit(const QString &message, const QString &line)
{
	QTextCursor cursor = ui->voiceText->textCursor();
	int position = cursor.position();
	int scroll = ui->voiceText->verticalScrollBar()->value();
	fApplyingUndo = true; // not an edit
	fEnableAutoBreakdown = false;
	ui->voiceText->setPlainText(fDoc->fCurrentVoice->fText);
	fEnableAutoBreakdown = true;
	fApplyingUndo = false;
	QTextCursor restored = ui->voiceText->textCursor();
	restored.setPosition(qMin(position, ui->voiceText->toPlainText().length()));
	ui->voiceText->setTextCursor(restored);
	ui->voiceText->verticalScrollBar()->setValue(scroll);
	UpdateLockedHighlight();

	QApplication::beep();
	QString full = line.isEmpty() ? message : message + "\n\u201c" + line + "\u201d";
	QPoint at = ui->voiceText->viewport()->mapToGlobal(ui->voiceText->cursorRect().bottomLeft());
	QToolTip::showText(at, full, ui->voiceText, QRect(), 5000);
	statusBar()->showMessage(message, 8000);
}

// The lines of locked phrases are highlighted in red in the spoken text,
// like the phrases in the timeline.
void MainWindow::UpdateLockedHighlight()
{
	QList<QTextEdit::ExtraSelection> marks;
	if (fDoc && fDoc->fCurrentVoice && fDoc->fCurrentVoice->HasLockedPhrase())
	{
		const QList<LipsyncPhrase *> &phrases = fDoc->fCurrentVoice->fPhrases;
		bool dark = Theme::IsDark();
		QTextCharFormat format;
		format.setBackground(dark ? QColor(112, 40, 40) : QColor(245, 172, 172));
		format.setForeground(dark ? QColor(255, 225, 225) : QColor(90, 0, 0));
		int searchFrom = 0;
		for (QTextBlock block = ui->voiceText->document()->begin(); block.isValid(); block = block.next())
		{
			QStringList one = SpokenLines(block.text());
			if (one.size() != 1)
				continue;
			for (int k = searchFrom; k < phrases.size(); k++)
				if (phrases[k]->fText.simplified() == one.first().simplified() && !phrases[k]->fWords.isEmpty())
				{
					searchFrom = k + 1;
					if (phrases[k]->fLocked)
					{ // the words only, not the blank space around them
						QString text = block.text();
						int first = 0, last = text.length();
						while (first < last && text[first].isSpace())
							first++;
						while (last > first && text[last - 1].isSpace())
							last--;
						QTextEdit::ExtraSelection mark;
						mark.format = format;
						mark.cursor = QTextCursor(block);
						mark.cursor.setPosition(block.position() + first);
						mark.cursor.setPosition(block.position() + last, QTextCursor::KeepAnchor);
						marks << mark;
					}
					break;
				}
		}
	}
	ui->voiceText->setExtraSelections(marks);
}

void MainWindow::onVoiceTextChanged()
{
	if (!fDoc || !fDoc->fCurrentVoice || fApplyingUndo)
		return;

	// a locked phrase cannot be deleted or changed from the spoken text
	QString newText = ui->voiceText->toPlainText();
	QStringList lost = LockedPhrasesLost(newText);
	if (!lost.isEmpty())
	{
		RefuseTextEdit(tr("This phrase is locked: unlock it before changing or deleting it."), lost.first());
		return;
	}
	// nor can a line be added where the timeline has no room for it
	if (fEnableAutoBreakdown)
	{
		QString line = NoRoomFor(newText);
		if (!line.isEmpty())
		{
			RefuseTextEdit(tr("No room in the timeline for this phrase: make room first "
							  "(move or shorten the phrases next to it)."), line);
			return;
		}
	}

	QString before = fDoc->SaveState();
	// a phrase deleted is its own undo step (Ctrl+Z gives it back first, with its timing);
	// the typing around it merges into one step, as before
	bool phraseDeleted = SpokenLines(newText).size() < SpokenLines(fDoc->fCurrentVoice->fText).size();
	fDoc->fCurrentVoice->fText = newText;
	if (fEnableAutoBreakdown)
		DoBreakdown(true); // only the lines that changed are broken down again: hand-made timing is kept
	static int serial = 0;
	static int textMerge = -1;
	static bool afterDelete = false;
	int voiceIndex = fDoc->fVoices.indexOf(fDoc->fCurrentVoice) % 100;
	if (phraseDeleted || afterDelete || fTextBreak || textMerge < 0 || textMerge % 100 != voiceIndex)
		textMerge = kMergeTextNew + 100 * (++serial % 1000) + voiceIndex;
	afterDelete = phraseDeleted;
	fPushingText = true;
	PushUndo(before, tr("Edit Text"), textMerge);
	fPushingText = false;
	fTextBreak = false;
	updateActions();
}

void MainWindow::onBreakdown()
{
	if (!fDoc || !fDoc->fCurrentVoice)
		return;

	// The Breakdown button redoes the whole voice from scratch: ask first if
	// that would throw away existing timing.
	if (!fDoc->fCurrentVoice->fPhrases.isEmpty())
	{
		QString text = tr("This will recompute the breakdown and timing of the whole voice.\n"
						  "Any timing adjusted by hand will be lost. Continue?");
		if (fDoc->fCurrentVoice->HasLockedPhrase())
			text += "\n\n" + tr("The padlocks of the phrases are removed too.");
		int res = QMessageBox::question(this, tr("Papagayo"), text, QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
		if (res != QMessageBox::Yes)
			return;
	}
	QString before = fDoc->SaveState();
	DoBreakdown(false);
	PushUndo(before, tr("Breakdown"));
	updateActions(); // (no more padlocks)
}

void MainWindow::DoBreakdown(bool keepExistingTiming)
{
	if (!fDoc || !fDoc->fCurrentVoice)
		return;

	LipsyncDoc::LoadDictionaries();
	fDoc->fDirty = true;
	int32 duration = AudioFrames();
	fDoc->fCurrentVoice->RunBreakdown(fDoc->fCurrentVoice->fLanguage, duration, keepExistingTiming);
	if (!keepExistingTiming)
		fDoc->fCurrentVoice->fSynchronized = false; // everything placed again: no padlock (new phrases)
	ui->waveformView->update();
}

void MainWindow::onExport()
{
	if (!fDoc || !fDoc->fCurrentVoice)
		return;

	QSettings settings;
	QString name = fDoc->fCurrentVoice->fName + tr(".dat");
	QDir dir(settings.value("default_dir", "").toString());
	name = dir.absoluteFilePath(name);
	QString filePath = QFileDialog::getSaveFileName(this,
													tr("Export"), name,
													tr("DAT files (*.dat)"));
	if (filePath.isEmpty())
		return;

	QFileInfo info(filePath);
	settings.setValue("default_dir", info.dir().absolutePath());

	if (!fDoc->fCurrentVoice->Export(filePath, fDoc))
	{
		QMessageBox::warning(this, tr("Papagayo"),
							 tr("Could not export the file:\n%1").arg(QDir::toNativeSeparators(filePath)),
							 QMessageBox::Ok);
	}
}

void MainWindow::RebuildVoiceList()
{
	if (fRebuildingList)
		return;

	fRebuildingList = true;
	ui->voiceList->clear();
	if (fDoc)
	{
		for (int i = 0; i < fDoc->fVoices.size(); i++)
		{
			ui->voiceList->addItem(fDoc->fVoices[i]->fName);
			QListWidgetItem *item = ui->voiceList->item(i);
			item->setFlags(item->flags() | Qt::ItemIsEditable);
		}
		if (fDoc->fCurrentVoice)
		{
			ui->voiceList->setCurrentItem(ui->voiceList->item(fDoc->fVoices.indexOf(fDoc->fCurrentVoice)));
		}
	}
	fRebuildingList = false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Undo/redo

void MainWindow::PushUndo(const QString &before, const QString &actionName, int mergeId)
{
	if (!fDoc || fApplyingUndo)
		return;

	QString after = fDoc->SaveState();
	if (after != before)
		fUndoStack->push(new DocStateCommand(this, before, after, actionName, mergeId));
	UpdateDirtyState();
}

void MainWindow::onDocumentEdited(const QString &before, const QString &actionName)
{
	// a word corrected in the waveform (right-click) also changes the spoken text
	if (fDoc && fDoc->fCurrentVoice && ui->voiceText->toPlainText() != fDoc->fCurrentVoice->fText)
	{
		QTextCursor cursor = ui->voiceText->textCursor();
		int position = cursor.position();
		int scroll = ui->voiceText->verticalScrollBar()->value();
		fApplyingUndo = true; // not an edit of the text: no new breakdown
		fEnableAutoBreakdown = false;
		ui->voiceText->setPlainText(fDoc->fCurrentVoice->fText);
		fEnableAutoBreakdown = true;
		fApplyingUndo = false;
		QTextCursor restored = ui->voiceText->textCursor(); // (the old cursor belonged to the old text)
		restored.setPosition(qMin(position, ui->voiceText->toPlainText().length()));
		ui->voiceText->setTextCursor(restored);
		ui->voiceText->verticalScrollBar()->setValue(scroll);
	}
	PushUndo(before, actionName);
}

void MainWindow::ApplyState(const QString &state)
{
	if (!fDoc)
		return;

	int32 oldFps = fDoc->Fps();
	fApplyingUndo = true;

	ui->waveformView->CancelDrag(); // it must not keep pointers to the old phrases/words
	fDoc->RestoreState(state);

	if (fDoc->Fps() != oldFps)
	{
		ui->fpsEdit->setText(QString::number(fDoc->Fps()));
		fDefaultFps = fDoc->Fps();
		ui->waveformView->SetDocument(NULL);
		ui->waveformView->SetDocument(fDoc);
	}

	RebuildVoiceList();
	if (fDoc->fCurrentVoice)
	{
		if (ui->voiceName->text() != fDoc->fCurrentVoice->fName)
			ui->voiceName->setText(fDoc->fCurrentVoice->fName);
		if (ui->voiceText->toPlainText() != fDoc->fCurrentVoice->fText)
		{
			fEnableAutoBreakdown = false;
			ui->voiceText->setPlainText(fDoc->fCurrentVoice->fText);
			fEnableAutoBreakdown = true;
		}
	}

	fApplyingUndo = false;
	ui->waveformView->update();
	ui->mouthView->update();
	updateActions();
	UpdateDirtyState();
}

void MainWindow::UpdateDirtyState()
{
	if (!fDoc)
	{
		setWindowModified(false);
		return;
	}
	// back at the last saved state = not modified (a document that was never
	// saved, e.g. created from an audio file, always counts as modified)
	fDoc->fDirty = !fUndoStack->isClean() || fDoc->fPath.isEmpty() || fPlayRegionDirty || fAudioRelinked;
	setWindowModified(fDoc->fDirty);
}

void MainWindow::SetDocumentTitle()
{
	// "[*]" shows a star in the title bar while there are unsaved changes
	if (fDoc && !fDoc->fPath.isEmpty())
		setWindowTitle(tr("Papagayo") + " - " + QFileInfo(fDoc->fPath).fileName() + "[*]");
	else if (fDoc)
		setWindowTitle(tr("Papagayo") + " - " + tr("Untitled") + "[*]");
	else
		setWindowTitle(tr("Papagayo"));
}

void MainWindow::onEditCut()
{
	QWidget *w = QApplication::focusWidget();
	if (w && w->metaObject()->indexOfMethod("cut()") >= 0) // text fields only
		QMetaObject::invokeMethod(w, "cut");
}

void MainWindow::onEditCopy()
{
	QWidget *w = QApplication::focusWidget();
	if (w && w->metaObject()->indexOfMethod("copy()") >= 0) // text fields only
		QMetaObject::invokeMethod(w, "copy");
}

void MainWindow::onEditPaste()
{
	QWidget *w = QApplication::focusWidget();
	if (w && w->metaObject()->indexOfMethod("paste()") >= 0) // text fields only
		QMetaObject::invokeMethod(w, "paste");
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Language of the current voice

void MainWindow::ShowCurrentVoiceLanguage()
{
	if (!fDoc || !fDoc->fCurrentVoice)
		return;
	int index = ui->languageChoice->findData(fDoc->fCurrentVoice->fLanguage);
	if (index >= 0 && index != ui->languageChoice->currentIndex())
		ui->languageChoice->setCurrentIndex(index); // (activated() is only sent for user choices)
}

void MainWindow::onLanguageChanged(int index)
{
	QString language = ui->languageChoice->itemData(index).toString();
	fDefaultLanguage = language; // new voices and new documents will use it too
	if (!fDoc || !fDoc->fCurrentVoice || fApplyingUndo || language == fDoc->fCurrentVoice->fLanguage)
		return;

	// break the words down again in the new language, keeping the timing
	QString before = fDoc->SaveState();
	LipsyncDoc::LoadDictionaries();
	fDoc->fCurrentVoice->fLanguage = language;
	fDoc->fCurrentVoice->RebreakWords();
	ui->waveformView->update();
	ui->mouthView->update();
	PushUndo(before, tr("Change Language"));
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Playback tools

void MainWindow::onSpeedChanged(int index)
{
	ui->waveformView->SetSpeed(fSpeedChoice->itemData(index).toDouble());
	if (index >= 0 && index < 4)
		fActSpeed[index]->setChecked(true);
}

void MainWindow::onPlayRegionChanged()
{
	// the In/Out points are saved in the file and are part of the undo history
	// (the "modified" state follows the undo stack)
	updateActions();
}

void MainWindow::onPlayStateChanged()
{
	bool playing = ui->waveformView->State() == WaveformView::Playing;
	bool paused = ui->waveformView->IsUserPaused();
	// Pause stays available (and shown pressed) while paused: pressing it again resumes
	fActPause->setEnabled(fDoc && (playing || paused));
	fActPause->setChecked(fDoc && paused);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Personal dictionary

// Right-click on a phrase > Synchronize This Phrase With the Sound: the same listening, but
// only on the sound between the phrase before it and the phrase after it, and only this
// phrase is placed again (the others, locked or not, do not move).
void MainWindow::SyncPhrase(LipsyncPhrase *phrase)
{
	if (!fDoc || !fDoc->fCurrentVoice || !fDoc->fCurrentVoice->fPhrases.contains(phrase))
		return;
	fSyncOnly = phrase;
	onAutoSync();
	fSyncOnly = nullptr;
}

void MainWindow::onAutoSync()
{
	if (!fDoc || !fDoc->fCurrentVoice || !fDoc->GetAudioExtractor())
		return;
	LipsyncVoice *voice = fDoc->fCurrentVoice;
	LipsyncPhrase *only = (fSyncOnly && voice->fPhrases.contains(fSyncOnly)) ? fSyncOnly : nullptr;
	const QString title = only ? tr("Synchronize This Phrase With the Sound") : tr("Automatic Synchronization");
	const QString language = voice->fLanguage;
	if (!AutoSync::Supported(language))
	{
		QMessageBox::information(this, title, tr("Automatic synchronization listens to English, French, Spanish and Italian."));
		return;
	}
	if (only && only->fLocked)
	{
		QMessageBox::information(this, title, tr("This phrase is locked: unlock it before changing or deleting it."));
		return;
	}
	if (!only && voice->HasLockedPhrase())
	{
		QMessageBox::information(this, title, tr("Some phrases are locked: synchronization is no longer possible.\n"
												 "Unlock them (right-click on a phrase, or Edit menu), or use Breakdown."));
		return;
	}
	if (!QFileInfo::exists(AutoSync::HelperPath()))
	{
		QMessageBox::warning(this, title, tr("The listening program is missing:\n%1\n\n"
											 "It comes with Papagayo, in its \"vosk\" folder.")
							 .arg(QDir::toNativeSeparators(AutoSync::HelperPath())));
		return;
	}
	// what will be placed again: the timing done so far is replaced (unless nothing was placed yet)
	if (!voice->fPhrases.isEmpty() && QSettings().value("askBeforeAutoSync", true).toBool())
	{
		bool inSelection = fDoc->fInFrame >= 0 || fDoc->fOutFrame >= 0;
		QMessageBox box(QMessageBox::Warning, title,
						(only ? tr("Automatic synchronization will place again the phrase \"%1\", with its words and mouths, "
								   "between the phrases next to it. The other phrases do not move.").arg(only->fText)
						 : inSelection ? tr("Automatic synchronization will place again the phrases of the In/Out selection, "
										  "with their words and mouths.")
									 : tr("Automatic synchronization will place again all the phrases of the voice \"%1\", "
										  "with their words and mouths.").arg(voice->fName))
							+ "\n\n" + tr("The timing done so far will be replaced. Ctrl+Z can undo it afterwards.")
							+ "\n\n" + tr("Continue?"),
						QMessageBox::NoButton, this);
		QPushButton *go = box.addButton(tr("Synchronize"), QMessageBox::AcceptRole);
		box.addButton(QMessageBox::Cancel);
		box.setDefaultButton(go);
		QCheckBox *dontAsk = new QCheckBox(tr("Don't ask again (Edit menu: Ask Before Synchronizing)"), &box);
		box.setCheckBox(dontAsk);
		// above it, the choice of isolating the voice (QMessageBox has room for one check box: both
		// go into a small panel at its place)
		QCheckBox *isolate = new QCheckBox(tr("Isolate the voice first (song with music; takes a while the first time)"));
		isolate->setObjectName("isolateVoiceCheckBox");
		isolate->setChecked(QSettings().value("isolateVoice", false).toBool());
		if (QGridLayout *grid = qobject_cast<QGridLayout *>(box.layout()))
		{
			int at = grid->indexOf(dontAsk), row, column, rows, columns;
			if (at >= 0)
			{
				grid->getItemPosition(at, &row, &column, &rows, &columns);
				grid->removeWidget(dontAsk);
				QWidget *panel = new QWidget(&box);
				QVBoxLayout *both = new QVBoxLayout(panel);
				both->setContentsMargins(0, 0, 0, 0);
				both->addWidget(isolate);
				both->addWidget(dontAsk);
				grid->addWidget(panel, row, column, rows, columns);
			}
		}
		if (!isolate->parent())
			delete isolate; // (no room found: the Edit menu still has the choice)
		else
			connect(isolate, &QCheckBox::toggled, this, [](bool on) { QSettings().setValue("isolateVoice", on); });
		box.exec();
		if (box.clickedButton() != go)
			return;
		if (dontAsk->isChecked())
			QSettings().setValue("askBeforeAutoSync", false);
	}
	if (AutoSync::InstalledModel(language).isEmpty() && !AutoSync::GetModel(this, language))
		return;
	QString model = AutoSync::InstalledModel(language);
	if (model.isEmpty())
		return;
	const bool isolateVoice = QSettings().value("isolateVoice", false).toBool();
	if (isolateVoice)
	{
		if (!QFileInfo::exists(VoiceIsolator::HelperPath()))
		{
			QMessageBox::warning(this, title, tr("The voice isolation program is missing:\n%1\n\n"
												 "It comes with Papagayo, in its \"vocals\" folder.")
								 .arg(QDir::toNativeSeparators(VoiceIsolator::HelperPath())));
			return;
		}
		if (VoiceIsolator::InstalledModel().isEmpty() && !VoiceIsolator::GetModel(this))
			return;
	}

	// the phrases: broken down first if needed (one undo step for everything below)
	QString before = fDoc->SaveState();
	if (voice->fPhrases.isEmpty())
		DoBreakdown(false);
	const int fps = fDoc->Fps();
	const double duration = fDoc->GetAudioExtractor()->Duration();
	const int lastFrame = qMax(0, (int)qFloor(duration * fps) - 1);
	// with an In/Out selection: only the phrases in it, and only that piece of the sound
	double t0 = 0, t1 = duration;
	QList<LipsyncPhrase *> phrases;
	bool selection = fDoc->fInFrame >= 0 || fDoc->fOutFrame >= 0;
	int inFrame = fDoc->fInFrame >= 0 ? fDoc->fInFrame : 0;
	int outFrame = fDoc->fOutFrame >= 0 ? fDoc->fOutFrame : lastFrame;
	int placeUpTo = lastFrame; // the last frame the words may use
	if (only)
	{ // one phrase: the sound between its neighbours
		selection = true;
		int id = voice->fPhrases.indexOf(only);
		inFrame = (id > 0) ? voice->fPhrases[id - 1]->fEndFrame + 1 : 0;
		outFrame = (id < voice->fPhrases.size() - 1) ? voice->fPhrases[id + 1]->fStartFrame - 1 : lastFrame;
		outFrame = qMin(outFrame, lastFrame);
		placeUpTo = outFrame;
		if (outFrame - inFrame + 1 < only->fWords.size())
		{
			ApplyState(before);
			QMessageBox::information(this, title, tr("No room in the timeline for this phrase: make room first "
													 "(move or shorten the phrases next to it)."));
			return;
		}
		phrases << only;
	}
	else
		for (LipsyncPhrase *p : voice->fPhrases)
		{
			if (p->fWords.isEmpty())
				continue;
			if (selection && (p->fEndFrame < inFrame || p->fStartFrame > outFrame))
				continue;
			phrases << p;
		}
	if (phrases.isEmpty())
	{
		ApplyState(before);
		QMessageBox::information(this, title, selection ? tr("There is no phrase in the selection.")
														: tr("There is no text to synchronize."));
		return;
	}
	if (selection)
	{
		t0 = (double)inFrame / fps;
		t1 = qMin(duration, (double)(outFrame + 1) / fps);
	}
	QStringList textWords;
	QVector<int> phraseOf;
	for (int i = 0; i < phrases.size(); i++)
		for (LipsyncWord *w : phrases[i]->fWords)
		{
			textWords << w->fText;
			phraseOf << i;
		}

	ui->waveformView->Stop();
	QString error;
	QVector<qint16> sound;
	if (isolateVoice)
	{
		// the voice alone (the project keeps the song): the words and the pauses are clearer
		QVector<float> alone;
		if (!VoiceIsolator::Voice(this, fDoc->GetAudioExtractor(), fDoc->AudioPath(), &alone, &error))
		{
			ApplyState(before);
			if (!error.isEmpty())
				QMessageBox::warning(this, title, error);
			return;
		}
		sound = AutoSync::Sound16k(alone.constData(), alone.size() / 2, 2, 44100, t0, t1);
	}
	else
		sound = AutoSync::Sound16k(fDoc->GetAudioExtractor(), t0, t1);
	QVector<AutoSync::HeardWord> heard;
	// Vosk listens for the words of every voice of the project: the lines of the other voices are
	// then heard as their own words, and left aside by the matching below (instead of being
	// mistaken for words of this voice)
	QStringList listenFor = textWords;
	for (LipsyncVoice *other : fDoc->fVoices)
		if (other != voice)
			listenFor << other->fText.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
	if (!AutoSync::Listen(this, model, sound, AutoSync::Grammar(listenFor), &heard, &error))
	{
		ApplyState(before);
		if (!error.isEmpty())
			QMessageBox::warning(this, title, error);
		return;
	}
	QVector<AutoSync::WordTiming> timing = AutoSync::Align(textWords, heard, AutoSync::Envelope(sound), t1 - t0, phraseOf);
	AutoSync::Apply(phrases, timing, t0, fps, placeUpTo);
	voice->fSynchronized = true; // its phrases can now be locked
	fDoc->fDirty = true;
	PushUndo(before, only ? tr("Synchronize This Phrase") : tr("Synchronize With the Sound"));
	ui->waveformView->update();
	ui->mouthView->update();
	updateActions();
	UpdateDirtyState();

	int guessed = 0;
	for (const AutoSync::WordTiming &t : timing)
		if (t.guessed)
			guessed++;
	int found = timing.size() - guessed;
	QString text;
	if (found == 0)
		text = tr("No word of the text was recognized in the sound: the words were spread over the sound, "
				  "to be placed by hand.\n\nCheck the language of the voice (bottom left). "
				  "With music, isolating the voice first gives much better results "
				  "(Edit menu: Isolate the Voice Before Synchronizing).");
	else
	{
		text = tr("%1 words out of %2 were recognized and placed on the sound.").arg(found).arg(timing.size());
		if (guessed > 0)
			text += "\n\n" + tr("%1 words were not recognized: they are placed between their neighbours "
								 "and outlined in red in the waveform, for you to check.").arg(guessed);
	}
	text += "\n\n" + (only ? tr("Ctrl+Z undoes it.") : tr("Ctrl+Z undoes the whole synchronization."));
	QMessageBox::information(this, title, text);
}

void MainWindow::onPersonalDictionary()
{
	QString language = (fDoc && fDoc->fCurrentVoice) ? fDoc->fCurrentVoice->fLanguage : fDefaultLanguage;
	PersonalDictionaryDialog dialog(language, this);
	if (dialog.exec() != QDialog::Accepted || !fDoc || !dialog.ApplyToProject())
		return;

	// apply the new or changed words to the open project (one undo step)
	QList<PersonalDictionary::Entry> changed = dialog.ChangedEntries();
	if (changed.isEmpty())
		return;
	QString before = fDoc->SaveState();
	int32 count = 0;
	for (int i = 0; i < changed.size(); i++)
		count += fDoc->ApplyPersonalWord(changed.at(i).language, changed.at(i).word);
	ui->waveformView->update();
	ui->mouthView->update();
	PushUndo(before, tr("Personal Dictionary"));
	if (count > 0)
		statusBar()->showMessage(tr("%1 word(s) of the project updated from the personal dictionary.").arg(count), 6000);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// File menu: Close, Open Recent

static const int kMaxRecentFiles = 10;

void MainWindow::CloseDocument()
{
	fUndoStack->clear();
	fPlayRegionDirty = false;
	fAudioRelinked = false;
	ui->waveformView->SetDocument(NULL);
	ui->mouthView->SetDocument(NULL);
	if (fDoc)
	{
		delete fDoc;
		fDoc = NULL;
	}
	RebuildVoiceList();
	fApplyingUndo = true; // emptying the fields is not an edit
	ui->voiceName->clear();
	fEnableAutoBreakdown = false;
	ui->voiceText->clear();
	fEnableAutoBreakdown = true;
	ui->fpsEdit->setText(QString::number(fDefaultFps));
	fApplyingUndo = false;
	SetDocumentTitle();
	UpdateDirtyState();
	updateActions();
}

void MainWindow::onFileClose()
{
	if (!fDoc || !IsOKToCloseDocument()) // asks to save the changes, if any
		return;
	CloseDocument();
}

// at startup (main): "Open the last project?", for the most recent project that is still there
QString MainWindow::LastProject() const
{
	for (const QString &f : QSettings().value("recentFiles").toStringList())
		if (f.endsWith(".pgo", Qt::CaseInsensitive) && QFileInfo(f).isFile())
			return f;
	return QString();
}

void MainWindow::OfferLastProject()
{
	if (!QSettings().value("offerLastProject", true).toBool() || fDoc)
		return;
	QString last = LastProject();
	if (last.isEmpty())
		return;
	QMessageBox box(QMessageBox::Question, tr("Papagayo"),
					tr("Open the last project?\n\n%1").arg(QFileInfo(last).completeBaseName()), QMessageBox::Yes | QMessageBox::No, this);
	box.setObjectName("openLastQuestion");
	box.setInformativeText(QDir::toNativeSeparators(last));
	box.setDefaultButton(QMessageBox::Yes);
	QCheckBox *dontAsk = new QCheckBox(tr("Don't ask again (File menu: Offer the Last Project at Startup)"), &box);
	box.setCheckBox(dontAsk);
	int answer = box.exec();
	if (dontAsk->isChecked())
	{
		QSettings().setValue("offerLastProject", false);
		fActOfferLast->setChecked(false);
	}
	if (answer == QMessageBox::Yes)
		OpenFile(last);
}

void MainWindow::AddRecentFile(const QString &path)
{
	if (path.isEmpty())
		return;
	QString full = QFileInfo(path).absoluteFilePath();
	QSettings settings;
	QStringList recent = settings.value("recentFiles").toStringList();
	for (int i = recent.size() - 1; i >= 0; i--)
	{ // no duplicate (Windows paths ignore case)
		if (QFileInfo(recent.at(i)).absoluteFilePath().compare(full, Qt::CaseInsensitive) == 0)
			recent.removeAt(i);
	}
	recent.prepend(full);
	while (recent.size() > kMaxRecentFiles)
		recent.removeLast();
	settings.setValue("recentFiles", recent);
}

void MainWindow::onRecentMenu()
{
	fRecentMenu->clear();
	QStringList recent = QSettings().value("recentFiles").toStringList();
	for (int i = 0; i < recent.size(); i++)
	{
		QFileInfo info(recent.at(i));
		QString label = QString("&%1  %2").arg((i + 1) % 10).arg(info.fileName());
		if (!info.exists())
			label += "  " + tr("(missing)");
		QAction *action = fRecentMenu->addAction(label);
		action->setData(recent.at(i));
		action->setToolTip(QDir::toNativeSeparators(recent.at(i)));
		action->setStatusTip(QDir::toNativeSeparators(recent.at(i)));
		action->setEnabled(info.exists());
		connect(action, SIGNAL(triggered()), this, SLOT(onOpenRecent()));
	}
	if (recent.isEmpty())
		fRecentMenu->addAction(tr("(empty)"))->setEnabled(false);
	fRecentMenu->setToolTipsVisible(true);
	fRecentMenu->addSeparator();
	QAction *clear = fRecentMenu->addAction(tr("Clear List"));
	clear->setEnabled(!recent.isEmpty());
	connect(clear, SIGNAL(triggered()), this, SLOT(onClearRecent()));
}

void MainWindow::onOpenRecent()
{
	QAction *action = qobject_cast<QAction *>(sender());
	if (!action)
		return;
	QString path = action->data().toString();
	if (!QFileInfo::exists(path))
	{
		QMessageBox::warning(this, tr("Papagayo"), tr("This file no longer exists:\n%1").arg(QDir::toNativeSeparators(path)));
		return;
	}
	if (!IsOKToCloseDocument())
		return;
	OpenFile(path);
}

void MainWindow::onClearRecent()
{
	QSettings().setValue("recentFiles", QStringList());
}


// Looks for a moved audio file next to the project: in the project's folder,
// in its subfolders and in the folder above it.
static QString FindMovedAudio(const QString &oldPath, const QString &projectPath)
{
	QString name = oldPath;
	int cut = qMax(name.lastIndexOf('/'), name.lastIndexOf('\\'));
	if (cut >= 0)
		name = name.mid(cut + 1);
	if (name.isEmpty())
		return QString();

	QDir projectDir = QFileInfo(projectPath).absoluteDir();
	QStringList dirs;
	dirs << projectDir.absolutePath();
	const QStringList subDirs = projectDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
	for (const QString &sub : subDirs)
		dirs << projectDir.absoluteFilePath(sub);
	QDir parent = projectDir;
	if (parent.cdUp())
		dirs << parent.absolutePath();

	for (const QString &d : dirs)
	{
		QDir dir(d);
		// same name, ignoring upper/lower case
		const QStringList found = dir.entryList(QStringList() << name, QDir::Files);
		if (!found.isEmpty())
			return dir.absoluteFilePath(found.first());
	}
	return QString();
}

// Called when a project's audio file is missing.
// Returns 1 if a new audio file was linked, -1 if the user cancelled.
int MainWindow::LocateMissingAudio(LipsyncDoc *doc)
{
	const QString oldPath = doc->AudioPath();
	const int oldFrames = doc->Duration();
	QString candidate = FindMovedAudio(oldPath, doc->fPath);

	while (true)
	{
		QString newPath;
		if (!candidate.isEmpty())
		{
			QMessageBox box(QMessageBox::Question, tr("Papagayo"),
							tr("The audio file of this project was not found:\n%1\n\n"
							   "A file with the same name was found here:\n%2\n\n"
							   "Use this file?")
								.arg(QDir::toNativeSeparators(oldPath), QDir::toNativeSeparators(candidate)),
							QMessageBox::NoButton, this);
			QPushButton *use = box.addButton(tr("Use This File"), QMessageBox::AcceptRole);
			QPushButton *other = box.addButton(tr("Locate Another..."), QMessageBox::ActionRole);
			box.addButton(QMessageBox::Cancel);
			box.setDefaultButton(use);
			box.exec();
			if (box.clickedButton() == use)
				newPath = candidate;
			else if (box.clickedButton() != other)
				return -1;
		}
		else
		{
			QMessageBox box(QMessageBox::Warning, tr("Papagayo"),
							tr("The audio file of this project was not found:\n%1\n\n"
							   "It may have been moved, renamed or deleted. Do you want to locate it?")
								.arg(QDir::toNativeSeparators(oldPath)),
							QMessageBox::NoButton, this);
			QPushButton *locate = box.addButton(tr("Locate..."), QMessageBox::AcceptRole);
			box.addButton(QMessageBox::Cancel);
			box.setDefaultButton(locate);
			box.exec();
			if (box.clickedButton() != locate)
				return -1;
		}

		if (newPath.isEmpty())
		{
			QString name = oldPath.mid(qMax(oldPath.lastIndexOf('/'), oldPath.lastIndexOf('\\')) + 1);
			QString start = QFileInfo(doc->fPath).absoluteDir().absoluteFilePath(name);
			newPath = QFileDialog::getOpenFileName(this, tr("Locate the audio file"), start,
												   tr("Audio files (*.wav *.aif *.aiff *.mp3);;All files (*)"));
			if (newPath.isEmpty())
			{
				candidate.clear(); // back to the "Locate..." question
				continue;
			}
		}

		doc->OpenAudio(newPath);
		if (doc->GetAudioPlayer() == NULL || doc->GetAudioExtractor() == NULL)
		{
			QMessageBox::warning(this, tr("Papagayo"),
								 tr("Error opening audio file.\nPapagayo can read WAV, AIFF and MP3 files."));
			candidate.clear();
			continue;
		}

		// a different sound (other length) would not match the timing
		int newFrames = doc->Duration();
		if (oldFrames > 0 && qAbs(newFrames - oldFrames) > 1)
		{
			int res = QMessageBox::warning(this, tr("Papagayo"),
						tr("This audio file does not have the same length as the original one "
						   "(%1 frames instead of %2).\nThe timing may no longer match the sound.\n\n"
						   "Use it anyway?").arg(newFrames).arg(oldFrames),
						QMessageBox::Yes | QMessageBox::No);
			if (res != QMessageBox::Yes)
			{
				candidate.clear();
				continue;
			}
		}
		return 1;
	}
}

// Opens the folder of the project (or of its sound, if it was never saved) in
// the file explorer; on Windows the project file is selected in it.
void MainWindow::onOpenProjectFolder()
{
	if (!fDoc)
		return;
	QString file = !fDoc->fPath.isEmpty() ? fDoc->fPath : fDoc->AudioPath();
	QFileInfo info(file);
	QString folder = info.absolutePath();
	if (file.isEmpty() || !QDir(folder).exists())
	{
		QMessageBox::information(this, tr("Papagayo"), tr("This project has no folder yet: save it first."));
		return;
	}
#ifdef Q_OS_WIN
	if (info.exists())
	{
		// explorer.exe needs exactly:  /select,"C:\path\to\file.pgo"
		// (passed as a normal argument, Qt puts quotes around all of it,
		// explorer does not understand it and opens "Documents" instead)
		QProcess explorer;
		explorer.setProgram("explorer.exe");
		explorer.setNativeArguments(QString("/select,\"%1\"").arg(QDir::toNativeSeparators(info.absoluteFilePath())));
		if (explorer.startDetached())
			return;
	}
#endif
	QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
}
