#include "retsetmidiportdetail.h"

RetSetMidiPortDetail::RetSetMidiPortDetail(Device *device)
	: SysExMessage(RET_SET_MIDI_PORT_DETAIL, SysExMessage::QUERY, device) {}

RetSetMidiPortDetail::RetSetMidiPortDetail(Command cmd, BYTE_VECTOR *message,
										   Device *device)
	: SysExMessage(cmd, message, device) {}

void RetSetMidiPortDetail::parseAnswerData() {
	if (m_pData->size() < 4)
		return;
	m_iCommandVersion = m_pData->at(0);
	m_iPortId = static_cast<unsigned int>(MIDI::byteJoin7bit(m_pData, 1, 2));
	m_iPortType = m_pData->at(3);
	if (m_iPortType != 3 || m_pData->size() < 13)
		return; // only USB host ports have writable details
	m_bReserved = (m_pData->at(4) & 0x01) != 0;
	m_iUsbHostId = m_pData->at(5);
	m_iDeviceMidiPort = m_pData->at(6);
	m_iVendorId = static_cast<unsigned long>(MIDI::byteJoin7bit(m_pData, 7, 3));
	m_iProductId =
		static_cast<unsigned long>(MIDI::byteJoin7bit(m_pData, 10, 3));

	size_t pos = 13;
	auto readString = [this, &pos]() {
		std::string result;
		if (pos >= m_pData->size())
			return result;
		int len = m_pData->at(pos++);
		if (static_cast<size_t>(len) > m_pData->size() - pos)
			len = static_cast<int>(m_pData->size() - pos);
		result.assign(m_pData->begin() + pos, m_pData->begin() + pos + len);
		pos += static_cast<size_t>(len);
		return result;
	};
	m_sVendorName = readString();
	m_sProductName = readString();
}

BYTE_VECTOR *RetSetMidiPortDetail::getMessageData() {
	// Writing is a Query (0x40) command.
	this->m_pCommandData->at(0) = 0x40;
	BYTE_VECTOR *data = new BYTE_VECTOR();
	data->push_back(m_iCommandVersion);
	BYTE_VECTOR *portId =
		MIDI::byteSplit7bit(static_cast<unsigned long>(m_iPortId), 2);
	data->insert(data->end(), portId->begin(), portId->end());
	delete portId;
	data->push_back(m_iPortType);
	data->push_back(static_cast<unsigned char>(m_bReserved ? 1 : 0));
	data->push_back(m_iUsbHostId);
	data->push_back(m_iDeviceMidiPort);
	return data;
}
