#include "getmidimonitor.h"

#include "retmidimonitor.h"

GetMidiMonitor::GetMidiMonitor(Device *device)
	: SysExMessage(GET_MIDI_MONITOR, QUERY, device) {}

BYTE_VECTOR *GetMidiMonitor::getMessageData() {
	// Bit 0 = inputs, bit 1 = outputs.
	BYTE_VECTOR *data = new BYTE_VECTOR();
	data->push_back(0x03);
	return data;
}

void GetMidiMonitor::createAnswer(Command cmd, BYTE_VECTOR *message,
								  Device *device) {
	m_pAnswer = std::make_shared<RetMidiMonitor>(cmd, message, device);
	m_pAnswer->parseAnswerData();
}
