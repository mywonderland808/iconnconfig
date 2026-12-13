#ifndef PORTSWIDGET_H
#define PORTSWIDGET_H

#include "../device.h"
#include "../sysex/retsetmidiportinfo.h"
#include "multiinfowidget.h"

#include <QDockWidget>
#include <QTabWidget>

class PortsWidget : public MultiInfoWidget {
	Q_OBJECT

  public:
	explicit PortsWidget(MioMain *parent = nullptr, Device *m_pDevice = nullptr,
						 QString windowTitle = tr("MIDI-Ports"));
	~PortsWidget();

  protected:
	QWidget *createWidget(MultiInfoListEntry *entry);

  private slots:
	void applyRememberedTab();

  private:
	void getMidiPortSections(Device *m_pDevice);
	void getMidiPorts(
		std::vector<std::shared_ptr<RetSetMidiPortInfo>> *midiPortInfos);

	int m_lastTabIndex = 0;
	int m_filterDirectionIndex = 0;
	int m_remapDirectionIndex = 0;
};

#endif // PORTSWIDGET_H
