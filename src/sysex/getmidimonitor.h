#ifndef GETMIDIMONITOR_H
#define GETMIDIMONITOR_H

#include "sysexmessage.h"

class GetMidiMonitor : public SysExMessage {
  public:
	explicit GetMidiMonitor(Device *device);
	int getSettingsId() { return m_Command; }
	int getSettingsIndex() { return 0; }
	std::string getStorableValue() { return ""; }

  protected:
	BYTE_VECTOR *getMessageData() override;
	void createAnswer(Command cmd, BYTE_VECTOR *message,
					  Device *device) override;
};

#endif // GETMIDIMONITOR_H
