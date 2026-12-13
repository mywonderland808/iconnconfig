#include "deviceconfig.h"
#include "../definitions.h"
#include "../sysex/ack.h"
#include "../sysex/communicationexception.h"
#include "../sysex/getethernetportinfo.h"
#include "../sysex/getinfo.h"
#include "../sysex/getmidiinfo.h"
#include "../sysex/getmidiportdetail.h"
#include "../sysex/getmidiportfilter.h"
#include "../sysex/getmidiportinfo.h"
#include "../sysex/getmidiportremap.h"
#include "../sysex/getmidiportroute.h"
#include "../sysex/protocolexception.h"
#include "../sysex/retcommandlist.h"
#include "../sysex/retsetinfo.h"
#include "../sysex/retsetmidiportinfo.h"
#include "../sysex/saverestore.h"
#include "../sysex/sysexmessage.h"

#include <QByteArray>
#include <QJsonArray>
#include <QJsonValue>

#include <functional>
#include <iostream>

namespace {

// A generic write message: the payload is exactly the data returned by the
// matching Get command. The Classic protocol uses the same data layout for
// Get/Ret and Set pairs, so a snapshot can be replayed verbatim.
class RawSetMessage : public SysExMessage {
  public:
	RawSetMessage(Command cmd, const BYTE_VECTOR &payload, Device *device)
		: SysExMessage(cmd, QUERY, device), m_payload(payload) {}

  protected:
	BYTE_VECTOR *getMessageData() override {
		return new BYTE_VECTOR(m_payload);
	}

  private:
	BYTE_VECTOR m_payload;
};

bool payloadToEntry(Command setCommand, int index,
					const BYTE_VECTOR *payload, QJsonArray &out) {
	if (!payload || payload->empty())
		return false;
	QJsonObject entry;
	entry.insert(QStringLiteral("command"),
				 static_cast<int>(setCommand));
	entry.insert(QStringLiteral("port"), index);
	entry.insert(QStringLiteral("data"),
				 QString::fromLatin1(QByteArray(
					 reinterpret_cast<const char *>(payload->data()),
					 static_cast<int>(payload->size())).toHex()));
	out.append(entry);
	return true;
}

template <typename GetT>
std::shared_ptr<SysExMessage>
queryMessage(Device *device, const std::function<void(GetT &)> &setup) {
	GetT query(device);
	query.setDebug(false);
	setup(query);
	try {
		return query.querySmart();
	} catch (...) {
		return nullptr;
	}
}

template <typename GetT>
bool queryPayload(Device *device, Command setCommand, int index,
				  QJsonArray &out,
				  const std::function<void(GetT &)> &setup) {
	auto answer = queryMessage<GetT>(device, setup);
	return answer && payloadToEntry(setCommand, index, answer->getData(), out);
}

} // namespace

bool DeviceConfig::exportToJson(Device *device, QJsonObject &out,
								 QString &error) {
	if (!device) {
		error = QStringLiteral("No device is open.");
		return false;
	}

	out = QJsonObject();
	out.insert(QStringLiteral("format"), FORMAT_VERSION);
	out.insert(QStringLiteral("productId"),
			   static_cast<int>(device->getProductId()->getLongValue()));
	out.insert(QStringLiteral("serial"),
			   QString::number(device->getSerialNumber()->getLongValue()));
	out.insert(QStringLiteral("firmware"),
			   QString::fromStdString(device->getFirmwareVersion()));
	out.insert(QStringLiteral("deviceName"),
			   QString::fromStdString(device->getDeviceName()));

	QJsonArray settings;

	// Global MIDI parameters.
	queryPayload<GetMidiInfo>(
		device, RET_SET_MIDI_INFO, 0, settings, [](GetMidiInfo &) {});

	// Ethernet configuration (port 1; mio10 has a single jack).
	if (device->getMidiInfo() && device->getMidiInfo()->getEthernetJacks() > 0)
		queryPayload<GetEthernetPortInfo>(
			device, RET_SET_ETHERNET_PORT_INFO, 1, settings,
			[](GetEthernetPortInfo &) {});

	int portCount = device->getMidiInfo() ? device->getMidiInfo()->getMidiPorts()
										  : 0;
	std::shared_ptr<RetCommandList> commands = device->getCommands();
	auto supported = [&commands](Command cmd) {
		return !commands || commands->isCommandSupported(cmd);
	};

	for (int portId = 1; portId <= portCount; ++portId) {
		auto portInfo = queryMessage<GetMidiPortInfo>(
			device, [portId](GetMidiPortInfo &q) { q.setPortNumer(portId); });
		if (!portInfo || !portInfo->getData())
			continue;
		payloadToEntry(RET_SET_MIDI_PORT_INFO, portId, portInfo->getData(),
					   settings);

		if (supported(GET_MIDI_PORT_ROUTE))
			queryPayload<GetMidiPortRoute>(
				device, RET_SET_MIDI_PORT_ROUTE, portId, settings,
				[portId](GetMidiPortRoute &q) { q.setPortNumer(portId); });

		// Re-read port info flags from the device to decide filter/remap
		// directions; conservatively export both directions.
		if (supported(GET_MIDI_PORT_FILTER)) {
			for (pk::PortDirection dir : {pk::INPUT, pk::OUTPUT}) {
				queryPayload<GetMidiPortFilter>(
					device, RET_SET_MIDI_PORT_FILTER, portId, settings,
					[portId, dir](GetMidiPortFilter &q) {
						q.setPortNumer(portId);
						q.setPortFilterDirection(dir);
					});
			}
		}
		if (supported(GET_MIDI_PORT_REMAP)) {
			for (pk::PortDirection dir : {pk::INPUT, pk::OUTPUT}) {
				queryPayload<GetMidiPortRemap>(
					device, RET_SET_MIDI_PORT_REMAP, portId, settings,
					[portId, dir](GetMidiPortRemap &q) {
						q.setPortNumer(portId);
						q.setPortRemapDirection(dir);
					});
			}
		}
		// Port details are only writable for USB host ports.
		auto typedInfo =
			std::dynamic_pointer_cast<RetSetMidiPortInfo>(portInfo);
		if (supported(GET_MIDI_PORT_DETAIL) && typedInfo &&
			typedInfo->getPortType() == USB_HOST)
			queryPayload<GetMidiPortDetail>(
				device, RET_SET_MIDI_PORT_DETAIL, portId, settings,
				[portId](GetMidiPortDetail &q) { q.setPortNumer(portId); });

	}

	out.insert(QStringLiteral("settings"), settings);
	return true;
}

