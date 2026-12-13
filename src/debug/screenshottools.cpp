#include "screenshottools.h"

#ifdef ICONNCONFIG_SCREENSHOTS

#include "../aboutdialog.h"
#include "../iconnconfigmain.h"
#include "../widgets/multiinfowidget.h"
#include "../widgets/usbhostwidget.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QListWidget>
#include <QRegularExpression>
#include <QTabWidget>
#include <QWidget>

namespace screenshottools {

QString safeName(const QString &text) {
	QString name = text;
	name.replace(QRegularExpression("[^A-Za-z0-9_-]+"), "_");
	while (name.startsWith('_'))
		name.remove(0, 1);
	while (name.endsWith('_'))
		name.chop(1);
	return name.isEmpty() ? QStringLiteral("unnamed") : name;
}

void saveWidget(QWidget *widget, const QString &path) {
	if (!widget)
		return;
	QDir().mkpath(QFileInfo(path).absolutePath());
	widget->grab().save(path, "PNG");
}

} // namespace screenshottools

void MioMain::captureScreenshots(const QString &dir) {
	QDir().mkpath(dir);
	screenshottools::saveWidget(this, dir + "/01-main-window.png");

	// Walk the section docks: their pages and port tab widgets are built
	// lazily when a row is selected.
	for (MultiInfoWidget *dock : findChildren<MultiInfoWidget *>()) {
		auto *list = dock->findChild<QListWidget *>(QStringLiteral("infoList"));
		if (!list)
			continue;
		const QString dockName =
			screenshottools::safeName(dock->windowTitle());
		// A full sweep over all 56 ports means thousands of SysEx queries.
		// A few representative rows per section cover every page layout.
		const int maxRows = qMin(list->count(), 8);
		for (int row = 0; row < maxRows; ++row) {
			list->setCurrentRow(row);
			QApplication::processEvents();
			const QString rowName = screenshottools::safeName(
				list->item(row) ? list->item(row)->text() : QString());
			QString prefix = dir + "/section-" + dockName + "-" +
							 QString::number(row) + "-" + rowName;
			screenshottools::saveWidget(m_pCentralDeviceWidget,
										prefix + "-view.png");

			QList<QTabWidget *> tabs =
				m_pCentralDeviceWidget
					? m_pCentralDeviceWidget->findChildren<QTabWidget *>()
					: QList<QTabWidget *>();
			for (QTabWidget *tab : tabs) {
				for (int i = 0; i < tab->count(); ++i) {
					tab->setCurrentIndex(i);
					QApplication::processEvents();
					QString name = screenshottools::safeName(tab->tabText(i));
					screenshottools::saveWidget(
						tab->widget(i),
						prefix + "-tab-" + QString::number(i) + "-" +
							name + ".png");
				}
			}
		}
	}

	// Dialogs that do not need device state.
	{
		AboutDialog dialog(this);
		screenshottools::saveWidget(&dialog, dir + "/90-about.png");
	}

	if (m_pCurrentDevice) {
		UsbHostWidget dialog(m_pCurrentDevice, this);
		screenshottools::saveWidget(&dialog, dir + "/91-usb-host.png");
	}
}

#endif // ICONNCONFIG_SCREENSHOTS
