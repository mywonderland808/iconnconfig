#include "pkmixerbutton.h"
#include "../../config/thememanager.h"

#include <QApplication>
#include <QEvent>
#include <QGuiApplication>
#include <QPalette>
#include <QPaintEvent>
#include <QPainter>

PKMixerButton::PKMixerButton(QWidget *parent) : QToolButton(parent) {
	setStyleSheet(ThemeManager::toolButtonStyle());
}

void PKMixerButton::setColor(int r, int g, int b) {
	m_r = r;
	m_g = g;
	m_b = b;
	m_hasColor = true;
	const QPalette p = QGuiApplication::palette();
	QString style = ThemeManager::toolButtonStyle();
	style += QStringLiteral(
		"QToolButton:checked { border: 1px solid %1; "
		"background: qradialgradient(cx:0, cy:0, radius:1, fx:0.5, fy:0.5, "
		"stop:0 %2, stop:1 rgb(%3,%4,%5)); }")
					 .arg(p.color(QPalette::Highlight).name(),
						  p.color(QPalette::Button).name())
					 .arg(r)
					 .arg(g)
					 .arg(b);
	setStyleSheet(style);
}

void PKMixerButton::changeEvent(QEvent *event) {
	QToolButton::changeEvent(event);
	if (!event || event->type() != QEvent::ApplicationPaletteChange)
		return;
	if (m_hasColor)
		setColor(m_r, m_g, m_b);
	else
		setStyleSheet(ThemeManager::toolButtonStyle());
}

void PKMixerButton::paintEvent(QPaintEvent *event) {
	QToolButton::paintEvent(event);
}
