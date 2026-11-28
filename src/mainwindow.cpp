#include <QtWidgets>

#include "mainwindow.h"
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

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Undo/redo: each step stores the document state before and after the change
// (see LipsyncDoc::SaveState). Consecutive edits of the same kind (typing in the
// text box, renaming a voice, typing a frame rate) are merged into one step.

enum
{
	kMergeText = 1000,	// + voice index
	kMergeName = 2000	// + voice index
};

// the version number, given by Papagayo.pro (PAPAGAYO_VERSION)
#define PG_STRINGIFY2(x) #x
#define PG_STRINGIFY(x) PG_STRINGIFY2(x)
static QString PapagayoVersion()
{
#ifdef PAPAGAYO_VERSION_NUMBER
	return QString(PG_STRINGIFY(PAPAGAYO_VERSION_NUMBER));
#else
	return QString("2.1");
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
	fSpeedChoice->setToolTip(tr("Playback speed"));
	fSpeedChoice->setFocusPolicy(Qt::NoFocus); // the space bar must stay for Play/Stop
	fSpeedChoice->addItem(QString::fromUtf8("1×"), 1.0);
	fSpeedChoice->addItem(QString::fromUtf8("¾×"), 0.75);
	fSpeedChoice->addItem(QString::fromUtf8("½×"), 0.5);
	fSpeedChoice->addItem(QString::fromUtf8("¼×"), 0.25);
	connect(fSpeedChoice, SIGNAL(activated(int)), this, SLOT(onSpeedChanged(int)));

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
	ui->mainToolBar->setStyleSheet(
		"QToolBar::separator { background: #a8a8a8; width: 1px; margin: 5px 7px; }"
		// every button keeps the same size in all states, so that switching
		// Loop on or off does not shift the buttons that follow it
		"QToolButton { border: 1px solid transparent; border-radius: 3px; padding: 2px; background: transparent; }"
		"QToolButton:hover { background: #e8f0fb; border-color: #a9c4e8; }"
		"QToolButton:pressed { background: #d4e3f7; border-color: #7fa6db; }"
		"QToolButton:checked { background: #dff3e4; border-color: #34a853; }"
		"QToolButton:checked:hover { background: #cdebd5; }"
		"QToolButton#pauseButton:checked { background: #fdebd8; border-color: #f3851e; }"	// paused: orange frame
		"QToolButton#pauseButton:checked:hover { background: #fbdcbd; }");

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
	playMenu->addAction(fActLoop);
	playMenu->addAction(fActClearRegion);
	QMenu *viewMenu = new QMenu(tr("View"), this);
	fViewMenu = viewMenu;
	viewMenu->addAction(ui->actionZoomIn);
	viewMenu->addAction(ui->actionZoomOut);
	viewMenu->addAction(ui->actionAutoZoom);
	viewMenu->addAction(fActFit);
	viewMenu->addAction(fActZoomSel);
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
	// the tutorial (F1)
	fHelpWindow = nullptr;
	fActTutorial = new QAction(this);
	fActTutorial->setObjectName("actionTutorial");
	fActTutorial->setShortcut(QKeySequence::HelpContents);
	connect(fActTutorial, &QAction::triggered, this, [this]() {
		if (!fHelpWindow)
			fHelpWindow = new HelpWindow(this);
		fHelpWindow->ShowChapter();
	});
	ui->menuHelp->insertAction(ui->actionAbout_Papagayo, fActTutorial);
	ui->menuHelp->insertSeparator(ui->actionAbout_Papagayo);
	ui->menuBar->insertMenu(ui->menuHelp->menuAction(), viewMenu);
	ui->menuBar->insertMenu(ui->menuHelp->menuAction(), playMenu);

	connect(fActStart, SIGNAL(triggered()), ui->waveformView, SLOT(GoToStart()));
	connect(fActPause, SIGNAL(triggered()), ui->waveformView, SLOT(TogglePause())); // pressed again: resumes
	connect(fActEnd, SIGNAL(triggered()), ui->waveformView, SLOT(GoToEnd()));
	connect(fActLoop, SIGNAL(toggled(bool)), ui->waveformView, SLOT(SetLoop(bool)));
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
	ui->centralWidget->setStyleSheet(
		"QGroupBox { border: 1px solid #4a78b5; border-radius: 5px; margin-top: 0.9em; padding-top: 6px; }"
		"QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 9px; padding: 0 4px; color: #2a4f86; }"
		"QScrollArea#scrollArea { border: 1px solid #4a78b5; border-radius: 3px; }"
		"QFrame#frame { border: 1px solid #4a78b5; border-radius: 3px; background: white; }");
	ui->fpsEdit->setValidator(new QIntValidator(1, 120));

	connect(ui->actionZoomIn, SIGNAL(triggered()), ui->waveformView, SLOT(onZoomIn()));
	connect(ui->actionZoomOut, SIGNAL(triggered()), ui->waveformView, SLOT(onZoomOut()));
	connect(ui->actionAutoZoom, SIGNAL(triggered()), ui->waveformView, SLOT(onAutoZoom()));
	// the frame rate is applied when the field is validated (Enter, or leaving the
	// field), not on every key: typing "40" must not go through 4 fps
	connect(ui->fpsEdit, SIGNAL(editingFinished()), this, SLOT(onFpsEdited()));
	connect(ui->waveformView, SIGNAL(frameChanged(int)), ui->mouthView, SLOT(onFrameChanged(int)));
	connect(ui->waveformView, SIGNAL(documentEdited(QString,QString)), this, SLOT(onDocumentEdited(QString,QString)));

	RestoreSettings();
	RetranslateTexts();
	updateActions();
}

