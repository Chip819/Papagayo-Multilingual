#ifndef THEME_H
#define THEME_H

#include <QColor>
#include <QString>

// Light or dark interface (View > Theme): automatic (like Windows), light or dark.
// The choice is kept in the settings ("theme": "", "light" or "dark").
namespace Theme
{
	QString Saved();					// "", "light" or "dark"
	void Save(const QString &mode);
	void Apply(const QString &mode);	// changes the whole application at once
	bool IsDark();						// the interface shown now is dark
	// a color for the light or the dark interface
	inline QColor Pick(const QColor &light, const QColor &dark) { return IsDark() ? dark : light; }
}

#endif // THEME_H
