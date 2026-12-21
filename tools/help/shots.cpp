// Takes the screenshots of the tutorial in one interface language.
//   shots <language> <output folder>
// Every scene is set up with the real program; the positions of the parts of
// the main window are written to main.json (for the numbered markers).
#include <QApplication>
#include <QtTest/QtTest>
#include <QTemporaryDir>
#include <QCheckBox>
#include <QAbstractButton>
#include <QAction>
#include <QMenu>
#include <QMenuBar>
#include <QToolBar>
#include <QToolButton>
#include <QScreen>
#include <QComboBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QGroupBox>
#include <QScrollArea>
#include <QScrollBar>
#include <QMessageBox>
#include <QPushButton>
#include <QListWidget>
#include <QJsonObject>
#include <QJsonDocument>
#include <QContextMenuEvent>
#include <QSettings>
#include <QLabel>
#include <QRegularExpression>
#include <cstdio>
#include <QSvgGenerator>
#include <dlfcn.h>
#include <QMainWindow>
#include <QMenuBar>
#include <QPainter>
#include "lipsyncdoc.h"
#include "mainwindow.h"
#include "waveformview.h"
#include "minitimeline.h"
#include "breakdowndialog.h"
#include "uilanguage.h"
#include "personaldictionary.h"

static QString OUT;
static MainWindow *W;
static WaveformView *V;

static void save(const QImage &im, const QString &name) { im.save(OUT + "/" + name + ".png"); printf("  %s %dx%d\n", qPrintable(name), im.width(), im.height()); }

