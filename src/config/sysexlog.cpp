#include "sysexlog.h"

#include "../definitions.h"
#include "../sysex/midi.h"

#include <QMutexLocker>

namespace {

QString commandName(int id) {
	switch (static_cast<Command>(id)) {
	case GET_DEVICE: return QStringLiteral("GetDevice");
	case RET_DEVICE: return QStringLiteral("RetDevice");
	case GET_COMMAND_LIST: return QStringLiteral("GetCommandList");
	case RET_COMMAND_LIST: return QStringLiteral("RetCommandList");
	case GET_INFO_LIST: return QStringLiteral("GetInfoList");
	case RET_INFO_LIST: return QStringLiteral("RetInfoList");
	case GET_INFO: return QStringLiteral("GetInfo");
	case RET_SET_INFO: return QStringLiteral("SetInfo");
	case GET_RESET_LIST: return QStringLiteral("GetResetList");
	case RET_RESET_LIST: return QStringLiteral("RetResetList");
	case GET_SAVE_RESTORE_LIST: return QStringLiteral("GetSaveRestoreList");
	case RET_SAVE_RESTORE_LIST: return QStringLiteral("RetSaveRestoreList");
	case GET_ETHERNET_PORT_INFO: return QStringLiteral("GetEthernetPortInfo");
	case RET_SET_ETHERNET_PORT_INFO: return QStringLiteral("SetEthernetPortInfo");
	case ACK: return QStringLiteral("Ack");
	case RESET: return QStringLiteral("Reset");
	case SAVE_RESTORE: return QStringLiteral("SaveRestore");
	case GET_GIZMO_COUNT: return QStringLiteral("GetGizmoCount");
	case RET_GIZMO_COUNT: return QStringLiteral("RetGizmoCount");
	case GET_GIZMO_INFO: return QStringLiteral("GetGizmoInfo");
	case RET_GIZMO_INFO: return QStringLiteral("RetGizmoInfo");
	case GET_MIDI_INFO: return QStringLiteral("GetMidiInfo");
	case RET_SET_MIDI_INFO: return QStringLiteral("SetMidiInfo");
	case GET_MIDI_PORT_INFO: return QStringLiteral("GetMidiPortInfo");
	case RET_SET_MIDI_PORT_INFO: return QStringLiteral("SetMidiPortInfo");
	case GET_MIDI_PORT_FILTER: return QStringLiteral("GetMidiPortFilter");
	case RET_SET_MIDI_PORT_FILTER: return QStringLiteral("SetMidiPortFilter");
	case GET_MIDI_PORT_REMAP: return QStringLiteral("GetMidiPortRemap");
	case RET_SET_MIDI_PORT_REMAP: return QStringLiteral("SetMidiPortRemap");
	case GET_MIDI_PORT_ROUTE: return QStringLiteral("GetMidiPortRoute");
	case RET_SET_MIDI_PORT_ROUTE: return QStringLiteral("SetMidiPortRoute");
	case GET_MIDI_PORT_DETAIL: return QStringLiteral("GetMidiPortDetail");
	case RET_SET_MIDI_PORT_DETAIL: return QStringLiteral("SetMidiPortDetail");
	case GET_RTP_MIDI_CONNECTION_DETAIL: return QStringLiteral("GetRtpConnection");
	case RET_RTP_MIDI_CONNECTION_DETAIL: return QStringLiteral("RetRtpConnection");
	case GET_USB_HOST_MIDI_DETAIL: return QStringLiteral("GetUsbHostDevice");
	case RET_USB_HOST_MIDI_DETAIL: return QStringLiteral("RetUsbHostDevice");
	case GET_MIDI_MONITOR: return QStringLiteral("GetMidiMonitor");
	case RET_MIDI_MONITOR: return QStringLiteral("RetMidiMonitor");
	default: return QStringLiteral("0x%1").arg(id, 2, 16, QLatin1Char('0'));
	}
}

// Classic SysEx: F0 | 00 01 73 7E | PID(2) | SN(5) | TXN(2) |
// command flags+id(2) | length(2) | data(n) | checksum | F7
void decodeMessage(std::vector<unsigned char> &msg, SysExLog::Entry &entry) {
	if (msg.size() < 20)
		return;
	long command = MIDI::byteJoin7bit(&msg, 14, 2);
	int id = static_cast<int>(command & 0x3ff);
	// A command byte starting with 0x40 is a query/write from the host.
	entry.command = QStringLiteral("%1 %2")
						.arg((msg.at(14) & 0x40) ? QStringLiteral("TX")
												: QStringLiteral("RX"))
						.arg(commandName(id));
	entry.transaction = QString::number(MIDI::byteJoin7bit(&msg, 12, 2));
	entry.dataLength = static_cast<int>(MIDI::byteJoin7bit(&msg, 16, 2));

	unsigned long sum = 0;
	for (size_t i = 5; i + 1 < msg.size(); ++i)
		sum += msg.at(i);
	entry.checksumOk = (sum % 128) == 0;

	// MIDI port commands carry version + port ID as their first bytes.
	bool portCommand = (id >= GET_MIDI_PORT_INFO && id <= RET_SET_MIDI_PORT_DETAIL) ||
					   id == GET_ETHERNET_PORT_INFO ||
					   id == RET_SET_ETHERNET_PORT_INFO;
	if (portCommand && entry.dataLength >= 3) {
		long portId = MIDI::byteJoin7bit(&msg, 19, 2);
		if (portId > 0 && portId <= 255)
			entry.summary = QStringLiteral("port %1, %2 data bytes")
								.arg(portId)
								.arg(entry.dataLength);
	}
	if (entry.summary.isEmpty())
		entry.summary = QStringLiteral("%1 data bytes").arg(entry.dataLength);
}

} // namespace

SysExLog &SysExLog::instance() {
	static SysExLog log;
	return log;
}

void SysExLog::append(bool sent,
					  const std::vector<unsigned char> &message) {
	QMutexLocker locker(&m_mutex);
	Entry entry;
	entry.time = QDateTime::currentDateTime();
	entry.direction = sent ? QStringLiteral("TX") : QStringLiteral("RX");
	entry.data = QByteArray(reinterpret_cast<const char *>(message.data()),
							static_cast<int>(message.size()));
	std::vector<unsigned char> copy = message;
	decodeMessage(copy, entry);
	if (m_entries.size() >= kMaxEntries)
		m_entries.remove(0, m_entries.size() - kMaxEntries + 1);
	m_entries.append(entry);
	++m_generation;
}

QVector<SysExLog::Entry> SysExLog::entries() const {
	QMutexLocker locker(&m_mutex);
	return m_entries;
}

quint64 SysExLog::generation() const
{
	QMutexLocker locker(&m_mutex);
	return m_generation;
}

void SysExLog::clear() {
	QMutexLocker locker(&m_mutex);
	m_entries.clear();
	++m_generation;
}