// texts set by the code (the ones of the .ui file are done by retranslateUi);
// called again when the language of the interface changes
void MainWindow::RetranslateTexts()
{
	// (retranslateUi also puts back the shortcuts of the .ui file: keep ours)
	ui->actionUndo->setShortcut(QKeySequence()); // replaced by the undo action of the history
	ui->actionZoomIn->setShortcut(QKeySequence::ZoomIn);
	ui->actionZoomOut->setShortcut(QKeySequence::ZoomOut);
	ui->menuEdit->setTitle(tr("Edit"));
	fAskMoveAction->setText(tr("Ask Before Moving a Phrase"));
	fActAutoSave->setText(tr("Auto-Save Every 5 Minutes"));
	fDictionaryAction->setText(tr("Personal Dictionary..."));
	fActStart->setText(tr("Go to Start"));
	fActPause->setText(tr("Pause"));
	fActEnd->setText(tr("Go to End"));
	fActLoop->setText(tr("Loop Selection"));
	fActToggle->setText(tr("Play / Pause"));
	fActFit->setText(tr("Whole Waveform"));
	fActGoIn->setText(tr("Go to In Point"));
	fActGoIn->setToolTip(tr("Move the cursor to the In point (Shift+I)"));
	fActGoOut->setText(tr("Go to Out Point"));
	fActGoOut->setToolTip(tr("Move the cursor to the Out point (Shift+O)"));
	fActOpenFolder->setText(tr("Open Project Folder"));
	fActOpenFolder->setToolTip(tr("Open the folder of the project in the file explorer"));
	fActZoomSel->setText(tr("Zoom to Selection"));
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
	fSpeedChoice->setToolTip(tr("Playback speed"));
	fPlayMenu->setTitle(tr("Playback"));
	fViewMenu->setTitle(tr("View"));
	fRecentMenu->setTitle(tr("Open Recent"));
	fActClose->setText(tr("Close"));
	fInterfaceMenu->setTitle(tr("Interface Language"));
	fActTutorial->setText(tr("Tutorial"));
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

void MainWindow::changeEvent(QEvent *event)
{
	if (event->type() == QEvent::LanguageChange)
	{
		ui->retranslateUi(this);
		RetranslateTexts();
	}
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
	}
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

		ui->voiceName->setEnabled(true);
		ui->voiceText->setEnabled(true);
		ui->languageChoice->setEnabled(fDoc->fCurrentVoice != NULL);
		ui->breakdownButton->setEnabled(fDoc->fCurrentVoice && !fDoc->fCurrentVoice->fText.isEmpty());
		ui->exportChoice->setEnabled(true);
		ui->exportButton->setEnabled(fDoc->fCurrentVoice && !fDoc->fCurrentVoice->fText.isEmpty());
		ui->fpsEdit->setEnabled(true);
		ui->voiceList->setEnabled(true);
		ui->newVoiceButton->setEnabled(true);
		ui->deleteVoiceButton->setEnabled(fDoc->fCurrentVoice && fDoc->fVoices.size() > 1);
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

		ui->voiceName->setEnabled(false);
		ui->voiceText->setEnabled(false);
		ui->languageChoice->setEnabled(false);
		ui->breakdownButton->setEnabled(false);
		ui->exportChoice->setEnabled(false);
		ui->exportButton->setEnabled(false);
		ui->fpsEdit->setEnabled(false);
		ui->voiceList->setEnabled(false);
		ui->newVoiceButton->setEnabled(false);
		ui->deleteVoiceButton->setEnabled(false);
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
			"<br>%3<br>%4"
			"<br><font size=-1>%5</font>"
			"<br><font size=-1>%6</font>"
			"<br><font size=-1>%7</font>"
			"<br><font size=-1>%8</font></center>")
		.arg(tr("Version: %1").arg(PapagayoVersion()), tr("License: GPLv3"),
			 tr("A lip-sync tool for use with %1").arg("<a href=\"http://anime.smithmicro.com/\">Anime Studio Pro</a>"),
			 tr("(formerly %1)").arg("<a href=\"http://www.lostmarble.com\">Lost Marble's Moho</a>"),
			 tr("This software uses the Carnegie Mellon %1").arg("<a href=\"http://www.speech.cs.cmu.edu/cgi-bin/cmudict\">Pronouncing Dictionary</a>"),
			 tr("Spanish pronunciation code provided by %1").arg("<a href=\"http://www-personal.monash.edu.au/~myless/catnap/index.html\">Myles Strous</a>"),
			 tr("3D mouth shapes provided by %1").arg("<a href=\"http://www.garycmartin.com\">Gary C. Martin</a>"),
			 tr("Some icons provided by %1").arg("<a href=\"http://glyphicons.com\">GLYPHICONS.com</a>"))
		.arg(tr("Version %1: %2").arg(PapagayoVersion(), QString::fromUtf8("St\u00e9phan Lemaire")) + " &copy; 2026");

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
}

