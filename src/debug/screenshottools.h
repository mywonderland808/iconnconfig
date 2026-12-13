#ifndef SCREENSHOTTOOLS_H
#define SCREENSHOTTOOLS_H

#ifdef ICONNCONFIG_SCREENSHOTS

#include <QString>

class QWidget;

namespace screenshottools {
// Render a widget to a PNG file, creating parent directories as needed.
void saveWidget(QWidget *widget, const QString &path);
QString safeName(const QString &text);
} // namespace screenshottools

#endif // ICONNCONFIG_SCREENSHOTS
#endif // SCREENSHOTTOOLS_H