static void settle(int ms = 150) { QApplication::processEvents(); QTest::qWait(ms); }
static QImage screen(const QRect &r) { return QGuiApplication::primaryScreen()->grabWindow(0, r.x(), r.y(), r.width(), r.height()).toImage(); }
static QRect globalRect(QWidget *w) { return QRect(w->mapToGlobal(QPoint(0, 0)), w->size()); }
// an SVG writer that keeps the clipping (SVG 1.1, Qt 6.5 and later): the constructor with
// a version is called by its name, as this tool is built with older Qt headers
static QSvgGenerator *newSvg()
{
	typedef void (*Ctor)(void *, int);
	Ctor ctor = (Ctor)dlsym(RTLD_DEFAULT, "_ZN13QSvgGeneratorC1ENS_10SvgVersionE");
	if (!ctor)
		return new QSvgGenerator;
	void *mem = ::operator new(sizeof(QSvgGenerator));
	ctor(mem, 1); // QSvgGenerator::SvgVersion::Svg11
	return static_cast<QSvgGenerator *>(mem);
}
// the same picture as a drawing (SVG): sharp at any zoom in the PDF guide
static void svgOf(const QList<QPair<QWidget *, QPoint>> &parts, const QSize &size, const QString &name)
{
	QSvgGenerator &g = *newSvg();
	g.setFileName(OUT + "/" + name + ".svg");
	g.setResolution(96); // (the fonts at the size of the screen)
	g.setSize(size);
	g.setViewBox(QRect(QPoint(0, 0), size));
	QPainter p(&g);
	p.setClipRect(QRect(QPoint(0, 0), size));
	for (auto &x : parts)
	{
		if (!qobject_cast<QMainWindow *>(x.first) && x.first->isWindow())
		{ // a menu or a list over the window: its background and border (not drawn by render)
			p.save();
			p.setClipping(false);
			QRect r(x.second, x.first->size());
			p.fillRect(r, x.first->palette().color(QPalette::Window).lighter(103));
			p.setPen(x.first->palette().color(QPalette::Mid));
			p.drawRect(r.adjusted(0, 0, -1, -1));
			p.restore();
		}
		if (auto mw = qobject_cast<QMainWindow *>(x.first)) // the window under a menu: only its menu bar
			mw->menuBar()->render(&p, x.second + mw->menuBar()->mapTo(mw, QPoint(0, 0)));
		else
			x.first->render(&p, x.second, QRegion(), QWidget::DrawWindowBackground | QWidget::DrawChildren);
	}
	p.end();
	delete &g;
}
// a widget (or a part of it): PNG and SVG
static void saveW(QWidget *w, const QString &name, QRect crop = QRect())
{
	if (crop.isNull())
		crop = w->rect();
	save(w->grab(crop).toImage(), name);
	QSvgGenerator &g = *newSvg();
	g.setFileName(OUT + "/" + name + ".svg");
	g.setResolution(96); // (the fonts at the size of the screen)
	g.setSize(crop.size());
	g.setViewBox(QRect(QPoint(0, 0), crop.size()));
	QPainter p(&g);
	w->render(&p, QPoint(0, 0), QRegion(crop));
	if (auto mw = qobject_cast<QMainWindow *>(w)) // (the menu bar is not drawn with the window)
	{
		QRect mb(mw->menuBar()->mapTo(mw, QPoint(0, 0)), mw->menuBar()->size());
		if (mb.intersects(crop))
			mw->menuBar()->render(&p, mb.topLeft() - crop.topLeft());
	}
	p.end();
	delete &g;
}
// an area of the screen (a menu over the window): PNG from the screen, SVG from the windows in it
static void saveScreen(const QRect &area, const QList<QWidget *> &windows, const QString &name)
{
	save(screen(area), name);
	QList<QPair<QWidget *, QPoint>> parts;
	for (QWidget *x : windows)
		if (x && x->isVisible())
			parts << qMakePair(x, x->mapToGlobal(QPoint(0, 0)) - area.topLeft());
	svgOf(parts, area.size(), name);
}
static QAction *act(const QString &n) { for (QAction *x : W->findChildren<QAction *>()) if (x->objectName() == n) return x; return nullptr; }
static QRect inWindow(QWidget *w) { return QRect(w->mapTo(W, QPoint(0, 0)), w->size()); }
// paths of the test machine -> paths as a Windows user sees them
static void windowsPaths(QWidget *m)
{
	for (QLabel *l : m->findChildren<QLabel *>()) {
		QString t = l->text();
		t.replace("/tmp/h/moved/C:\\Users\\Me\\Old songs\\lame.wav", "C:\\Users\\Me\\Old songs\\lame.wav");
		t.replace("/tmp/h/moved/lame.wav", "C:\\Users\\Me\\Songs\\Project\\lame.wav");
		t.replace(QRegularExpression("/tmp/hh_[A-Za-z_]+/\\.local/share/Lost Marble/Papagayo/personal_dictionary.txt"),
				  "C:\\Users\\Me\\AppData\\Roaming\\Lost Marble\\Papagayo\\personal_dictionary.txt");
		if (t != l->text()) l->setText(t);
	}
	if (qobject_cast<QMessageBox *>(m))
		m->adjustSize();
}
// a modal window will open: grab it, then close it (or click a button)
static void whenModal(const QString &name, std::function<void(QWidget *)> close)
{
	QTimer::singleShot(500, [name, close]() {
		QWidget *m = QApplication::activeModalWidget();
		if (!m) { printf("  (no window for %s)\n", qPrintable(name)); return; }
		windowsPaths(m);
		settle(150);
		saveW(m, name);
		close(m);
	});
}
static double FW() { return V->FrameWidth(); }
static QPoint framePos(int frame, int y) { return QPoint(int((frame + 0.5) * FW()) + V->x(), y); }

