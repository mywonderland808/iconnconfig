#include "usbhostwidget.h"
#include "../sysex/communicationexception.h"
#include "../sysex/getmidiportdetail.h"
#include "../sysex/getusbhostmididevicedetail.h"
#include "../sysex/protocolexception.h"
#include "../sysex/retsetmidiinfo.h"
#include "../sysex/retsetmidiportdetail.h"
#include "../sysex/retsetmidiportinfo.h"
#include "../sysex/retusbhostmididevicedetail.h"

#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMap>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTableWidget>
#include <QTableWidgetItem>

#include <algorithm>
#include <iostream>

UsbHostWidget::UsbHostWidget(Device *device, QWidget *parent)
	: QDialog(parent), m_pDevice(device) {
	buildUi();
	QSettings settings;
	settings.beginGroup("UsbHostWindow");
	if (settings.contains("geometry"))
		restoreGeometry(settings.value("geometry").toByteArray());
	settings.endGroup();
	refresh();
}

void UsbHostWidget::done(int r) {
	QSettings settings;
	settings.beginGroup("UsbHostWindow");
	settings.setValue("geometry", saveGeometry());
	settings.endGroup();
	QDialog::done(r);
}

void UsbHostWidget::buildUi() {
	setWindowTitle(tr("USB Host Devices"));
	auto *layout = new QGridLayout(this);

	m_pRefreshButton = new QPushButton(tr("Refresh"), this);
	m_pAutoAssignButton = new QPushButton(tr("Auto-assign all"), this);
	m_pReleaseButton = new QPushButton(tr("Release all"), this);
	m_pApplyButton = new QPushButton(tr("Apply to device"), this);
	m_pStatus = new QLabel(this);
	m_pStatus->setWordWrap(true);
	m_pTable = new QTableWidget(this);
	m_pTable->setColumnCount(3);
	m_pTable->setHorizontalHeaderLabels(QStringList()
										<< tr("USB Host Port")
										<< tr("Assigned Device")
										<< tr("Device Port"));
	m_pTable->horizontalHeader()->setStretchLastSection(true);
	m_pTable->verticalHeader()->hide();

	layout->addWidget(m_pRefreshButton, 0, 0);
	layout->addWidget(m_pAutoAssignButton, 0, 1);
	layout->addWidget(m_pReleaseButton, 0, 2);
	layout->addWidget(m_pApplyButton, 0, 3);
	layout->addWidget(m_pStatus, 1, 0, 1, 4);
	layout->addWidget(m_pTable, 2, 0, 1, 4);

	connect(m_pRefreshButton, &QPushButton::clicked, this,
			&UsbHostWidget::refresh);
	connect(m_pAutoAssignButton, &QPushButton::clicked, this,
			&UsbHostWidget::autoAssign);
	connect(m_pReleaseButton, &QPushButton::clicked, this,
			&UsbHostWidget::releaseAll);
	connect(m_pApplyButton, &QPushButton::clicked, this,
			&UsbHostWidget::applyReservation);
}

