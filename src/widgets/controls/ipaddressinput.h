#ifndef IPADDRESSINPUT_H
#define IPADDRESSINPUT_H

#include <QLineEdit>
#include <QObject>
#include <QRegularExpression>

class IPAddressInput : public QLineEdit {
	Q_OBJECT

public:
	IPAddressInput(QWidget *parent);
	bool getValid() const;

private:
	QString m_sIpRange;
	QRegularExpression m_IpRegex;
	bool m_bValid = false;

private slots:
	void validate(QString text);

};

#endif // IPADDRESSINPUT_H
