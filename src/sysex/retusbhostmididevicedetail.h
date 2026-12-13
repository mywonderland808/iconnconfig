#ifndef RETUSBHOSTMIDIDEVICEDETAIL_H
#define RETUSBHOSTMIDIDEVICEDETAIL_H

#include "sysexmessage.h"

class RetUsbHostMidiDeviceDetail : public SysExMessage {
  public:
	RetUsbHostMidiDeviceDetail(Command cmd, BYTE_VECTOR *message,
							   Device *device);

	void parseAnswerData() override;

	int getSettingsId() { return m_Command; }
	int getSettingsIndex() { return m_iHostId; }
	std::string getStorableValue() { return ""; }

	int getHostJack() const { return m_iHostJack; }
	int getHostId() const { return m_iHostId; }
	int getMidiInPorts() const { return m_iMidiInPorts; }
	int getMidiOutPorts() const { return m_iMidiOutPorts; }
	unsigned long getVendorId() const { return m_iVendorId; }
	unsigned long getProductId() const { return m_iProductId; }
	std::string getVendorName() const { return m_sVendorName; }
	std::string getProductName() const { return m_sProductName; }
	bool isConnected() const { return m_iMidiInPorts > 0; }

  private:
	int m_iHostJack = 0;
	int m_iHostId = 0;
	int m_iMidiInPorts = 0;
	int m_iMidiOutPorts = 0;
	unsigned long m_iVendorId = 0;
	unsigned long m_iProductId = 0;
	std::string m_sVendorName;
	std::string m_sProductName;
};

#endif // RETUSBHOSTMIDIDEVICEDETAIL_H