bool DeviceConfig::importFromJson(Device *device, const QJsonObject &in,
								   QString &error, QStringList &warnings) {
	if (!device) {
		error = QStringLiteral("No device is open.");
		return false;
	}
	if (in.value(QStringLiteral("format")).toInt() != FORMAT_VERSION) {
		error = QStringLiteral("Unsupported configuration format version.");
		return false;
	}
	QJsonArray settings = in.value(QStringLiteral("settings")).toArray();
	if (settings.isEmpty()) {
		error = QStringLiteral("Configuration contains no settings.");
		return false;
	}

	// Device name is stored as plain text rather than a raw payload.
	QString name = in.value(QStringLiteral("deviceName")).toString();
	if (!name.isEmpty() && name != QString::fromStdString(device->getDeviceName())) {
		try {
			GetInfo query(device);
			query.setDebug(false);
			query.setInfoItem(SysExMessage::DEVICE_NAME);
			auto answer =
				std::dynamic_pointer_cast<RetSetInfo>(query.querySmart());
			if (answer)
				answer->setValue(name.toStdString());
			else
				warnings << QStringLiteral("Could not restore the device name.");
		} catch (...) {
			warnings << QStringLiteral("Could not restore the device name.");
		}
	}

	int written = 0;
	for (const QJsonValue &value : settings) {
		QJsonObject entry = value.toObject();
		Command cmd = static_cast<Command>(
			entry.value(QStringLiteral("command")).toInt());
		int index = entry.value(QStringLiteral("port")).toInt();
		QByteArray payload = QByteArray::fromHex(
			entry.value(QStringLiteral("data")).toString().toLatin1());
		if (payload.isEmpty())
			continue;
		BYTE_VECTOR bytes(payload.begin(), payload.end());
		bool ok = false;
		try {
			RawSetMessage write(cmd, bytes, device);
			write.setDebug(false);
			ok = (write.execute() == 0);
			auto *ack = dynamic_cast<Ack *>(write.getAnswer());
			if (ack && ack->getResult() != 0)
				ok = false;
		} catch (...) {
			ok = false;
		}
		if (ok) {
			++written;
		} else {
			std::cerr << "DeviceConfig: command 0x" << std::hex
					  << static_cast<int>(cmd) << " port " << std::dec << index
					  << " rejected" << std::endl;
			warnings << QStringLiteral("Setting %1 (port %2) failed.")
							.arg(static_cast<int>(cmd))
							.arg(index);
		}
	}

	// Persist the imported configuration in the device's flash memory.
	try {
		SaveRestore save(device);
		save.setDebug(false);
		save.setSaveRestoreId(SaveRestore::SAVE_TO_DEVICE);
		save.execute();
	} catch (...) {
		warnings << QStringLiteral("Could not save settings to device flash.");
	}

	if (written == 0) {
		error = QStringLiteral("No setting could be written to the device.");
		return false;
	}
	return true;
}
