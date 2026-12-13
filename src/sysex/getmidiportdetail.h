#ifndef GETMIDIPORTDETAIL_H
#define GETMIDIPORTDETAIL_H

#include "retsetmidiportdetail.h"
#include "sysexmessage.h"

class GetMidiPortDetail : public SysExMessage {
  public:
	GetMidiPortDetail(Device *device);
	void createAnswer(Command cmd, BYTE_VECTOR *message, Device *device);
	int getSettingsId() { return m_Command; }
	int getSettingsIndex() { return 0; }
	std::string getStorableValue() { return ""; }

	void setPortNumer(int portNumber) { this->m_iPortNumber = portNumber; }

  protected:
	BYTE_VECTOR *getMessageData();

  private:
	int m_iPortNumber = 0;
};

#endif // GETMIDIPORTDETAIL_H
