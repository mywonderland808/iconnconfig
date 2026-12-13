#include "retusbhostmididevicedetail.h"

RetUsbHostMidiDeviceDetail::RetUsbHostMidiDeviceDetail(Command cmd,
													   BYTE_VECTOR *message,
													   Device *device)
	: SysExMessage(cmd, message, device) {}

void RetUsbHostMidiDeviceDetail::parseAnswerData() {
	if (m_pData->size() < 11)
		return;
	m_iHostJack = m_pData->at(1);
	m_iHostId = m_pData->at(2);
	m_iMidiInPorts = m_pData->at(3);
	m_iMidiOutPorts = m_pData->at(4);
	m_iVendorId = static_cast<unsigned long>(MIDI::byteJoin7bit(m_pData, 5, 3));
	m_iProductId =
		static_cast<unsigned long>(MIDI::byteJoin7bit(m_pData, 8, 3));

	size_t pos = 11;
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
