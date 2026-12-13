#ifndef RETMIDIMONITOR_H
#define RETMIDIMONITOR_H

#include "sysexmessage.h"

#include <QVector>

class RetMidiMonitor : public SysExMessage {
  public:
	struct Block {
		bool inputs = false;
		bool outputs = false;
		BYTE_VECTOR bitmap;
	};

	RetMidiMonitor(Command cmd, BYTE_VECTOR *message, Device *device);

	void parseAnswerData() override;
	int getSettingsId() { return m_Command; }
	int getSettingsIndex() { return 0; }
	std::string getStorableValue() { return ""; }

	const QVector<Block> &blocks() const { return m_blocks; }
	bool portActive(int portNumber, bool output) const;

  private:
	QVector<Block> m_blocks;
};

#endif // RETMIDIMONITOR_H