void UsbHostWidget::refresh() {
	m_devices.clear();
	m_entries.clear();
	m_portIds.clear();
	m_hostPortNumbers.clear();
	m_pTable->setRowCount(0);
	m_pStatus->setText(tr("Scanning USB host ports..."));
	QApplication::processEvents();

	MidiPortInfos *portInfos = m_pDevice->getMidiPortInfos();
	if (!portInfos || !m_pDevice->getMidiInfo()) {
		m_pStatus->setText(
			tr("Device information is not available; close and reopen the device."));
		return;
	}

	// Discover the MIDI port IDs of all USB host ports.
	for (auto it = portInfos->begin(); it != portInfos->end(); ++it) {
		int section = it->first;
		auto portType = static_cast<MidiPortType>(section >> 8);
		if (portType != USB_HOST)
			continue;
		for (auto &portInfo : *it->second) {
			m_portIds.push_back(static_cast<int>(portInfo->getPortId()));
			m_hostPortNumbers.push_back(portInfo->getUsbHostPort());
		}
	}
	// Keep port IDs and HST jack/port numbers aligned when sorting.
	std::vector<std::pair<int, int>> sorted;
	for (int i = 0; i < m_portIds.size(); ++i)
		sorted.emplace_back(m_portIds.at(i), m_hostPortNumbers.at(i));
	std::sort(sorted.begin(), sorted.end());
	m_portIds.clear();
	m_hostPortNumbers.clear();
	for (auto &p : sorted) {
		m_portIds.push_back(p.first);
		m_hostPortNumbers.push_back(p.second);
	}

	if (m_portIds.isEmpty()) {
		m_pStatus->setText(tr("This device has no USB host MIDI ports."));
		return;
	}

	// Discover devices currently attached to the USB host jacks.
	int hostJacks = m_pDevice->getMidiInfo()->getUsbHostJacks();
	int hostPorts = m_pDevice->getMidiInfo()->getUsbMidiHostPorts();
	if (hostJacks < 1)
		hostJacks = 1;
	if (hostPorts < 1)
		hostPorts = 10;

	HostedDevice none;
	m_devices.append(none);
	for (int jack = 1; jack <= hostJacks; ++jack) {
		for (int id = 1; id <= hostPorts; ++id) {
			GetUsbHostMidiDeviceDetail query(m_pDevice);
			query.setDebug(false);
			query.setHostJack(jack);
			query.setHostId(id);
			try {
				auto answer = std::dynamic_pointer_cast<
					RetUsbHostMidiDeviceDetail>(query.querySmart());
				if (!answer || !answer->isConnected())
					continue;
				HostedDevice dev;
				dev.jack = jack;
				dev.hostId = id;
				dev.midiInPorts = answer->getMidiInPorts();
				dev.midiOutPorts = answer->getMidiOutPorts();
				dev.vendor = QString::fromStdString(answer->getVendorName());
				dev.product = QString::fromStdString(answer->getProductName());
				m_devices.append(dev);
			} catch (...) {
				continue;
			}
		}
	}

	int totalPorts = 0;
	m_entries.append(Entry{0, 0, QString("None")});
	for (int i = 1; i < m_devices.size(); ++i) {
		const HostedDevice &dev = m_devices.at(i);
		totalPorts += dev.portCount();
		QString base = dev.product.isEmpty() ? dev.vendor : dev.product;
		if (base.isEmpty())
			base = QString("USB device %1").arg(dev.hostId);
		for (int port = 1; port <= dev.portCount(); ++port) {
			m_entries.append(Entry{
				dev.hostId, port,
				QString("%1 - port %2/%3")
					.arg(base)
					.arg(port)
					.arg(dev.portCount())});
		}
	}

	m_pStatus->setText(tr("Found %1 device(s), %2 MIDI port(s) total, on "
						  "%3 host port(s).")
						   .arg(m_devices.size() - 1)
						   .arg(totalPorts)
						   .arg(m_portIds.size()));

	m_pTable->setRowCount(m_portIds.size());
	for (int row = 0; row < m_portIds.size(); ++row) {
		int portId = m_portIds.at(row);
		auto *nameItem = new QTableWidgetItem(
			QString("HST %1").arg(m_hostPortNumbers.at(row)));
		nameItem->setFlags(nameItem->flags() & ~Qt::ItemIsEditable);
		nameItem->setToolTip(tr("USB host port, MIDI port ID %1").arg(portId));
		m_pTable->setItem(row, 0, nameItem);

		auto *combo = new QComboBox();
		for (const Entry &entry : m_entries)
			combo->addItem(entry.label);

		int currentIndex = 0;
		int currentPort = 0;
		GetMidiPortDetail detailQuery(m_pDevice);
		detailQuery.setDebug(false);
		detailQuery.setPortNumer(portId);
		try {
			auto detail = std::dynamic_pointer_cast<RetSetMidiPortDetail>(
				detailQuery.querySmart());
			if (detail && detail->getReserved()) {
				currentPort = detail->getDeviceMidiPort();
				int found = indexOfEntry(
					static_cast<int>(detail->getUsbHostId()), currentPort);
				if (found >= 0)
					currentIndex = found;
				else
					currentPort = 0;
			}
		} catch (...) {
			// leave as None
		}
		combo->setCurrentIndex(currentIndex);
		combo->setProperty("portId", portId);
		m_pTable->setCellWidget(row, 1, combo);

		QString portText;
		if (currentIndex > 0 && currentPort > 0) {
			for (const HostedDevice &dev : m_devices) {
				if (dev.hostId == m_entries.at(currentIndex).hostId) {
					portText = QString("%1 / %2")
								   .arg(currentPort)
								   .arg(dev.portCount());
					break;
				}
			}
		}
		auto *portItem = new QTableWidgetItem(portText);
		portItem->setFlags(portItem->flags() & ~Qt::ItemIsEditable);
		m_pTable->setItem(row, 2, portItem);
	}
	m_pTable->resizeColumnsToContents();
	m_pTable->setColumnWidth(1, 300);
	for (int row = 0; row < m_pTable->rowCount(); ++row)
		m_pTable->setRowHeight(row, 26);
}

QComboBox *UsbHostWidget::comboForRow(int row) const {
	return qobject_cast<QComboBox *>(m_pTable->cellWidget(row, 1));
}