void MainWindow::onDeleteVoice()
{
	if (!fDoc || fDoc->fVoices.size() < 2 || fDoc->fCurrentVoice == NULL)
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
		QString before = fDoc->SaveState();
		fDoc->fCurrentVoice = fDoc->fVoices[id];
		if (fDoc->fCurrentVoice)
		{
			fDoc->fCurrentVoice->fName = item->text();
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

void MainWindow::onVoiceTextChanged()
{
	if (!fDoc || !fDoc->fCurrentVoice || fApplyingUndo)
		return;

	QString before = fDoc->SaveState();
	fDoc->fCurrentVoice->fText = ui->voiceText->toPlainText();
	if (fEnableAutoBreakdown)
		DoBreakdown(true); // only the lines that changed are broken down again: hand-made timing is kept
	PushUndo(before, tr("Edit Text"), kMergeText + fDoc->fVoices.indexOf(fDoc->fCurrentVoice));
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
		int res = QMessageBox::question(this, tr("Papagayo"),
				tr("This will recompute the breakdown and timing of the whole voice.\n"
				   "Any timing adjusted by hand will be lost. Continue?"),
				QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
		if (res != QMessageBox::Yes)
			return;
	}
	QString before = fDoc->SaveState();
	DoBreakdown(false);
	PushUndo(before, tr("Breakdown"));
}

void MainWindow::DoBreakdown(bool keepExistingTiming)
{
	if (!fDoc || !fDoc->fCurrentVoice)
		return;

	LipsyncDoc::LoadDictionaries();
	fDoc->fDirty = true;
	int32 duration = fDoc->Fps() * 10;
	if (fDoc->GetAudioExtractor())
	{
		real f = fDoc->GetAudioExtractor()->Duration();
		f *= fDoc->Fps();
		duration = PG_ROUND(f);
	}
	fDoc->fCurrentVoice->RunBreakdown(fDoc->fCurrentVoice->fLanguage, duration, keepExistingTiming);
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
