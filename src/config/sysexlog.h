#ifndef SYSEXLOG_H
#define SYSEXLOG_H

#include <QByteArray>
#include <QDateTime>
#include <QMutex>
#include <QString>
#include <QVector>

#include <cstddef>
#include <vector>

class SysExLog {
  public:
	struct Entry {
		QDateTime time;
		QString direction;
		QByteArray data;
	};

	static SysExLog &instance();

	void append(bool sent, const std::vector<unsigned char> &message);
	QVector<Entry> entries() const;
	void clear();

  private:
	SysExLog() = default;
	mutable QMutex m_mutex;
	QVector<Entry> m_entries;
	static constexpr int kMaxEntries = 400;
};

#endif // SYSEXLOG_H