int UsbHostWidget::indexOfEntry(int hostId, int port) const {
	for (int i = 0; i < m_entries.size(); ++i) {
		if (m_entries.at(i).hostId == hostId && m_entries.at(i).port == port)
			return i;
	}
	return -1;
}

void UsbHostWidget::autoAssign() {
	if (m_devices.size() <= 1) {
		QMessageBox::information(this, tr("USB Host Devices"),
								 tr("No USB MIDI devices found."));
		return;
	}
	int row = 0;
	for (int i = 1; i < m_devices.size(); ++i) {
		const HostedDevice &dev = m_devices.at(i);
		for (int p = 1; p <= dev.portCount() && row < m_pTable->rowCount();
			 ++p, ++row) {
			int index = indexOfEntry(dev.hostId, p);
			if (index >= 0) {
				if (auto *combo = comboForRow(row))
					combo->setCurrentIndex(index);
			}
		}
	}
	if (row < m_pTable->rowCount()) {
		for (; row < m_pTable->rowCount(); ++row)
			comboForRow(row)->setCurrentIndex(0);
	}
	int needed = 0;
	for (int i = 1; i < m_devices.size(); ++i)
		needed += m_devices.at(i).portCount();
	if (needed > m_pTable->rowCount()) {
		QMessageBox::warning(this, tr("USB Host Devices"),
							 tr("The connected devices need %1 host ports, "
								"but only %2 are available. Only the first "
								"devices could be assigned.")
								 .arg(needed)
								 .arg(m_pTable->rowCount()));
	}
}

void UsbHostWidget::releaseAll() {
	for (int row = 0; row < m_pTable->rowCount(); ++row) {
		if (auto *combo = comboForRow(row))
			combo->setCurrentIndex(0);
	}
}

void UsbHostWidget::applyReservation() {
	if (m_portIds.isEmpty()) {
		QMessageBox::information(this, tr("USB Host Devices"),
								 tr("No USB host ports are available."));
		return;
	}
	QVector<int> selectedHost(m_pTable->rowCount(), 0);
	QVector<int> selectedPort(m_pTable->rowCount(), 0);
	for (int row = 0; row < m_pTable->rowCount(); ++row) {
		auto *combo = comboForRow(row);
		if (!combo)
			continue;
		int index = combo->currentIndex();
		if (index > 0 && index < m_entries.size()) {
			selectedHost[row] = m_entries.at(index).hostId;
			selectedPort[row] = m_entries.at(index).port;
		}
	}

	// Detect the same device port being assigned to more than one host port.
	QMap<QPair<int, int>, int> usage;
	for (int row = 0; row < m_pTable->rowCount(); ++row) {
		if (selectedHost.at(row) <= 0)
			continue;
		auto key = qMakePair(selectedHost.at(row), selectedPort.at(row));
		usage[key] = usage.value(key, 0) + 1;
	}
	for (auto it = usage.constBegin(); it != usage.constEnd(); ++it) {
		if (it.value() > 1) {
			QMessageBox::warning(
				this, tr("USB Host Devices"),
				tr("Device ID %1 port %2 is selected on %3 host ports. "
				   "Only one host port can use a device port; the "
				   "duplicates will be released.")
					.arg(it.key().first)
					.arg(it.key().second)
					.arg(it.value()));
			break;
		}
	}

	int failed = 0;
	for (int row = 0; row < m_pTable->rowCount(); ++row) {
		int portId = m_portIds.at(row);
		int hostId = selectedHost.at(row);
		int devicePort = selectedPort.at(row);
		auto key = qMakePair(hostId, devicePort);
		if (hostId > 0 && usage.value(key, 0) > 1) {
			hostId = 0;
			devicePort = 0;
		}

		auto detail = std::make_shared<RetSetMidiPortDetail>(m_pDevice);
		detail->setDebug(false);
		detail->setPortId(static_cast<unsigned int>(portId));
		detail->setPortType(3); // USB host
		detail->setReserved(hostId > 0);
		detail->setUsbHostId(static_cast<unsigned char>(hostId));
		detail->setDeviceMidiPort(static_cast<unsigned char>(devicePort));

		try {
			detail->execute();
		} catch (CommunicationException *ce) {
			std::cerr << ce->getErrorMessage() << std::endl;
			++failed;
		} catch (ProtocolException *pe) {
			std::cerr << pe->getErrorMessage() << std::endl;
			++failed;
		} catch (...) {
			std::cerr << "USB host reservation failed for port " << portId
					  << std::endl;
			++failed;
		}
	}

	QMessageBox::information(
		this, tr("USB Host Devices"),
		tr("%1 host port(s) updated (%2 failed). Use Device > Save Settings "
		   "to store the configuration permanently.")
			.arg(m_pTable->rowCount() - failed)
			.arg(failed));
	refresh();
}
