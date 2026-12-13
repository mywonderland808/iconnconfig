#ifndef GETUSBHOSTMIDIDEVICEDETAIL_H
#define GETUSBHOSTMIDIDEVICEDETAIL_H

#include "retusbhostmididevicedetail.h"
#include "sysexmessage.h"

class GetUsbHostMidiDeviceDetail : public SysExMessage {
  public:
	GetUsbHostMidiDeviceDetail(Device *device);
	void createAnswer(Command cmd, BYTE_VECTOR *message, Device *device);
	int getSettingsId() { return m_Command; }
	int getSettingsIndex() { return 0; }
	std::string getStorableValue() { return ""; }

	void setHostJack(int jack) { this->m_iHostJack = jack; }
	void setHostId(int id) { this->m_iHostId = id; }

  protected:
	BYTE_VECTOR *getMessageData();

  private:
	int m_iHostJack = 0;
	int m_iHostId = 0;
};

#endif // GETUSBHOSTMIDIDEVICEDETAIL_H
