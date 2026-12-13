#ifndef MIDIACTIVITYWIDGET_H
#define MIDIACTIVITYWIDGET_H

#include "../device.h"
#include <QHash>
#include <QVector>
#include <QWidget>

class QLabel;

class MidiActivityWidget : public QWidget {
	Q_OBJECT

  public:
	explicit MidiActivityWidget(Device *device, QWidget *parent = nullptr);
	void refresh();

  private:
	void buildUi();
	Device *m_pDevice;
	QWidget *m_pLedGrid;
	QHash<int, QLabel *> m_portLeds;
	QHash<int, QLabel *> m_groupLeds;
	QHash<int, QString> m_portColors;
	QHash<int, QString> m_groupColors;
	QHash<int, QVector<int>> m_groupPorts;
};

#endif // MIDIACTIVITYWIDGET_H
