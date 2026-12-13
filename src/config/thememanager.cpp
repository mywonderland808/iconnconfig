#include "thememanager.h"

#include <QApplication>
#include <QFont>
#include <QGuiApplication>
#include <QPalette>
#include <QProcess>
#include <QSettings>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>

QString ThemeManager::tableStyle() {
	const QPalette p = QGuiApplication::palette();
	return QStringLiteral(
			   "QTableView { gridline-color: %1; padding: 0; font-size: 10pt; }"
			   "QTableView::indicator { width: 14px; height: 14px; "
			   "border-radius: 3px; border: 1px solid %2; }"
			   "QTableView::indicator:enabled { background-color: %3; }"
			   "QTableView::indicator:checked { background-color: %4; "
			   "border-color: %4; }")
		.arg(p.color(QPalette::Mid).name(), p.color(QPalette::Text).name(),
			 p.color(QPalette::Base).name(),
			 p.color(QPalette::Highlight).name());
}

QString ThemeManager::sliderStyle() {
	const QPalette p = QGuiApplication::palette();
	return QStringLiteral(
			   "QSlider { padding: 0; margin: 0; }"
			   "QSlider::groove:vertical { border: 1px solid %1; "
			   "background: %2; width: 6px; border-radius: 2px; "
			   "margin-right: 1px; }"
			   "QSlider::sub-page:vertical { background: %3; "
			   "border: 1px solid %1; width: 8px; border-radius: 4px; "
			   "margin-right: 2px; }"
			   "QSlider::add-page:vertical { background: %4; "
			   "border: 1px solid %1; width: 8px; border-radius: 4px; "
			   "margin-right: 2px; }"
			   "QSlider::handle:vertical { background: %5; "
			   "border: 1px solid %1; height: 10px; margin-right: -2px; "
			   "margin-left: -8px; margin-top: -1px; border-radius: 4px; }")
		.arg(p.color(QPalette::Mid).name(), p.color(QPalette::Base).name(),
			 p.color(QPalette::Highlight).name(),
			 p.color(QPalette::AlternateBase).name(),
			 p.color(QPalette::Button).name());
}

QString ThemeManager::checkBoxStyle() {
	const QPalette p = QGuiApplication::palette();
	return QStringLiteral(
			   "QCheckBox::indicator { width: 14px; height: 14px; "
			   "border: 1px solid %1; border-radius: 2px; background: %2; }"
			   "QCheckBox::indicator:checked { background: %3; "
			   "border: 1px solid %3; }"
			   "QCheckBox::indicator:unchecked:hover { border-color: %3; }")
		.arg(p.color(QPalette::Text).name(), p.color(QPalette::Base).name(),
			 p.color(QPalette::Highlight).name());
}

QString ThemeManager::listStyle() {
	return QStringLiteral("QListWidget::item:disabled { color: %1; }")
		.arg(mutedTextColor().name());
}

QString ThemeManager::toolButtonStyle() {
	const QPalette p = QGuiApplication::palette();
	return QStringLiteral(
			   "QToolButton { border: 1px solid %1; border-radius: 3px; "
			   "background: %2; color: %3; }")
		.arg(p.color(QPalette::Mid).name(), p.color(QPalette::Button).name(),
			 p.color(QPalette::ButtonText).name());
}

namespace {

bool gnomePrefersDark(bool *available = nullptr) {
	if (available)
		*available = false;
	QProcess process;
	process.start(QStringLiteral("gsettings"),
				  {QStringLiteral("get"),
				   QStringLiteral("org.gnome.desktop.interface"),
				   QStringLiteral("color-scheme")});
	if (!process.waitForFinished(1000) || process.exitCode() != 0)
	{
		process.kill();
		process.waitForFinished();
		return false;
	}
	QString value = process.readAllStandardOutput().trimmed();
	if (value != QStringLiteral("'prefer-dark'") &&
		value != QStringLiteral("'prefer-light'") &&
		value != QStringLiteral("'default'"))
		return false;
	if (available)
		*available = true;
	return value == QStringLiteral("'prefer-dark'");
}

void ensureGnomeMonitor() {
	static QProcess *monitor = nullptr;
	if (monitor)
		return;
	monitor = new QProcess(qApp);
	QObject::connect(monitor, &QProcess::readyReadStandardOutput, []() {
		const QString output =
			QString::fromLocal8Bit(monitor->readAllStandardOutput());
		if (output.contains(QStringLiteral("color-scheme")) &&
			ThemeManager::mode() == ThemeManager::System)
			ThemeManager::apply();
	});
	// Stop the watcher before Qt destroys the QProcess child at shutdown,
	// otherwise a still-running gsettings process triggers a warning.
	QObject::connect(qApp, &QCoreApplication::aboutToQuit, monitor,
	                 [monitor]() {
		                 if (monitor->state() == QProcess::NotRunning)
			                 return;
		                 monitor->terminate();
		                 if (!monitor->waitForFinished(1000))
		                 {
			                 monitor->kill();
			                 monitor->waitForFinished();
		                 }
	                 });
	monitor->start(QStringLiteral("gsettings"),
				   {QStringLiteral("monitor"),
					QStringLiteral("org.gnome.desktop.interface"),
					QStringLiteral("color-scheme")});
}

} // namespace

