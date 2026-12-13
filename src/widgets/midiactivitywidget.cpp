#include "midiactivitywidget.h"
#include "../config/thememanager.h"
#include "../sysex/getmidimonitor.h"
#include "../sysex/retcommandlist.h"
#include "../sysex/retmidimonitor.h"
#include "../sysex/retsetmidiportinfo.h"
#include "portdisplayhelper.h"

#include <QApplication>
#include <QGridLayout>
#include <QLabel>
#include <QScrollArea>
#include <QVBoxLayout>

namespace {
QString ledStyle(const QString &color) {
	return QStringLiteral("QLabel { background-color: %1; border: 1px solid "
						  "palette(mid); border-radius: 3px; }")
		.arg(color);
}
} // namespace

MidiActivityWidget::MidiActivityWidget(Device *device, QWidget *parent)
	: QWidget(parent), m_pDevice(device) {
	buildUi();
}

void MidiActivityWidget::buildUi() {
	setWindowTitle(tr("MIDI Activity"));
	auto *layout = new QVBoxLayout(this);
	auto *ledArea = new QScrollArea(this);
	ledArea->setWidgetResizable(true);
	m_pLedGrid = new QWidget(ledArea);
	auto *grid = new QGridLayout(m_pLedGrid);

	int col = 0;
	MidiPortInfos *infos = m_pDevice->getMidiPortInfos();
	if (infos) {
		for (auto it = infos->begin(); it != infos->end(); ++it) {
			int section = it->first;
			auto type = static_cast<MidiPortType>(section >> 8);
			int jack = section & 255;
			QString label = QString::fromStdString(
				PortDisplayHelper::getMidiPortTypeName(type));
			auto *heading = new QLabel(label + QStringLiteral(" %1").arg(jack),
									   m_pLedGrid);
			heading->setForegroundRole(QPalette::ButtonText);
			grid->addWidget(heading, 0, col);
			int row = 1;
			for (const auto &portInfo : *it->second) {
				auto *led = new QLabel(m_pLedGrid);
				led->setFixedSize(18, 18);
				led->setAlignment(Qt::AlignCenter);
				led->setText(QString::number(portInfo->getPortNumberOfType()));
				led->setStyleSheet(ledStyle(
					ThemeManager::mutedTextColor().name()));
				led->setToolTip(
					tr("%1 — input: green, output: blue, both: cyan")
						.arg(QString::fromStdString(portInfo->getPortName())));
				led->setStatusTip(
					tr("Activity for %1")
						.arg(QString::fromStdString(portInfo->getPortName())));
				grid->addWidget(led, row++, col);
				m_portLeds.insert(static_cast<int>(portInfo->getPortId()), led);
			}
			++col;
		}
	}
	grid->setRowStretch(grid->rowCount(), 1);
	grid->setColumnStretch(col, 1);
	ledArea->setWidget(m_pLedGrid);

	auto *legend = new QLabel(
		tr("Activity: green = input, blue = output, cyan = both. "
		   "Numbers are port numbers within each group."), this);
	legend->setWordWrap(true);
	legend->setForegroundRole(QPalette::ButtonText);
	layout->addWidget(legend);
	layout->addWidget(ledArea, 1);
}

void MidiActivityWidget::refresh() {
	if (!m_pDevice || !m_pDevice->getCommands() ||
		!m_pDevice->getCommands()->isCommandSupported(GET_MIDI_MONITOR))
		return;
	GetMidiMonitor query(m_pDevice);
	query.setDebug(false);
	try {
		auto answer =
			std::dynamic_pointer_cast<RetMidiMonitor>(query.querySmart());
		if (!answer)
			return;
		for (auto it = m_portLeds.constBegin(); it != m_portLeds.constEnd();
			 ++it) {
			bool in = answer->portActive(it.key(), false);
			bool out = answer->portActive(it.key(), true);
			QString color = in && out ? QStringLiteral("#00d0d0")
							: in      ? QStringLiteral("#40c040")
							: out     ? QStringLiteral("#4080f0")
									  : ThemeManager::mutedTextColor().name();
			it.value()->setStyleSheet(ledStyle(color));
		}
	} catch (...) {
		// Device busy — keep the previous state.
	}
}
