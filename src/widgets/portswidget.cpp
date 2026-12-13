#include "portswidget.h"
#include "../sysex/retcommandlist.h"
#include "../sysex/retsetmidiinfo.h"
#include "portdisplayhelper.h"
#include "portfilterwidget.h"
#include "portinfowidget.h"
#include "portremapwidget.h"
#include "portroutingwidget.h"

#include <QLabel>
#include <QListWidgetItem>
#include <QScrollArea>

PortsWidget::PortsWidget(MioMain *parent, Device *device, QString windowTitle)
	: MultiInfoWidget(parent, device, windowTitle) {
	connect(this, &MultiInfoWidget::infoTabChanged, this,
			&PortsWidget::applyRememberedTab);
	m_pInfoSections = new std::vector<MultiInfoListEntry *>();
	if (device->getCommands()->isCommandSupported(
			Command::GET_MIDI_PORT_INFO)) {
		getMidiPortSections(device);
	}
}

PortsWidget::~PortsWidget() {
	/* if (infoSections != nullptr) {
		infoSections->clear();
		delete infoSections;
	}*/
}

void PortsWidget::getMidiPorts(
	std::vector<std::shared_ptr<RetSetMidiPortInfo>> *midiPortInfos) {
	std::vector<std::shared_ptr<RetSetMidiPortInfo>>::iterator it;
	for (it = midiPortInfos->begin(); it != midiPortInfos->end(); ++it) {
		std::shared_ptr<RetSetMidiPortInfo> midiPortInfo = *it;
		MultiInfoListEntry *entry = new MultiInfoListEntry(
			MultiInfoListEntry::PORT_ROUTING, midiPortInfo->getPortName());
		entry->icon =
			PortDisplayHelper::getPortIcon(midiPortInfo->getPortType());
		entry->message = midiPortInfo;
		// TODO: mark port as disabled
		// entry->enabled = midiPortInfo->getInputEnabled();
		m_pInfoSections->push_back(entry);
	}
}

void PortsWidget::getMidiPortSections(Device *device) {
	MidiPortInfos *midiPortInfoSections = device->getMidiPortInfos();
	std::map<int, std::vector<std::shared_ptr<RetSetMidiPortInfo>> *>::iterator
		it;
	for (it = midiPortInfoSections->begin(); it != midiPortInfoSections->end();
		 ++it) {
		int section = it->first;
		int jack = section & 255;
		MidiPortType portType = static_cast<MidiPortType>(section >> 8);
		std::string portTypeName =
			PortDisplayHelper::getMidiPortTypeName(portType);
		if (jack > 0)
			portTypeName += " " + std::to_string(jack);
		m_pInfoSections->push_back(
			new MultiInfoListEntry(MultiInfoListEntry::SECTION, portTypeName));
		std::vector<std::shared_ptr<RetSetMidiPortInfo>> *midiPortInfos =
			it->second;
		getMidiPorts(midiPortInfos);
	}
}

QWidget *PortsWidget::createWidget(MultiInfoListEntry *entry) {
	std::shared_ptr<RetSetMidiPortInfo> midiPortInfo =
		std::dynamic_pointer_cast<RetSetMidiPortInfo>(entry->message);
	int portNumber = static_cast<int>(midiPortInfo->getPortId());
	QTabWidget *portTabWidget = new QTabWidget(this);
	PortInfoWidget *portInfoWidget = new PortInfoWidget(midiPortInfo);
	connect(portInfoWidget, &PortInfoWidget::changePortName, entry,
			&MultiInfoListEntry::changeName);
	portTabWidget->addTab(portInfoWidget, "MIDI-Port Info");
	if (m_pDevice->getCommands()->isCommandSupported(
			Command::GET_MIDI_PORT_ROUTE)) {
		PortRoutingWidget *w =
			new PortRoutingWidget(m_pDevice, portNumber, this->parentWidget());
		QScrollArea *a = new QScrollArea(portTabWidget);
		a->setWidget(w);
		portTabWidget->addTab(a, tr("MIDI-Port Routing"));
	}
	// TODO: smart_pointer
	if (m_pDevice->getCommands()->isCommandSupported(
			Command::GET_MIDI_PORT_FILTER)) {
		PortFilterWidget *portFilterWidget =
			new PortFilterWidget(m_pDevice, portNumber, this->parentWidget());
		connect(portFilterWidget->directionTabs(), &QTabWidget::currentChanged,
				this, [this](int index) { m_filterDirectionIndex = index; });
		portFilterWidget->directionTabs()->setCurrentIndex(
			qMin(m_filterDirectionIndex,
				 portFilterWidget->directionTabs()->count() - 1));
		portTabWidget->addTab(portFilterWidget, tr("MIDI-Port Filter"));
	}
	if (m_pDevice->getCommands()->isCommandSupported(
			Command::GET_MIDI_PORT_REMAP)) {
		PortRemapWidget *portRemapWidget =
			new PortRemapWidget(m_pDevice, portNumber, this->parentWidget());
		connect(portRemapWidget->directionTabs(), &QTabWidget::currentChanged,
				this, [this](int index) { m_remapDirectionIndex = index; });
		portRemapWidget->directionTabs()->setCurrentIndex(
			qMin(m_remapDirectionIndex,
				 portRemapWidget->directionTabs()->count() - 1));
		portTabWidget->addTab(portRemapWidget, tr("MIDI-Port Remap"));
	}

	// Keep the active page when moving between ports, so settings for the
	// same function can be compared without re-selecting the tab each time.
	connect(portTabWidget, &QTabWidget::currentChanged, this,
			[this](int index) { m_lastTabIndex = index; });
	portTabWidget->setCurrentIndex(
		qMin(m_lastTabIndex, portTabWidget->count() - 1));
	return portTabWidget;
}

void PortsWidget::applyRememberedTab() {
	// infoTabChanged fires after replacePanel(), so the active panel is the
	// one in the central widget. Reapply the remembered tab for every port,
	// including ports whose widget was created earlier.
	CentralWidget *central = MioMain::getMainWin()->getCentralDeviceWidget();
	QWidget *panel = central ? central->widget() : nullptr;
	// The panel itself is the port tab widget; findChild() would pick a
	// nested Input/Output tab widget instead.
	QTabWidget *tabs = qobject_cast<QTabWidget *>(panel);
	if (!tabs || tabs->count() == 0)
		return;
	int index = qMin(m_lastTabIndex, tabs->count() - 1);
	if (tabs->currentIndex() != index)
		tabs->setCurrentIndex(index);

	// Nested Input/Output tabs are remembered per panel type, independent
	// of tab order and of which port is currently selected.
	QWidget *page = tabs->currentWidget();
	if (auto *filter = qobject_cast<PortFilterWidget *>(page)) {
		QTabWidget *nested = filter->directionTabs();
		if (nested && nested->count() > 0 &&
			nested->currentIndex() != m_filterDirectionIndex)
			nested->setCurrentIndex(
				qMin(m_filterDirectionIndex, nested->count() - 1));
	} else if (auto *remap = qobject_cast<PortRemapWidget *>(page)) {
		QTabWidget *nested = remap->directionTabs();
		if (nested && nested->count() > 0 &&
			nested->currentIndex() != m_remapDirectionIndex)
			nested->setCurrentIndex(
				qMin(m_remapDirectionIndex, nested->count() - 1));
	}
}
