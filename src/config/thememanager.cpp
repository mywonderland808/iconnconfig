#include "thememanager.h"

#include <QApplication>
#include <QGuiApplication>
#include <QPalette>
#include <QSettings>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>

namespace {

bool systemIsDark() {
	Qt::ColorScheme scheme = QGuiApplication::styleHints()->colorScheme();
	if (scheme == Qt::ColorScheme::Dark)
		return true;
	if (scheme == Qt::ColorScheme::Light)
		return false;
	// Unknown scheme: fall back to the window text contrast.
	QPalette defaultPalette;
	return defaultPalette.color(QPalette::WindowText).lightness() < 128;
}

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
	bool dark = (current == Dark) || (current == System && systemIsDark());
	QGuiApplication::setPalette(dark ? darkPalette() : QPalette());
}
