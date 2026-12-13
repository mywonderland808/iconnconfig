#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QColor>

namespace ThemeManager {

enum Mode { System = 0, Light = 1, Dark = 2 };

// Current user preference (persisted in QSettings under Theme/mode).
Mode mode();
void setMode(Mode mode);

// Apply the current preference to the application palette. In System mode
// this follows QStyleHints::colorScheme() at the time of the call.
void apply();

// A muted foreground derived from the active palette: readable on both
// light and dark surfaces. Use for field labels, not for values.
QColor mutedTextColor();

} // namespace ThemeManager

#endif // THEMEMANAGER_H
