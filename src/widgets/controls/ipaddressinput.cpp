#include "ipaddressinput.h"

#include <QEvent>
#include <QPalette>

IPAddressInput::IPAddressInput(QWidget *parent) : QLineEdit(parent) {
	m_sIpRange = "(?:[0-1]?[0-9]?[0-9]|2[0-4][0-9]|25[0-5])";
	m_IpRegex = QRegularExpression("^" + m_sIpRange + "\\." + m_sIpRange +
								   "\\." + m_sIpRange + "\\." + m_sIpRange +
								   "$");
	connect(this, SIGNAL(textChanged(QString)), this, SLOT(validate(QString)));
}

bool IPAddressInput::getValid() const { return m_bValid; }

void IPAddressInput::validate(QString text) {
	m_bValid = m_IpRegex.match(text).hasMatch();
	// A neutral frame for valid input; a soft, theme-independent red only
	// when the address is actually invalid. No permanent green border.
	if (m_bValid)
		setStyleSheet(QStringLiteral("border: 1px solid palette(mid); "
									 "border-radius: 2px; padding: 1px;"));
	else
		setStyleSheet(QStringLiteral("border: 1px solid #c06060; "
									 "border-radius: 2px; padding: 1px;"));
}

void IPAddressInput::changeEvent(QEvent *event) {
	QLineEdit::changeEvent(event);
	if (event && event->type() == QEvent::ApplicationPaletteChange)
		validate(text());
}
