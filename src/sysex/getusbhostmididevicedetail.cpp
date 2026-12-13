#include "getusbhostmididevicedetail.h"

GetUsbHostMidiDeviceDetail::GetUsbHostMidiDeviceDetail(Device *device)
	: SysExMessage(GET_USB_HOST_MIDI_DETAIL, SysExMessage::QUERY, device) {}

BYTE_VECTOR *GetUsbHostMidiDeviceDetail::getMessageData() {
	BYTE_VECTOR *data = new BYTE_VECTOR();
	data->push_back(static_cast<unsigned char>(m_iHostJack));
	data->push_back(static_cast<unsigned char>(m_iHostId));
	return data;
}

void GetUsbHostMidiDeviceDetail::createAnswer(Command cmd, BYTE_VECTOR *message,
											  Device *device) {
	m_pAnswer =
		std::make_shared<RetUsbHostMidiDeviceDetail>(cmd, message, device);
	if (debug)
		m_pAnswer->setDebug(true);
	m_pAnswer->parseAnswerData();
}