QColor ThemeManager::mutedTextColor() {
	const QPalette palette = QGuiApplication::palette();
	QColor text = palette.color(QPalette::Text);
	QColor base = palette.color(QPalette::Base);
	// Move 25% towards the surface: darker grey on light, lighter on dark.
	auto mix = [](int a, int b) { return (a * 3 + b) / 4; };
	return QColor(mix(text.red(), base.red()), mix(text.green(), base.green()),
				  mix(text.blue(), base.blue()));
}

namespace {

QPalette darkPalette() {
	QPalette p(QColor(0x1e, 0x1e, 0x1e));
	p.setColor(QPalette::Window, QColor(0x1e, 0x1e, 0x1e));
	p.setColor(QPalette::WindowText, QColor(0xf0, 0xf0, 0xf0));
	p.setColor(QPalette::Base, QColor(0x28, 0x28, 0x28));
	p.setColor(QPalette::AlternateBase, QColor(0x32, 0x32, 0x32));
	p.setColor(QPalette::ToolTipBase, QColor(0x32, 0x32, 0x32));
	p.setColor(QPalette::ToolTipText, QColor(0xf0, 0xf0, 0xf0));
	p.setColor(QPalette::Text, QColor(0xf0, 0xf0, 0xf0));
	p.setColor(QPalette::Button, QColor(0x2b, 0x2b, 0x2b));
	p.setColor(QPalette::ButtonText, QColor(0xf0, 0xf0, 0xf0));
	p.setColor(QPalette::BrightText, Qt::white);
	p.setColor(QPalette::Highlight, QColor(0x2a, 0x5f, 0x91));
	p.setColor(QPalette::HighlightedText, Qt::white);
	p.setColor(QPalette::Link, QColor(0x8a, 0xbe, 0xf0));
	p.setColor(QPalette::LinkVisited, QColor(0xb0, 0x9c, 0xe0));

	// Muted but readable text for disabled rows.
	p.setColor(QPalette::Disabled, QPalette::Text, QColor(0x9a, 0x9a, 0x9a));
	p.setColor(QPalette::Disabled, QPalette::WindowText,
			   QColor(0x9a, 0x9a, 0x9a));
	p.setColor(QPalette::Disabled, QPalette::ButtonText,
			   QColor(0x9a, 0x9a, 0x9a));
	return p;
}

} // namespace

ThemeManager::Mode ThemeManager::mode() {
	QSettings settings;
	int value = settings.value(QStringLiteral("Theme/mode"),
							   static_cast<int>(System)).toInt();
	if (value < System || value > Dark)
		return System;
	return static_cast<Mode>(value);
}

void ThemeManager::setMode(Mode newMode) {
	QSettings settings;
	settings.setValue(QStringLiteral("Theme/mode"), static_cast<int>(newMode));
	apply();
}

void ThemeManager::apply() {
	if (!QApplication::style() ||
		QApplication::style()->objectName() != QStringLiteral("fusion"))
		QApplication::setStyle(
			QStyleFactory::create(QStringLiteral("Fusion")));

	Mode current = mode();
	bool dark = (current == Dark);
	if (current == System) {
		bool gnomeAvailable = false;
		bool gnomeDark = gnomePrefersDark(&gnomeAvailable);
		if (gnomeAvailable) {
			// GNOME's setting is authoritative; Qt's X11 theme often
			// reports Light even when GNOME is in dark mode.
			ensureGnomeMonitor();
			dark = gnomeDark;
		} else {
			Qt::ColorScheme scheme =
				QGuiApplication::styleHints()->colorScheme();
			dark = (scheme == Qt::ColorScheme::Dark);
		}
	}
	QGuiApplication::setPalette(dark ? darkPalette() : QPalette());

	// One type scale for the whole application; individual widgets may
	// still choose 9pt for dense tables, but nothing falls below that.
	QFont font = QGuiApplication::font();
	font.setPointSize(10);
	QGuiApplication::setFont(font);
}
