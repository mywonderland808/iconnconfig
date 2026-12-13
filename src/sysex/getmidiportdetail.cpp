#include "getmidiportdetail.h"

GetMidiPortDetail::GetMidiPortDetail(Device *device)
	: SysExMessage(GET_MIDI_PORT_DETAIL, SysExMessage::QUERY, device) {}

BYTE_VECTOR *GetMidiPortDetail::getMessageData() {
	return MIDI::byteSplit7bit(static_cast<unsigned long>(m_iPortNumber), 2);
}

void GetMidiPortDetail::createAnswer(Command cmd, BYTE_VECTOR *message,
									 Device *device) {
	m_pAnswer = std::make_shared<RetSetMidiPortDetail>(cmd, message, device);
	if (debug)
		m_pAnswer->setDebug(true);
	m_pAnswer->parseAnswerData();
}
