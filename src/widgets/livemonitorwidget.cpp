#include "livemonitorwidget.h"
#include "../config/sysexlog.h"
#include "../sysex/getmidimonitor.h"
#include "../sysex/retcommandlist.h"
#include "../sysex/retmidimonitor.h"
#include "../sysex/retsetmidiportinfo.h"
#include "portdisplayhelper.h"

#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QScrollArea>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace {
QString ledStyle(const QString &color) {
	return QStringLiteral("QLabel { background-color: %1; border: 1px solid "
						  "#666; border-radius: 3px; }")
		.arg(color);
}
} // namespace

LiveMonitorWidget::LiveMonitorWidget(Device *device, QWidget *parent)
	: QWidget(parent), m_pDevice(device) {
	buildUi();
}

void LiveMonitorWidget::buildUi() {
	setWindowTitle(tr("Live Monitor"));
	auto *layout = new QVBoxLayout(this);

	auto *ledArea = new QScrollArea(this);
	ledArea->setWidgetResizable(true);
	m_pLedGrid = new QWidget(ledArea);
	auto *grid = new QGridLayout(m_pLedGrid);

	int col = 0;
	MidiPortInfos *infos = m_pDevice->getMidiPortInfos();
	if (!infos)
		return;
	for (auto it = infos->begin(); it != infos->end(); ++it) {
		int section = it->first;
		auto type = static_cast<MidiPortType>(section >> 8);
		int jack = section & 255;
		QString label = QString::fromStdString(
			PortDisplayHelper::getMidiPortTypeName(type));
		grid->addWidget(new QLabel(label + QString(" %1").arg(jack), m_pLedGrid),
						0, col);
		int row = 1;
		for (const auto &portInfo : *it->second) {
			auto *led = new QLabel(m_pLedGrid);
			led->setFixedSize(18, 18);
			led->setToolTip(QString::fromStdString(portInfo->getPortName()));
			led->setStyleSheet(ledStyle(QStringLiteral("#444444")));
			grid->addWidget(led, row++, col);
			m_portLeds.insert(static_cast<int>(portInfo->getPortId()), led);
		}
		++col;
	}
	grid->setRowStretch(grid->rowCount(), 1);
	grid->setColumnStretch(col, 1);
	ledArea->setWidget(m_pLedGrid);
	layout->addWidget(new QLabel(tr("MIDI activity (green = in, blue = out)"),
								 this));
	layout->addWidget(ledArea, 1);

	m_pLog = new QTableWidget(this);
	m_pLog->setColumnCount(3);
	m_pLog->setHorizontalHeaderLabels(QStringList()
									  << tr("Time") << tr("Dir")
									  << tr("SysEx data"));
	m_pLog->horizontalHeader()->setStretchLastSection(true);
	m_pLog->verticalHeader()->hide();
	m_pLog->setEditTriggers(QTableWidget::NoEditTriggers);
	layout->addWidget(new QLabel(tr("SysEx log"), this));
	layout->addWidget(m_pLog, 1);
}

void LiveMonitorWidget::refreshMonitor() {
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
			int port = it.key();
			bool in = answer->portActive(port, false);
			bool out = answer->portActive(port, true);
			QString color = in && out ? QStringLiteral("#00d0d0")
							: in      ? QStringLiteral("#40c040")
							: out     ? QStringLiteral("#4080f0")
									  : QStringLiteral("#444444");
			it.value()->setStyleSheet(ledStyle(color));
		}
	} catch (...) {
		// Device may be busy; keep the previous state.
	}
}

void LiveMonitorWidget::refreshLog() {
	QVector<SysExLog::Entry> entries = SysExLog::instance().entries();
	m_pLog->setRowCount(entries.size());
	for (int i = 0; i < entries.size(); ++i) {
		const SysExLog::Entry &entry = entries.at(entries.size() - 1 - i);
		auto *time = new QTableWidgetItem(entry.time.toString(QStringLiteral("HH:mm:ss.zzz")));
		auto *dir = new QTableWidgetItem(entry.direction);
		auto *data = new QTableWidgetItem(
			QString::fromLatin1(entry.data.toHex()));
		m_pLog->setItem(i, 0, time);
		m_pLog->setItem(i, 1, dir);
		m_pLog->setItem(i, 2, data);
	}
	m_pLog->scrollToTop();
}
