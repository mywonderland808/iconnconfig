#ifndef PORTINFOWIDGET_H
#define PORTINFOWIDGET_H

#include "../sysex/retsetmidiportinfo.h"
#include <QRegularExpressionValidator>
#include <QTimer>
#include <QWidget>

namespace Ui {
class PortInfoWidget;
}

class PortInfoWidget : public QWidget {
	Q_OBJECT

  public:
	explicit PortInfoWidget(std::shared_ptr<RetSetMidiPortInfo> portInfo,
							QWidget *parent = nullptr);
	~PortInfoWidget();

  private:
	Ui::PortInfoWidget *ui;
	std::shared_ptr<RetSetMidiPortInfo> m_pMidiPortInfo;
	void createConnections();
	QTimer *m_pUpdateTimer = nullptr;
	QRegularExpressionValidator *m_pRegExValidator = nullptr;

  public slots:
	void portNameChanged();
	void inputStateChanged(bool checked);
	void outputStateChanged(bool checked);
	void timerElapsed();

  signals:
	void changePortName(std::string portName);
};

#endif // PORTINFOWIDGET_H
