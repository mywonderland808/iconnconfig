#include "sysexlog.h"

#include <QMutexLocker>

SysExLog &SysExLog::instance() {
	static SysExLog log;
	return log;
}

void SysExLog::append(bool sent,
					  const std::vector<unsigned char> &message) {
	QMutexLocker locker(&m_mutex);
	Entry entry;
	entry.time = QDateTime::currentDateTime();
	entry.direction = sent ? QStringLiteral("TX") : QStringLiteral("RX");
	entry.data = QByteArray(reinterpret_cast<const char *>(message.data()),
							static_cast<int>(message.size()));
	if (m_entries.size() >= kMaxEntries)
		m_entries.remove(0, m_entries.size() - kMaxEntries + 1);
	m_entries.append(entry);
}

QVector<SysExLog::Entry> SysExLog::entries() const {
	QMutexLocker locker(&m_mutex);
	return m_entries;
}

void SysExLog::clear() {
	QMutexLocker locker(&m_mutex);
	m_entries.clear();
}