int main(int argc, char **argv)
{
	QApplication a(argc, argv);
	QCoreApplication::setAttribute(Qt::AA_DontShowIconsInMenus, true); // as in Papagayo
	QCoreApplication::setOrganizationName("Lost Marble");
	QCoreApplication::setApplicationName("Papagayo");
	QString lang = argv[1];
	OUT = argv[2];
	QSettings().clear();
	UiLanguage::Save(lang);
	UiLanguage::Apply(lang);

	MainWindow w; W = &w;
	w.resize(1250, 720); w.move(0, 0); w.show();
	(void)QTest::qWaitForWindowExposed(&w);
	QApplication::setActiveWindow(&w);
	V = w.findChild<WaveformView *>("waveformView");
	QScrollArea *sa = w.findChild<QScrollArea *>("scrollArea");
	QToolBar *tb = w.findChild<QToolBar *>("mainToolBar");

	// --- empty window
	settle(300);
	saveW(&w, "empty");

	// --- a project: In/Out, cursor
	w.OpenFile("/tmp/h/lame.pgo"); settle(400);
	V->onAutoZoom(); settle(200);
	w.Document()->fInFrame = 42; w.Document()->fOutFrame = 72;
	QMetaObject::invokeMethod(&w, "onPlayRegionChanged");
	act("actionGoIn") ? act("actionGoIn")->trigger() : (void)0;
	for (QAction *x : w.findChildren<QAction *>()) if (x->text() == UiLanguage::TranslatedName("en") && false) {}
	// cursor in the middle of the selection, paused
	for (QAction *x : w.findChildren<QAction *>()) if (x->objectName() == "actionPlay") x->trigger();
	settle(900);
	for (QAction *x : w.findChildren<QAction *>()) if (x->text() == QCoreApplication::translate("MainWindow", "Pause")) x->trigger();
	settle(300);
	saveW(&w, "main");
	// positions of the parts of the window, for the numbered markers
	QJsonObject rects;
	auto put = [&](const char *key, QWidget *wd) { QRect r = inWindow(wd); rects[key] = QString("%1 %2 %3 %4").arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height()); };
	put("menubar", w.menuBar());
	put("toolbar", tb);
	put("waveform", sa);
	put("mouth", w.findChild<QWidget *>("frame"));
	put("mouthset", w.findChild<QComboBox *>("comboBox"));
	put("fps", w.findChild<QLineEdit *>("fpsEdit"));
	put("voicename", w.findChild<QLineEdit *>("voiceName"));
	put("overview", w.findChild<MiniTimeline *>("miniTimeline"));
	put("text", w.findChild<QPlainTextEdit *>("voiceText"));
	put("language", w.findChild<QComboBox *>("languageChoice"));
	put("breakdown", w.findChild<QPushButton *>("breakdownButton"));
	put("export", w.findChild<QComboBox *>("exportChoice"));
	put("voices", w.findChild<QGroupBox *>("groupBox"));
	{ // toolbar groups
		auto btn = [&](QAction *x) { return tb->widgetForAction(x); };
		QList<QAction *> all = tb->actions();
		QList<QRect> groups; QRect cur;
		for (QAction *x : all) {
			if (x->isSeparator()) { if (!cur.isNull()) groups << cur; cur = QRect(); continue; }
			QWidget *b = btn(x); if (!b || !b->isVisible()) continue;
			QRect r = QRect(b->mapTo(tb, QPoint(0, 0)), b->size());
			cur = cur.isNull() ? r : cur.united(r);
		}
		if (!cur.isNull()) groups << cur;
		for (int i = 0; i < groups.size(); i++)
			rects[QString("group%1").arg(i)] = QString("%1 %2 %3 %4").arg(groups[i].x()).arg(groups[i].y()).arg(groups[i].width()).arg(groups[i].height());
	}
	QFile jf(OUT + "/main.json"); jf.open(QIODevice::WriteOnly); jf.write(QJsonDocument(rects).toJson()); jf.close();
	saveW(tb, "toolbar");

	// --- menus (as seen on the screen, over the window)
	auto showMenu = [&](QMenu *m, const QString &name, QMenu *sub = nullptr) {
		QAction *ma = m->menuAction();
		QRect r = w.menuBar()->actionGeometry(ma);
		m->popup(w.menuBar()->mapToGlobal(r.bottomLeft()));
		settle(300);
		QRect area = globalRect(m).united(QRect(w.menuBar()->mapToGlobal(r.topLeft()), r.size()));
		if (sub) {
			m->setActiveAction(sub->menuAction());
			sub->popup(m->mapToGlobal(m->actionGeometry(sub->menuAction()).topRight()));
			settle(300);
			area = area.united(globalRect(sub));
		}
		saveScreen(area.adjusted(-2, -2, 6, 6), { W, m, sub }, name);
		if (sub) sub->close();
		m->close(); settle(100);
	};
	QMenu *fileMenu = w.findChild<QMenu *>("menuFile");
	QMenu *recent = w.findChild<QMenu *>("menuRecent");
	QSettings().setValue("recentFiles", QStringList() << "/tmp/h/lame.pgo" << "/tmp/h/scared.pgo");
	showMenu(fileMenu, "menu_file", recent);
	QMenu *viewMenu = nullptr, *playMenu = nullptr, *editMenu = w.findChild<QMenu *>("menuEdit");
	for (QAction *x : w.menuBar()->actions()) {
		if (x->menu() && x->menu()->findChild<QMenu *>("menuInterfaceLanguage")) viewMenu = x->menu();
		if (x->menu() && x->menu()->actions().contains(act("actionStop"))) playMenu = x->menu();
	}
	if (!viewMenu) for (QAction *x : w.menuBar()->actions()) if (x->menu() && x->menu()->actions().contains(act("actionZoomIn"))) viewMenu = x->menu();
	showMenu(viewMenu, "menu_view", w.findChild<QMenu *>("menuInterfaceLanguage"));
	if (playMenu) showMenu(playMenu, "menu_playback");

	// --- the timeline: phrases, words, mouths
	saveW(sa, "waveform");

	// --- hover zones on the first phrase
	LipsyncPhrase *ph = w.Document()->fCurrentVoice->fPhrases[1];
	int py = (ph->fTop + ph->fBottom) / 2;
	int fw0 = int(ph->fStartFrame * FW()) - 20, fw1 = int((ph->fEndFrame + 1) * FW()) + 20;
	QRect crop(qMax(0, fw0), 0, qMin(V->width(), fw1) - qMax(0, fw0), 150);
	struct Z { int frame; const char *name; } zones[] = { { ph->fStartFrame, "hover_start" }, { (ph->fStartFrame + ph->fEndFrame) / 2, "hover_middle" }, { ph->fEndFrame, "hover_end" } };
	for (auto z : zones) {
		QTest::mouseMove(V, QPoint(int((z.frame + 0.5) * FW()), py)); settle(150);
		saveW(V, z.name, crop);
	}
	// a word, at its end
	LipsyncWord *wd = ph->fWords[2];
	int wy = (wd->fTop + wd->fBottom) / 2;
	QTest::mouseMove(V, QPoint(int((wd->fEndFrame + 0.5) * FW()), wy)); settle(150);
	saveW(V, "hover_word", crop);

	// --- question after moving a phrase (No: nothing changes)
	whenModal("question_phrase", [](QWidget *m) { if (auto b = qobject_cast<QMessageBox *>(m)) b->button(QMessageBox::No)->click(); });
	{
		int mid = (ph->fStartFrame + ph->fEndFrame) / 2;
		QPoint p0(int((mid + 0.5) * FW()), py), p1(int((mid + 3.5) * FW()), py);
		QTest::mousePress(V, Qt::LeftButton, Qt::NoModifier, p0);
		QMouseEvent mv(QEvent::MouseMove, p1, V->mapToGlobal(p1), Qt::NoButton, Qt::LeftButton, Qt::NoModifier); QApplication::sendEvent(V, &mv);
		QTest::mouseRelease(V, Qt::LeftButton, Qt::NoModifier, p1);
		settle(1200);
	}
	QTest::mouseMove(V, QPoint(5, V->height() - 5)); settle(100);

	// --- right-click on a word: the word window
	ph = w.Document()->fCurrentVoice->fPhrases[1]; wd = ph->fWords[2]; wy = (wd->fTop + wd->fBottom) / 2;
	whenModal("word_dialog", [](QWidget *m) { qobject_cast<QDialog *>(m)->reject(); });
	QTest::mouseClick(V, Qt::RightButton, Qt::NoModifier, QPoint(int(((wd->fStartFrame + wd->fEndFrame) / 2.0 + 0.5) * FW()), wy));
	settle(1200);

	// --- personal dictionary (with a few words in it)
	PersonalDictionary::Set("FR", QString::fromUtf8("Noël"), QStringList() << "etc" << "O" << "E" << "L");
	PersonalDictionary::Set("EN", "xLights", QStringList() << "E" << "etc" << "etc" << "L" << "AI" << "etc" << "etc");
	PersonalDictionary::Set("FR", "Papagayo", QStringList() << "MBP" << "AI" << "MBP" << "AI" << "etc" << "AI" << "etc" << "O");
	PersonalDictionary::Set("ES", "hola", QStringList() << "O" << "L" << "AI");
	whenModal("dictionary", [](QWidget *m) { qobject_cast<QDialog *>(m)->reject(); });
	QMetaObject::invokeMethod(&w, "onPersonalDictionary");
	settle(1200);

	// --- the selection in the timeline, and its menu
	saveW(sa, "ruler_selection", QRect(0, 0, sa->width(), 70));
	{
		QTimer::singleShot(400, [&]() {
			QWidget *m = QApplication::activePopupWidget();
			if (m) { QRect area = globalRect(m).adjusted(-2, -2, 6, 6); saveScreen(area, { m }, "menu_ruler"); m->close(); }
		});
		QContextMenuEvent ev(QContextMenuEvent::Mouse, QPoint(int(55 * FW()), 8), V->mapToGlobal(QPoint(int(55 * FW()), 8)));
		QTest::mouseClick(V, Qt::RightButton, Qt::NoModifier, QPoint(int(55 * FW()), 8));
		settle(900);
	}
	// right-click on "Zoom to Selection"
	{
		QWidget *zb = tb->widgetForAction(act("actionZoomSel") ? act("actionZoomSel") : nullptr);
		if (!zb) for (QAction *x : tb->actions()) if (x->text() == QCoreApplication::translate("MainWindow", "Zoom to Selection")) zb = tb->widgetForAction(x);
		QTimer::singleShot(400, [&]() {
			QWidget *m = QApplication::activePopupWidget();
			if (m) { QRect area = globalRect(m).united(globalRect(zb)).adjusted(-2, -2, 6, 6); saveScreen(area, { zb, m }, "menu_zoomsel"); m->close(); }
		});
		QContextMenuEvent ev(QContextMenuEvent::Mouse, QPoint(8, 8), zb->mapToGlobal(QPoint(8, 8)));
		QApplication::sendEvent(zb, &ev);
		settle(900);
	}

	// --- the overview, zoomed in, with the frame of the visible part
	for (QAction *x : w.findChildren<QAction *>()) if (x->objectName() == "actionZoomIn") { x->trigger(); x->trigger(); }
	settle(200);
	sa->horizontalScrollBar()->setValue(sa->horizontalScrollBar()->maximum() * 40 / 100); settle(300);
	MiniTimeline *mini = w.findChild<MiniTimeline *>("miniTimeline");
	QWidget *nameLabel = w.findChild<QWidget *>("label_2");
	QRect topArea = QRect(nameLabel->mapTo(&w, QPoint(0, 0)) - QPoint(8, 8), QSize(0, 0));
	topArea.setRight(mini->mapTo(&w, QPoint(mini->width(), 0)).x() + 6);
	topArea.setBottom(mini->mapTo(&w, QPoint(0, mini->height())).y() + 6);
	saveW(&w, "overview", topArea);
	saveW(sa, "waveform_zoomed");
	V->onZoomFit(); settle(200);

	// --- paused: the Pause button stays pressed
	saveW(tb, "toolbar_paused");

	// --- the voice list
	saveW(w.findChild<QGroupBox *>("groupBox"), "voices");

	// --- the bottom row: language, breakdown, export
	{
		QWidget *l = w.findChild<QComboBox *>("languageChoice"), *e = w.findChild<QPushButton *>("exportButton");
		QRect r = QRect(l->mapTo(&w, QPoint(0, 0)), l->size()).united(QRect(e->mapTo(&w, QPoint(0, 0)), e->size())).adjusted(-8, -28, 8, 6);
		saveW(&w, "bottom_row", r);
	}
	// the voice language list
	{
		QComboBox *c = w.findChild<QComboBox *>("languageChoice");
		c->showPopup(); settle(300);
		QWidget *pop = c->view()->window();
		save(screen(globalRect(pop).united(globalRect(c)).adjusted(-2, -2, 4, 4)), "voice_languages"); // (the list is not drawn in SVG: picture only)
		QFile::remove(OUT + "/voice_languages.svg");
		c->hidePopup(); settle(100);
	}

	// --- changing the FPS
	whenModal("fps_question", [](QWidget *m) { if (auto b = qobject_cast<QMessageBox *>(m)) b->buttons().last()->click(); });
	{
		QLineEdit *fps = w.findChild<QLineEdit *>("fpsEdit");
		fps->setText("30");
		QMetaObject::invokeMethod(&w, "onFpsEdited");
		settle(1200);
		fps->setText(QString::number(w.Document()->Fps()));
	}

	// --- a song opened as a new project: the frame-rate question
	w.Document()->fDirty = false;
	whenModal("new_fps", [](QWidget *m) { qobject_cast<QDialog *>(m)->reject(); });
	w.OpenFile("/tmp/h/lame.wav");
	settle(1200);

	// --- moved audio file: the question at opening
	whenModal("relink", [](QWidget *m) { if (auto b = qobject_cast<QMessageBox *>(m)) { for (QAbstractButton *x : b->buttons()) if (b->buttonRole(x) == QMessageBox::RejectRole) { x->click(); return; } b->reject(); } });
	w.OpenFile("/tmp/h/moved/proj.pgo");
	settle(1200);
	w.OpenFile("/tmp/h/lame.pgo"); settle(300);

	// --- Edit menu (undo)
	w.Document()->fInFrame = 20; w.Document()->fOutFrame = 40; QMetaObject::invokeMethod(&w, "onPlayRegionChanged");
	QMetaObject::invokeMethod(V, "ClearPlayRegion"); settle(100);
	showMenu(editMenu, "menu_edit");
	showMenu(w.findChild<QMenu *>("menuHelp"), "menu_help");

	// --- automatic synchronization: the model question (no model yet), then a real result
	{
		QTemporaryDir noModels;
		QByteArray models = qgetenv("PAPAGAYO_VOSK_MODELS");
		qputenv("PAPAGAYO_VOSK_MODELS", noModels.path().toUtf8());
		// (without the warning, which comes first otherwise: the picture is the model question)
		bool ask = QSettings().value("askBeforeAutoSync", true).toBool();
		QSettings().setValue("askBeforeAutoSync", false);
		whenModal("autosync_model", [](QWidget *m) { if (auto b = qobject_cast<QMessageBox *>(m)) b->button(QMessageBox::Cancel)->click(); });
		QMetaObject::invokeMethod(&w, "onAutoSync"); settle(1200);
		QSettings().setValue("askBeforeAutoSync", ask);
		qputenv("PAPAGAYO_VOSK_MODELS", models);
		w.Document()->fDirty = false; w.setWindowModified(false);
		w.OpenFile("/tmp/h/scared.pgo"); settle(400);
		// the words bunched at the start, as before any timing
		LipsyncVoice *v = w.Document()->fCurrentVoice; int f = 2;
		for (LipsyncPhrase *p : v->fPhrases) { for (LipsyncWord *x : p->fWords) { x->fStartFrame = f; x->fEndFrame = f + 1; f += 2; }
			p->fStartFrame = p->fWords.first()->fStartFrame; p->fEndFrame = p->fWords.last()->fEndFrame; for (LipsyncWord *x : p->fWords) p->RepositionWord(x); }
		bool done = false, warned = false;
		QTimer poll; QObject::connect(&poll, &QTimer::timeout, [&]() {
			auto b = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
			if (!b || done) return;
			if (b->checkBox() && !warned)
			{ // the warning before synchronizing
				warned = true; settle(150); saveW(b, "autosync_warning");
				for (QAbstractButton *x : b->buttons()) if (b->buttonRole(x) == QMessageBox::AcceptRole) { x->click(); return; }
				return;
			}
			if (b->checkBox()) return;
			done = true; settle(150); saveW(b, "autosync_result"); b->accept(); });
		poll.start(100);
		QMetaObject::invokeMethod(&w, "onAutoSync"); settle(500); poll.stop();
		// the start of the song, close up: the words not heard are outlined in red
		w.Document()->fInFrame = 0; w.Document()->fOutFrame = 110; QMetaObject::invokeMethod(V, "onZoomSelection"); settle(200);
		QMetaObject::invokeMethod(V, "ClearPlayRegion"); settle(200);
		saveW(sa, "autosync_waveform");
		w.Document()->fDirty = false; w.setWindowModified(false);
	}

	return 0;
}
