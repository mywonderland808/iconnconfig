#include "retmidimonitor.h"
#include "retsetmidiinfo.h"

RetMidiMonitor::RetMidiMonitor(Command cmd, BYTE_VECTOR *message,
							   Device *device)
	: SysExMessage(cmd, message, device) {}

void RetMidiMonitor::parseAnswerData() {
	if (!m_pData || m_pData->size() < 2)
		return;
	int blockCount = m_pData->at(1);
	size_t pos = 2;
	for (int i = 0; i < blockCount && pos < m_pData->size(); ++i) {
		Block block;
		unsigned char flags = m_pData->at(pos++);
		block.inputs = (flags & 0x01) != 0;
		block.outputs = (flags & 0x02) != 0;
		// The bitmap is an even number of bytes; the upper 4 bits of each
		// byte are unused and four ports fit into one byte.
		size_t bytes = 1;
		if (m_pDevice && m_pDevice->getMidiInfo()) {
			int ports = m_pDevice->getMidiInfo()->getMidiPorts();
			bytes = static_cast<size_t>(((ports - 1) / 8) + 1) * 2;
		}
		if (pos + bytes > m_pData->size())
			break;
		block.bitmap.assign(m_pData->begin() + pos,
							m_pData->begin() + pos + bytes);
		pos += bytes;
		m_blocks.append(block);
	}
}

bool RetMidiMonitor::portActive(int portNumber, bool output) const {
	if (portNumber < 1)
		return false;
	int index = portNumber - 1;
	for (const Block &block : m_blocks) {
		if (output ? !block.outputs : !block.inputs)
			continue;
		for (size_t byte = 0; byte < block.bitmap.size(); ++byte) {
			int firstPort = static_cast<int>(byte) * 4;
			unsigned char bits = block.bitmap.at(byte) & 0x0f;
			for (int bit = 0; bit < 4; ++bit) {
				if (firstPort + bit == index)
					return (bits & (1 << bit)) != 0;
			}
		}
	}
	return false;
}
