#ifndef RETSETMIDIPORTDETAIL_H
#define RETSETMIDIPORTDETAIL_H

#include "sysexmessage.h"

class RetSetMidiPortDetail : public SysExMessage {
  public:
	RetSetMidiPortDetail(Device *device);
	RetSetMidiPortDetail(Command cmd, BYTE_VECTOR *message, Device *device);

	void parseAnswerData() override;
	BYTE_VECTOR *getMessageData() override;

	int getSettingsId() { return m_Command; }
	int getSettingsIndex() { return static_cast<int>(m_iPortId); }
	std::string getStorableValue() { return ""; }

	unsigned int getPortId() const { return m_iPortId; }
	unsigned char getPortType() const { return m_iPortType; }
	bool getReserved() const { return m_bReserved; }
	unsigned char getUsbHostId() const { return m_iUsbHostId; }
	unsigned char getDeviceMidiPort() const { return m_iDeviceMidiPort; }
	unsigned long getVendorId() const { return m_iVendorId; }
	unsigned long getProductId() const { return m_iProductId; }
	std::string getVendorName() const { return m_sVendorName; }
	std::string getProductName() const { return m_sProductName; }

	void setPortId(unsigned int portId) { m_iPortId = portId; }
	void setPortType(unsigned char type) { m_iPortType = type; }
	void setReserved(bool reserved) { m_bReserved = reserved; }
	void setUsbHostId(unsigned char id) { m_iUsbHostId = id; }
	void setDeviceMidiPort(unsigned char port) { m_iDeviceMidiPort = port; }

  private:
	unsigned char m_iCommandVersion = 1;
	unsigned int m_iPortId = 0;
	unsigned char m_iPortType = 0;
	bool m_bReserved = false;
	unsigned char m_iUsbHostId = 0;
	unsigned char m_iDeviceMidiPort = 0;
	unsigned long m_iVendorId = 0;
	unsigned long m_iProductId = 0;
	std::string m_sVendorName;
	std::string m_sProductName;
};

#endif // RETSETMIDIPORTDETAIL_H
