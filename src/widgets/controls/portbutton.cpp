#include "portbutton.h"
#include "../portdisplayhelper.h"

PortButton::PortButton(const long value, const QString iconText,
					   const QString &text, const MidiPortType midiPortType,
					   QWidget *parent)
	: QToolButton(parent), m_iValue(value), m_sIconText(iconText) {
	Q_UNUSED(midiPortType);
	// The port type is already named by the section heading. A plain,
	// centered label is far easier to read than an icon with a number
	// painted over it.
	setText(m_sIconText.isEmpty() ? text : m_sIconText);
	setToolButtonStyle(Qt::ToolButtonTextOnly);
	setToolTip(text);
	setCheckable(true);
	setFixedSize(38, 28);
}

long PortButton::getValue() const { return m_iValue; }

void PortButton::setValue(long value) { m_iValue = value; }
