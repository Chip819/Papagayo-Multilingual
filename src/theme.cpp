#include <QApplication>
#include <QPalette>
#include <QSettings>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>

#include "theme.h"

static QString StyleName()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 1, 0)
	return QApplication::style()->name();
#else
	return QApplication::style()->objectName();
#endif
}

static QString gNativeStyle; // the style Qt chose at start (windows11, windowsvista, fusion...)

QString Theme::Saved()
{
	QString m = QSettings().value("theme").toString();
	return (m == "light" || m == "dark") ? m : QString();
}

void Theme::Save(const QString &mode)
{
	QSettings().setValue("theme", mode);
}

bool Theme::IsDark()
{
	return QApplication::palette().color(QPalette::Window).lightness() < 128;
}

static QPalette DarkPalette()
{
	QPalette p;
	QColor window(45, 45, 48), base(30, 30, 32), text(230, 230, 230), disabled(120, 120, 120);
	p.setColor(QPalette::Window, window);
	p.setColor(QPalette::WindowText, text);
	p.setColor(QPalette::Base, base);
	p.setColor(QPalette::AlternateBase, QColor(40, 40, 43));
	p.setColor(QPalette::ToolTipBase, QColor(60, 60, 64));
	p.setColor(QPalette::ToolTipText, text);
	p.setColor(QPalette::PlaceholderText, QColor(150, 150, 150));
	p.setColor(QPalette::Text, text);
	p.setColor(QPalette::Button, QColor(55, 55, 59));
	p.setColor(QPalette::ButtonText, text);
	p.setColor(QPalette::BrightText, QColor(255, 90, 90));
	p.setColor(QPalette::Light, QColor(75, 75, 80));
	p.setColor(QPalette::Midlight, QColor(62, 62, 66));
	p.setColor(QPalette::Mid, QColor(38, 38, 40));
	p.setColor(QPalette::Dark, QColor(25, 25, 27));
	p.setColor(QPalette::Shadow, QColor(10, 10, 10));
	p.setColor(QPalette::Highlight, QColor(42, 110, 190));
	p.setColor(QPalette::HighlightedText, Qt::white);
	p.setColor(QPalette::Link, QColor(110, 170, 240));
	p.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
	p.setColor(QPalette::Disabled, QPalette::Text, disabled);
	p.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
	p.setColor(QPalette::Disabled, QPalette::Highlight, QColor(70, 70, 75));
	return p;
}

void Theme::Apply(const QString &mode)
{
	if (gNativeStyle.isEmpty() && QApplication::style())
		gNativeStyle = StyleName();
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
	// let Qt (and Windows) follow the choice: native light or dark look
	QGuiApplication::styleHints()->setColorScheme(mode == "dark" ? Qt::ColorScheme::Dark
		: mode == "light" ? Qt::ColorScheme::Light : Qt::ColorScheme::Unknown);
#endif
	// back to the look Qt chose, with the palette of the system
	if (StyleName() != gNativeStyle)
		QApplication::setStyle(QStyleFactory::create(gNativeStyle));
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
	QApplication::setPalette(QPalette()); // (an empty palette: the one of the system)
#else
	QApplication::setPalette(QApplication::style()->standardPalette());
#endif
	bool wantDark = mode == "dark" || (mode.isEmpty() && IsDark());
	if (wantDark != IsDark() || (wantDark && gNativeStyle == "windowsvista"))
	{
		// the system palette does not match (older Windows style, older Qt): Fusion,
		// which follows any palette, with a dark or a light one
		QApplication::setStyle(QStyleFactory::create("Fusion"));
		QApplication::setPalette(wantDark ? DarkPalette() : QApplication::style()->standardPalette());
	}
}
