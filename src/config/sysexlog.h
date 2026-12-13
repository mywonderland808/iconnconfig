#ifndef SYSEXLOG_H
#define SYSEXLOG_H

#include <QByteArray>
#include <QDateTime>
#include <QMutex>
#include <QString>
#include <QVector>
#include <QtGlobal>

#include <cstddef>
#include <vector>

class SysExLog {
  public:
	struct Entry {
		QDateTime time;
		QString direction;
		QString command;
		QString transaction;
		int dataLength = 0;
		bool checksumOk = false;
		QString summary;
		QByteArray data;
	};

	static SysExLog &instance();

	void append(bool sent, const std::vector<unsigned char> &message);
	QVector<Entry> entries() const;
	quint64 generation() const;
	void clear();

  private:
	SysExLog() = default;
	mutable QMutex m_mutex;
	QVector<Entry> m_entries;
	quint64 m_generation = 0;
	static constexpr int kMaxEntries = 400;
};

#endif // SYSEXLOG_H
