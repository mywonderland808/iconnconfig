#ifndef MIDIACTIVITYWIDGET_H
#define MIDIACTIVITYWIDGET_H

#include "../device.h"
#include <QHash>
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
};

#endif // MIDIACTIVITYWIDGET_H
