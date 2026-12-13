#include "midiactivitywidget.h"
#include "../config/thememanager.h"
#include "../sysex/getmidimonitor.h"
#include "../sysex/retcommandlist.h"
#include "../sysex/retmidimonitor.h"
#include "../sysex/retsetmidiportinfo.h"
#include "portdisplayhelper.h"

#include <QApplication>
#include <QGridLayout>
#include <QGuiApplication>
#include <QLabel>
#include <QPalette>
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

	// One row per port group: label, a group-summary LED, then the ports
	// laid out horizontally. This uses the wide dock efficiently.
	const QString idleColor =
		QGuiApplication::palette().color(QPalette::Button).name();
	int row = 0;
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
			grid->addWidget(heading, row, 0);

			auto *summary = new QLabel(QStringLiteral("Σ"), m_pLedGrid);
			summary->setFixedSize(20, 20);
			summary->setAlignment(Qt::AlignCenter);
			summary->setStyleSheet(ledStyle(idleColor));
			summary->setToolTip(tr("Any port in this group is active"));
			grid->addWidget(summary, row, 1);
			m_groupLeds.insert(section, summary);

			int col = 2;
			QVector<int> ports;
			for (const auto &portInfo : *it->second) {
				auto *led = new QLabel(m_pLedGrid);
				led->setFixedSize(20, 20);
				led->setAlignment(Qt::AlignCenter);
				led->setText(QString::number(portInfo->getPortNumberOfType()));
				led->setStyleSheet(ledStyle(idleColor));
				led->setToolTip(
					tr("%1 — input: green, output: blue, both: cyan")
						.arg(QString::fromStdString(portInfo->getPortName())));
				led->setStatusTip(
					tr("Activity for %1")
						.arg(QString::fromStdString(portInfo->getPortName())));
				grid->addWidget(led, row, col++);
				int portId = static_cast<int>(portInfo->getPortId());
				m_portLeds.insert(portId, led);
				ports.append(portId);
			}
			m_groupPorts.insert(section, ports);
			++row;
		}
	}
	grid->setRowStretch(row, 1);
	grid->setColumnStretch(grid->columnCount(), 1);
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
	auto applyColor = [](QLabel *led, QHash<int, QString> &cache, int key,
						 const QString &color) {
		if (!led || cache.value(key) == color)
			return;
		cache.insert(key, color);
		led->setStyleSheet(ledStyle(color));
	};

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
									  : QGuiApplication::palette()
											.color(QPalette::Button)
											.name();
			applyColor(it.value(), m_portColors, it.key(), color);
		}
		for (auto group = m_groupPorts.constBegin();
			 group != m_groupPorts.constEnd(); ++group) {
			bool anyIn = false;
			bool anyOut = false;
			for (int portId : group.value()) {
				anyIn |= answer->portActive(portId, false);
				anyOut |= answer->portActive(portId, true);
			}
			QString color = anyIn && anyOut ? QStringLiteral("#00d0d0")
							: anyIn      ? QStringLiteral("#40c040")
							: anyOut     ? QStringLiteral("#4080f0")
										 : QGuiApplication::palette()
											   .color(QPalette::Button)
											   .name();
			applyColor(m_groupLeds.value(group.key(), nullptr), m_groupColors,
					   group.key(), color);
		}
	} catch (...) {
		// Device busy — keep the previous state.
	}
}
