#ifndef LIVEMONITORWIDGET_H
#define LIVEMONITORWIDGET_H

#include "../device.h"
#include <QHash>
#include <QWidget>

class QLabel;
class QTableWidget;

class LiveMonitorWidget : public QWidget {
	Q_OBJECT

  public:
	explicit LiveMonitorWidget(Device *device, QWidget *parent = nullptr);

	// Query the device for port activity and repaint the LEDs.
	void refreshMonitor();
	// Copy the captured SysEx traffic into the log table.
	void refreshLog();

  private:
	void buildUi();

	Device *m_pDevice;
	QTableWidget *m_pLog;
	QWidget *m_pLedGrid;
	QHash<int, QLabel *> m_portLeds;
};

#endif // LIVEMONITORWIDGET_H
