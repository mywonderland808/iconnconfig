#include "iconnconfigmain.h"
#include "aboutdialog.h"
#include "config/configuration.h"
#include "config/deviceconfig.h"
#include "config/thememanager.h"
#include "devicedetection.h"
#include "sysex/communicationexception.h"
#include "sysex/getdevice.h"
#include "sysex/getusbhostmididevicedetail.h"
#include "sysex/midi.h"
#include "sysex/protocolexception.h"
#include "sysex/retcommandlist.h"
#include "sysex/retsetmidiinfo.h"
#include "sysex/retusbhostmididevicedetail.h"
#include "ui_iconnconfigmain.h"
#include "widgets/audioportswidget.h"
#include "widgets/audiowidget.h"
#include "widgets/centralwidget.h"
#include "widgets/deviceinfowidget.h"
#include "widgets/multiinfowidget.h"
#include "widgets/portswidget.h"
#include "widgets/usbhostwidget.h"

#include <functional> // for std::function
#include <cerrno>   // for errno
#include <csignal>  // for sigaction()
#include <cstring>  // for strerror()
#include <unistd.h> // for pipe()

#include <QActionGroup>
#include <QApplication>
#include <QDockWidget>
#include <QCloseEvent>
#include <QFile>
#include <QFileDialog>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QMenu>
#include <QMessageBox>
#include <QPixmap>
#include <QProgressDialog>
#include <QSettings>
#include <QShowEvent>
#include <QSocketNotifier>
#include <QStyle>
#include <QStyleHints>
#include <QTimer>
#include <QToolButton>
#include <QtDebug>

int MioMain::sigpipe[2];

MioMain *MioMain::pMainWindow = nullptr;

MioMain::MioMain(QCommandLineParser *parser, QWidget *parent)
	: QMainWindow(parent), m_pUi(new Ui::MioMain) {
	m_pUi->setupUi(this);
	ThemeManager::apply();
	pMainWindow = this;

	m_pLinkLed = new QLabel(this);
	m_pUsbLed = new QLabel(this);
	m_pLinkLed->setText(QStringLiteral("● Device"));
	m_pUsbLed->setText(QStringLiteral("● USB"));
	for (QLabel *led : {m_pLinkLed, m_pUsbLed}) {
		led->setStyleSheet(
			QStringLiteral("QLabel { color: #777; font-size: 11px; "
						   "padding-left: 4px; padding-right: 8px; }"));
		led->setToolTip(tr("Unknown"));
		m_pUi->statusBar->addPermanentWidget(led);
	}
	m_pLinkLed->setStatusTip(tr("Device connection status"));
	m_pUsbLed->setStatusTip(tr("USB MIDI device status"));

	m_pMonitorTimer = new QTimer(this);
	m_pMonitorTimer->setInterval(500);
	connect(m_pMonitorTimer, &QTimer::timeout, this,
			&MioMain::pollLiveMonitor);
	m_pMonitorTimer->start();
	setDockOptions(QMainWindow::AnimatedDocks | QMainWindow::ForceTabbedDocks |
				   QMainWindow::VerticalTabs);
	if (parser->isSet("filename")) {
		QString *fileName = new QString(parser->value("filename"));
		setConfigurationFile(fileName);
		m_bExportConfig = parser->isSet("export");
	}
    connectSignals();
	connect(qApp, &QGuiApplication::aboutToQuit, this,
			&MioMain::writeSettings);
#ifdef __LINUX_SESSION_MANAGEMENT__
	if (!installSignalHandlers())
        qWarning("%s", "Signal handlers not installed!");
#endif
	readSettings();
	createLanguageMenu();
	if (readDevicesFromSettings()) {
		openDefaultDevice();
		if (m_bExportConfig)
			QTimer::singleShot(100, this, &MioMain::writeConfigurtionToFile);
		else if (m_sConfigurationFile)
			QTimer::singleShot(100, this, &MioMain::readConfigurationFromFile);
	} else {
		QTimer::singleShot(100, this, SLOT(openDetectionWindow()));
	}
	delete parser;
}

MioMain::~MioMain() {
	if (m_pDeviceDetectionWindow)
		delete m_pDeviceDetectionWindow;
	if (m_pCentralDeviceWidget)
		delete m_pCentralDeviceWidget;
	m_DockWidgetAreasMap.clear();
	delete m_pUi;
}

void MioMain::openDefaultDevice() {
	writeDevicesToSettings();
	unsigned long defaultDeviceSN =
		Configuration::getInstance().getDefaultDevice();
	if (Configuration::getInstance().getDevices()->size() > 0) {
		try {
			std::shared_ptr<Device> d =
				Configuration::getInstance().getDevices()->at(defaultDeviceSN);
			addDevicesToSelectionMenu(defaultDeviceSN);
			openDeviceGUI(d.get());
		} catch (const std::out_of_range &oor) {
			std::cerr << oor.what() << std::endl;
		}
		m_pUi->menuSelect->setEnabled(true);
	} else
		m_pUi->menuSelect->setEnabled(false);
}

void MioMain::addDevicesToSelectionMenu(unsigned long defaultDeviceSN) {
	// This can be called again when the detection dialog is accepted.
	// Rebuild the menu instead of appending duplicate entries.
	m_pUi->menuSelect->clear();
	delete m_pDevicesGroup;
	m_pDevicesGroup = new QActionGroup(this);
	m_pDevicesGroup->setExclusive(true);

	Devices *devices = Configuration::getInstance().getDevices();
	for (Devices::iterator it = devices->begin(); it != devices->end(); ++it) {
		std::shared_ptr<Device> d = it->second;
		QAction *a = m_pUi->menuSelect->addAction(
			QString::fromStdString(d->getDeviceName()));
		a->setCheckable(true);
		a->setStatusTip(tr("Switch to this device"));
		m_pDevicesGroup->addAction(a);
		connect(a, &QAction::triggered, this,
				[this, d](bool) { openDeviceGUI(d.get()); });
		if (it->first == defaultDeviceSN)
			a->setChecked(true);
	}
}

void MioMain::addDock(QDockWidget *dockWidget, Qt::DockWidgetArea area) {
	if (MultiInfoWidget *miw = dynamic_cast<MultiInfoWidget *>(dockWidget))
		miw->createInfoSections();
	switch (area) {
	case Qt::NoDockWidgetArea:
		setCentralWidget(dockWidget);
		break;
	case Qt::LeftDockWidgetArea:
		this->addDockWidget(Qt::LeftDockWidgetArea, dockWidget);
		break;
	default:
		break;
	}
	std::vector<QDockWidget *> v = m_DockWidgetAreasMap[area];
	if (v.size() > 0)
		tabifyDockWidget(v[v.size() - 1], dockWidget);
	m_DockWidgetAreasMap[area].push_back(dockWidget);
}

void MioMain::clearDocWidgets() {
	removeToolBar(m_pToolBar);
	delete m_pToolBar;
	m_pToolBar = nullptr;
	for (std::map<Qt::DockWidgetArea, std::vector<QDockWidget *>>::iterator it =
			 m_DockWidgetAreasMap.begin();
		 it != m_DockWidgetAreasMap.end(); ++it) {
		std::vector<QDockWidget *> v = it->second;
		for (unsigned int j = 0; j < v.size(); j++) {
			QWidget *w = v.at(j);
			delete w;
		}
		v.clear();
	}
	m_DockWidgetAreasMap.clear();
}

void MioMain::replacePanel(QWidget *w) {
	CentralWidget *cw = dynamic_cast<CentralWidget *>(centralWidget());
	cw->replacePanel(w);
}

void MioMain::addDeviceToolButtons() {
	BYTE_VECTOR *saveRestoreList = this->m_pCurrentDevice->m_pSaveRestoreList;
	if (nullptr == saveRestoreList)
		return;
	for (unsigned int i = 0; i < saveRestoreList->size(); ++i) {
		switch (
			static_cast<SaveRestore::SaveResstoreId>((*saveRestoreList)[i])) {
		case SaveRestore::SAVE_TO_DEVICE: {
			QToolButton *btn = new QToolButton();
			btn->setToolButtonStyle(Qt::ToolButtonIconOnly);
			btn->setText("Save");
			btn->setToolTip(tr("Save current settings to device"));
			btn->setStatusTip(btn->toolTip());
			m_pToolBar->addWidget(btn);
			btn->setIcon(QIcon(":/pixmaps/saveto"));
			connect(btn, SIGNAL(pressed()), this, SLOT(storeToDevice()));
		} break;
		case SaveRestore::RESTORE_FROM_DEVICE: {
			QToolButton *btn = new QToolButton();
			btn->setToolButtonStyle(Qt::ToolButtonIconOnly);
			btn->setText("Restore");
			btn->setToolTip(tr("Restore settings from device"));
			btn->setStatusTip(btn->toolTip());
			m_pToolBar->addWidget(btn);
			btn->setIcon(QIcon(":/pixmaps/readfrom"));
			connect(btn, SIGNAL(pressed()), this, SLOT(restoreFromDevice()));
		} break;
		case SaveRestore::SET_TO_FACTORY_DEFAULT: {
			QToolButton *btn = new QToolButton();
			btn->setToolButtonStyle(Qt::ToolButtonIconOnly);
			btn->setText("Fact");
			btn->setToolTip(tr("Reset settings to factory default"));
			btn->setStatusTip(btn->toolTip());
			m_pToolBar->addWidget(btn);
			btn->setIcon(QIcon(":/pixmaps/restore"));
			connect(btn, SIGNAL(pressed()), this,
					SLOT(resetToFactoryDefaults()));
		} break;
		default:
			break;
		}
	}
}

void MioMain::openDeviceGUI(Device *d) {
	clearDocWidgets();
	m_pToolBar = new QToolBar(tr("Device Actions"), this);
	m_pToolBar->setObjectName("DeviceActions");
	this->addToolBar(m_pToolBar);

	this->m_pCurrentDevice = d;
	d->connect();
	std::shared_ptr<RetCommandList> c = d->getCommands();
	if (c == nullptr) {
		// TODO throw error
		exit(2);
	}
	setWindowTitle(this->m_sTitle + QString(": ") +
				   QString::fromStdString(d->getDeviceName()));

	m_pCentralDeviceWidget = new CentralWidget(this, d);
	this->addDock(m_pCentralDeviceWidget);

	DeviceInfoWidget *deviceInfoWidget =
		new DeviceInfoWidget(this, d, d->getDeviceInfo());
	this->addDock(deviceInfoWidget, Qt::LeftDockWidgetArea);

	if (d->hasMidiSupport()) {
		PortsWidget *portsWidget = new PortsWidget(this, d);
		this->addDock(portsWidget, Qt::LeftDockWidgetArea);
	}
	if (d->hasAudioSupport()) {
		AudioPortsWidget *audioPortsWidget = new AudioPortsWidget(this, d);
		this->addDock(audioPortsWidget, Qt::LeftDockWidgetArea);
		if (d->getCommands()->isCommandSupported(GET_AUDIO_PATCHBAY_PARM) ||
			d->getCommands()->isCommandSupported(GET_MIXER_PARM)) {
			AudioWidget *audioRoutingsWidget = new AudioWidget(this, d);
			this->addDock(audioRoutingsWidget, Qt::LeftDockWidgetArea);
		}
	}
	addDeviceToolButtons();

	QSettings *settings = Configuration::getInstance().getSettings();
	settings->beginGroup("Docks");
	// restoreState(settings->value("DockWindows").toByteArray());
	settings->endGroup();
	delete settings;
	deviceInfoWidget->show();
	deviceInfoWidget->raise();
}

void MioMain::storeToDevice() {
	QMessageBox msgBox;
	msgBox.setText(tr("Store current settings to device?"));
	msgBox.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
	msgBox.setDefaultButton(QMessageBox::Save);
	int ret = msgBox.exec();
	if (ret == QMessageBox::Ok)
		saveRestore(SaveRestore::SAVE_TO_DEVICE);
}

void MioMain::reinitDevice() {
	// The nested event loop of the progress dialog would let the monitor
	// timer query a device whose MIDI ports are being closed/reopened.
	if (m_pMonitorTimer)
		m_pMonitorTimer->stop();
	QProgressDialog progress(
		tr("Waiting 10 seconds for device to be responsive again"),
		tr("Exit application"), 0, 10, this);
	progress.setWindowModality(Qt::WindowModal);

	for (int i = 0; i < 10; i++) {
		SLEEP(1000);
		progress.setValue(i);
		if (progress.wasCanceled())
			exit(-1);
		if (i == 5)
			m_pCurrentDevice->disconnect();
	}
	m_pCurrentDevice->connect();
	progress.setValue(10);
	openDeviceGUI(m_pCurrentDevice);
	bool valid = m_pCurrentDevice->isDeviceValid();
	if (m_pMonitorTimer)
		m_pMonitorTimer->start();
	if (!valid)
		exit(-1);
}

void MioMain::readConfigurationFromFile() {
	if (!m_sConfigurationFile || !m_pCurrentDevice)
		return;
	QFile file(*m_sConfigurationFile);
	if (!file.open(QIODevice::ReadOnly)) {
		std::cerr << "Cannot open configuration file: "
				  << file.errorString().toStdString() << std::endl;
		return;
	}
	QJsonParseError parseError;
	QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
	if (parseError.error != QJsonParseError::NoError) {
		std::cerr << "Invalid configuration file: "
				  << parseError.errorString().toStdString() << std::endl;
		return;
	}
	QString error;
	QStringList warnings;
	if (!DeviceConfig::importFromJson(m_pCurrentDevice, doc.object(), error,
									  warnings)) {
		std::cerr << "Import failed: " << error.toStdString() << std::endl;
		return;
	}
	for (const QString &warning : warnings)
		std::cerr << "Warning: " << warning.toStdString() << std::endl;
	reinitDevice();
}

void MioMain::writeConfigurtionToFile() {
	if (!m_sConfigurationFile || !m_pCurrentDevice)
		return;
	QString error;
	QJsonObject config;
	if (!DeviceConfig::exportToJson(m_pCurrentDevice, config, error)) {
		std::cerr << "Export failed: " << error.toStdString() << std::endl;
		return;
	}
	QFile file(*m_sConfigurationFile);
	if (!file.open(QIODevice::WriteOnly)) {
		std::cerr << "Cannot write configuration file: "
				  << file.errorString().toStdString() << std::endl;
		return;
	}
	file.write(QJsonDocument(config).toJson(QJsonDocument::Indented));
}

void MioMain::pollLiveMonitor() {
	if (!m_pCurrentDevice)
		return;
	++m_monitorTicks;

	if (!m_pActivityDock) {
		m_pActivityDock = new QDockWidget(tr("MIDI Activity"), this);
		m_pActivityDock->setObjectName(QStringLiteral("activityDock"));
		m_pActivity = new MidiActivityWidget(m_pCurrentDevice,
											 m_pActivityDock);
		m_pActivityDock->setWidget(m_pActivity);
		addDockWidget(Qt::BottomDockWidgetArea, m_pActivityDock);
		m_pUi->menuPanels->addAction(m_pActivityDock->toggleViewAction());

		m_pLogDock = new QDockWidget(tr("SysEx Log"), this);
		m_pLogDock->setObjectName(QStringLiteral("logDock"));
		m_pLogWidget = new SysExLogWidget(m_pLogDock);
		m_pLogDock->setWidget(m_pLogWidget);
		addDockWidget(Qt::BottomDockWidgetArea, m_pLogDock);
		m_pUi->menuPanels->addAction(m_pLogDock->toggleViewAction());

		// The log needs room for eight columns; give both bottom docks
		// a usable share instead of squeezing the log into a corner.
		m_pActivityDock->setMinimumWidth(380);
		m_pLogDock->setMinimumWidth(760);

		QSettings settings;
		settings.beginGroup("Docks");
		QByteArray state = settings.value("DockWindows").toByteArray();
		settings.endGroup();
		if (!state.isEmpty())
			restoreState(state);
		QTimer::singleShot(0, this, [this]() {
			resizeDocks({m_pActivityDock, m_pLogDock}, {600, 900},
						Qt::Horizontal);
		});
	}

	m_pActivity->refresh();
	m_pLogWidget->refresh();

	// Device link: a single GetDevice round-trip, no slow retry loop.
	if (m_monitorTicks % 20 == 1) {
		bool ok = false;
		try {
			GetDevice query(m_pCurrentDevice);
			query.setDebug(false);
			ok = (query.execute() == 0);
		} catch (...) {
			ok = false;
		}
		m_pLinkLed->setStyleSheet(
			ok ? QStringLiteral("QLabel { color: #40c040; font-size: 11px; padding-left: 4px; padding-right: 8px; }")
			   : QStringLiteral("QLabel { color: #c04040; font-size: 11px; padding-left: 4px; padding-right: 8px; }"));
		m_pLinkLed->setToolTip(ok ? tr("Device is connected and responding")
								  : tr("Device does not respond"));
	}

	// USB host devices: poll slowly, the query walks all host IDs.
	if (m_monitorTicks % 120 == 1) {
		int count = 0;
		std::shared_ptr<RetSetMidiInfo> info = m_pCurrentDevice->getMidiInfo();
		int jacks = info ? info->getUsbHostJacks() : 1;
		int ids = info ? info->getUsbMidiHostPorts() : 10;
		if (jacks < 1)
			jacks = 1;
		if (ids < 1)
			ids = 10;
		for (int jack = 1; jack <= jacks; ++jack) {
			for (int id = 1; id <= ids; ++id) {
				GetUsbHostMidiDeviceDetail query(m_pCurrentDevice);
				query.setDebug(false);
				query.setHostJack(jack);
				query.setHostId(id);
				try {
					auto answer = std::dynamic_pointer_cast<
						RetUsbHostMidiDeviceDetail>(query.querySmart());
					if (answer && answer->isConnected())
						++count;
				} catch (...) {
					// ignore unsupported combinations
				}
			}
		}
		m_pUsbLed->setStyleSheet(
			count > 0
				? QStringLiteral("QLabel { color: #40c040; font-size: 11px; padding-left: 4px; padding-right: 8px; }")
				: QStringLiteral("QLabel { color: #777; font-size: 11px; padding-left: 4px; padding-right: 8px; }"));
		m_pUsbLed->setToolTip(
			count > 0 ? tr("%1 USB MIDI device(s) connected").arg(count)
					  : tr("No USB MIDI device connected"));
	}
}

void MioMain::restoreFromDevice() {
	QMessageBox msgBox;
	msgBox.setText(tr("Read all settings from device?"));
	msgBox.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
	msgBox.setDefaultButton(QMessageBox::Save);
	int ret = msgBox.exec();
	if (ret == QMessageBox::Ok) {
		saveRestore(SaveRestore::RESTORE_FROM_DEVICE);
		reinitDevice();
	}
}

void MioMain::resetToFactoryDefaults() {
	QMessageBox msgBox;
	msgBox.setText(tr("Reset all settings to factory default?"));
	msgBox.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
	msgBox.setDefaultButton(QMessageBox::Save);
	int ret = msgBox.exec();
	if (ret == QMessageBox::Ok) {
		saveRestore(SaveRestore::SET_TO_FACTORY_DEFAULT);
		reinitDevice();
	}
}

void MioMain::saveRestore(SaveRestore::SaveResstoreId saveRestoreId) {
	SaveRestore *saveRestore = new SaveRestore(m_pCurrentDevice);
	saveRestore->setSaveRestoreId(saveRestoreId);
	saveRestore->execute();
}

void MioMain::closeEvent(QCloseEvent *event) {
	writeSettings();
	event->accept();
}

void MioMain::changeEvent(QEvent *event) {
	if (nullptr != event) {
		switch (event->type()) {
		// this event is send if a translator is loaded
		case QEvent::LanguageChange:
			m_pUi->retranslateUi(this);
			break;
		// this event is send, if the system, language changes
		case QEvent::LocaleChange: {
			QString locale = QLocale::system().name();
			locale.truncate(locale.lastIndexOf('_'));
			loadLanguage(locale);
		} break;
		default:
			break;
		}
	}

	QMainWindow::changeEvent(event);
}

void MioMain::showEvent(QShowEvent *event) {
	QMainWindow::showEvent(event);
	QSettings *settings = Configuration::getInstance().getSettings();
	settings->beginGroup("MainWindow");
	QByteArray geometry = settings->value("geometry").toByteArray();
	settings->endGroup();
	delete settings;
	if (!geometry.isEmpty())
		restoreGeometry(geometry);
}

void MioMain::slotLanguageChanged(QAction *action) {
	if (nullptr != action) {
		// load the language dependant on the action content
		loadLanguage(action->data().toString());
		setWindowIcon(action->icon());
	}
}

void MioMain::createLanguageMenu() {
	QActionGroup *langGroup = new QActionGroup(m_pUi->menuLanguage);
	langGroup->setExclusive(true);

	connect(langGroup, SIGNAL(triggered(QAction *)), this,
			SLOT(slotLanguageChanged(QAction *)));

	// format systems language
	QString defaultLocale = QLocale::system().name(); // e.g. "de_DE"
	// defaultLocale.truncate(defaultLocale.lastIndexOf("_")); // e.g. "de"

	QDir dir(":/translations/tr");
	QStringList fileNames = dir.entryList(QStringList("iconnconfig_*.qm"));

	for (int i = 0; i < fileNames.size(); ++i) {
		// get locale extracted by filename
		QString locale;
		locale = fileNames[i];                     // "TranslationExample_de.qm"
		locale.truncate(locale.lastIndexOf('.'));  // "TranslationExample_de"
		locale.remove(0, locale.indexOf("_") + 1); // "de"

		QString lang = QLocale::languageToString(QLocale(locale).language());

		QAction *action = new QAction(lang, this);
		action->setCheckable(true);
		action->setData(locale);
		action->setEnabled(false);

		m_pUi->menuLanguage->addAction(action);
		langGroup->addAction(action);

		// set default translators and language checked
		if (defaultLocale == locale) {
			action->setChecked(true);
		}
	}
	m_pUi->menuLanguage->setVisible(false);
}

void MioMain::loadLanguage(const QString &rLanguage) {
	if (m_currLang != rLanguage) {
		m_currLang = rLanguage;
		QLocale locale = QLocale(m_currLang);
		QLocale::setDefault(locale);
		QString languageName = QLocale::languageToString(locale.language());
		QString filePath =
			QString(":/translations/tr/iconnconfig_%1.qm").arg(rLanguage);
		QString langPath = QString("qt_%1.qm").arg(rLanguage);
		switchTranslator(
			m_translator,
			QString(":/translations/tr/iconnconfig_%1.qm").arg(rLanguage));
		switchTranslator(m_translatorQt, QString("qt_%1.qm").arg(rLanguage));
		this->m_pUi->statusBar->showMessage(
			tr("Current Language changed to %1").arg(languageName));
	}
}

void MioMain::openDetectionWindow() {
	m_pDeviceDetectionWindow = new DeviceDetection(this);
	m_pDeviceDetectionWindow->exec();
}

void MioMain::writeSettings() {
	QSettings *settings = Configuration::getInstance().getSettings();
	settings->beginGroup("MainWindow");
	settings->setValue("geometry", saveGeometry());
	settings->setValue("size", size());
	settings->setValue("pos", pos());
	settings->endGroup();
	settings->beginGroup("Docks");
	settings->setValue("DockWindows", saveState());
	settings->endGroup();
	delete settings;
}

void MioMain::writeDevicesToSettings() {
	QSettings *settings = Configuration::getInstance().getSettings();
	Devices *devices = Configuration::getInstance().getDevices();
	settings->remove("Devices");
	settings->beginWriteArray("Devices");
	int i = 0;
	for (Devices::iterator it = devices->begin(); it != devices->end(); ++it) {
		settings->setArrayIndex(i);
		std::shared_ptr<Device> d = it->second;
		settings->setValue("Device Name",
						   QString::fromStdString(d->getDeviceName()));
		settings->setValue(
			"Serial Number",
			static_cast<qlonglong>(d->getSerialNumber()->getLongValue()));
		settings->setValue("Input Port", d->getInPortNumer());
		settings->setValue("Output Port", d->getOutPortNumer());
		settings->setValue(
			"Product Id",
			static_cast<qlonglong>(d->getProductId()->getLongValue()));
		++i;
	}
	settings->endArray();
	delete settings;
}

void MioMain::connectSlots() {
	// connect(this->)
}

void MioMain::readSettings() {
	this->m_sTitle = windowTitle();
	QSettings *settings = Configuration::getInstance().getSettings();
	settings->beginGroup("MainWindow");
	resize(settings->value("size", QSize(400, 400)).toSize());
	move(settings->value("pos", QPoint(200, 200)).toPoint());
	settings->endGroup();
	delete settings;
}

bool MioMain::readDevicesFromSettings() {
	Devices *devices = Configuration::getInstance().getDevices();
	devices->clear();
	QSettings *settings = Configuration::getInstance().getSettings();
	int size = settings->beginReadArray("Devices");
	if (size == 0) {
		settings->endArray();
		delete settings;
		return false;
	}
	for (int i = 0; i < size; ++i) {
		std::shared_ptr<Device> device = nullptr;
		settings->setArrayIndex(i);
		unsigned int productId =
			static_cast<unsigned int>(settings->value("Product Id").toInt());
		unsigned long serialNumber = static_cast<unsigned long>(
			settings->value("Serial Number").toLongLong());
		unsigned int inputPort =
			static_cast<unsigned int>(settings->value("Input Port").toInt());
		unsigned int outputPort =
			static_cast<unsigned int>(settings->value("Output Port").toInt());
		try {
			device = std::make_shared<Device>(inputPort, outputPort,
											  serialNumber, productId);
		} catch (CommunicationException *e) {
			std::cerr << e->getErrorMessage();
		}
		if (device)
			try {
				device->queryDeviceInfo();
				devices->insert(std::pair<long, std::shared_ptr<Device>>(
					serialNumber, device));
			} catch (CommunicationException *e) {
				std::cerr << e->getErrorMessage();
				std::cerr << "Device: Product Id: " << productId
						  << ", Serial Number: " << serialNumber
						  << " did not answer" << std::endl;
				std::cerr << "Device not added" << std::endl;
			} catch (ProtocolException *e) {
				std::cerr << e->getErrorMessage();
				std::cerr << "Device: Product Id: " << productId
						  << ", Serial Number: " << serialNumber
						  << " had an error in the communication stream"
						  << std::endl;
				std::cerr << "Device not added" << std::endl;
			}
	}
	settings->endArray();
	delete settings;
	if (devices->size() == 0)
		return false;
	return true;
}
void MioMain::on_actionQuit_triggered() { close(); }

// kind of singleton reference.
MioMain *MioMain::getMainWin() { return pMainWindow; }

CentralWidget *MioMain::getCentralDeviceWidget() const {
	return m_pCentralDeviceWidget;
}

#ifdef __LINUX_SESSION_MANAGEMENT__
/******************************************************************************
 *************** Methods for handling ladish events ***************************
 *****************************************************************************/

/* Handler for system signals (SIGUSR1, SIGINT...)
 * Write a message to the pipe and leave as soon as possible
 */
void MioMain::handleSignal(int sig) {
	if (write(sigpipe[1], &sig, sizeof(sig)) == -1)
		qWarning("write() failed: %s", std::strerror(errno));
}

/* Install signal handlers (may be more than one; called from the
 * constructor of your MainWindow class*/
bool MioMain::installSignalHandlers() {
	/*install pipe to forward received system signals*/
	if (pipe(sigpipe) < 0) {
		qWarning("pipe() failed: %s", std::strerror(errno));
		return false;
	}

	/*install notifier to handle pipe messages*/
	QSocketNotifier *signalNotifier =
		new QSocketNotifier(sigpipe[0], QSocketNotifier::Read, this);
	connect(signalNotifier, SIGNAL(activated(int)), this,
			SLOT(signalAction(int)));

	/*install signal handlers*/
	struct sigaction action;
	memset(&action, 0, sizeof(action));
	action.sa_handler = handleSignal;

	if (sigaction(SIGUSR1, &action, nullptr) == -1) {
		qWarning("sigaction() failed: %s", std::strerror(errno));
		return false;
	}

	/* optional: register more signals to handle: */

	return true;
}

/* Slot to give response to the incoming pipe message;
e.g.: save current file */
void MioMain::signalAction(int fd) {
	int message;

	if (read(fd, &message, sizeof(message)) == -1) {
		qWarning("read() failed: %s", std::strerror(errno));
		return;
	}

	switch (message) {
	case SIGUSR1:
		writeConfigurtionToFile();
		break;
	/* optional: handle more signals: */
	default:
		qWarning("Unexpected signal received: %d", message);
		break;
	}
}
#endif

void MioMain::openAboutDialog() {
	AboutDialog aboutDialog(this);
	aboutDialog.exec();
}

void MioMain::connectSignals() {
	// Every menu action gets a status-bar description by default.
	std::function<void(QMenu *)> setMenuTips = [&setMenuTips](QMenu *menu) {
		for (QAction *action : menu->actions()) {
			if (QMenu *submenu = action->menu())
				setMenuTips(submenu);
			QString text = action->text();
			text.remove(QLatin1Char('&')).remove(QStringLiteral("..."));
			if (!text.isEmpty())
				action->setStatusTip(text);
		}
	};
	for (QAction *menuAction : m_pUi->menuBar->actions()) {
		if (QMenu *menu = menuAction->menu())
			setMenuTips(menu);
	}
	m_pUi->actionExportConfig->setStatusTip(
		tr("Save the device configuration to a JSON file"));
	m_pUi->actionImportConfig->setStatusTip(
		tr("Read a JSON file and write its settings to the device"));
	m_pUi->actionUsbHostDevices->setStatusTip(
		tr("Assign connected USB MIDI devices to USB host ports"));
	m_pUi->actionRedetectDevices->setStatusTip(
		tr("Search all MIDI ports for iConnectivity devices"));
	m_pUi->actionThemeSystem->setStatusTip(
		tr("Follow the desktop's light or dark setting"));
	m_pUi->actionThemeLight->setStatusTip(tr("Always use the light theme"));
	m_pUi->actionThemeDark->setStatusTip(tr("Always use the dark theme"));

	connect(this->m_pUi->actionAbout, SIGNAL(triggered()), this,
			SLOT(openAboutDialog()));
	connect(this->m_pUi->actionRedetectDevices, SIGNAL(triggered()), this,
			SLOT(openDetectionWindow()));
	connect(this->m_pUi->actionUsbHostDevices, SIGNAL(triggered()), this,
			SLOT(openUsbHostDialog()));
	connect(this->m_pUi->actionExportConfig, SIGNAL(triggered()), this,
			SLOT(exportConfiguration()));
	connect(this->m_pUi->actionImportConfig, SIGNAL(triggered()), this,
			SLOT(importConfiguration()));

	auto *themeGroup = new QActionGroup(this);
	themeGroup->setExclusive(true);
	QAction *themeActions[] = {m_pUi->actionThemeSystem,
							   m_pUi->actionThemeLight,
							   m_pUi->actionThemeDark};
	for (int i = 0; i < 3; ++i) {
		themeGroup->addAction(themeActions[i]);
		themeActions[i]->setChecked(i == ThemeManager::mode());
		connect(themeActions[i], &QAction::triggered, this,
				[this, i](bool) {
					ThemeManager::setMode(static_cast<ThemeManager::Mode>(i));
				});
	}
	connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
			this, [](Qt::ColorScheme) {
				if (ThemeManager::mode() == ThemeManager::System)
					ThemeManager::apply();
			});
}

void MioMain::exportConfiguration() {
	if (!m_pCurrentDevice) {
		QMessageBox::information(this, tr("Configuration"),
								 tr("No device is open."));
		return;
	}
	QString path = QFileDialog::getSaveFileName(
		this, tr("Export Configuration"), QString(),
		tr("JSON files (*.json);;All files (*)"));
	if (path.isEmpty())
		return;
	QString error;
	QJsonObject config;
	if (!DeviceConfig::exportToJson(m_pCurrentDevice, config, error)) {
		QMessageBox::warning(this, tr("Configuration"), error);
		return;
	}
	QFile file(path);
	if (!file.open(QIODevice::WriteOnly) ||
		file.write(QJsonDocument(config).toJson(QJsonDocument::Indented)) < 0) {
		QMessageBox::warning(this, tr("Configuration"),
							 tr("Could not write %1").arg(path));
		return;
	}
	QMessageBox::information(this, tr("Configuration"),
							 tr("Configuration exported to %1.").arg(path));
}

void MioMain::importConfiguration() {
	if (!m_pCurrentDevice) {
		QMessageBox::information(this, tr("Configuration"),
								 tr("No device is open."));
		return;
	}
	QString path = QFileDialog::getOpenFileName(
		this, tr("Import Configuration"), QString(),
		tr("JSON files (*.json);;All files (*)"));
	if (path.isEmpty())
		return;
	if (QMessageBox::question(
			this, tr("Import Configuration"),
			tr("This will overwrite the device settings and store them in "
			   "flash memory. Continue?"),
			QMessageBox::Ok | QMessageBox::Cancel) != QMessageBox::Ok)
		return;
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly)) {
		QMessageBox::warning(this, tr("Configuration"),
							 tr("Could not read %1").arg(path));
		return;
	}
	QJsonParseError parseError;
	QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
	if (parseError.error != QJsonParseError::NoError) {
		QMessageBox::warning(this, tr("Configuration"),
							 tr("Invalid JSON: %1")
								 .arg(parseError.errorString()));
		return;
	}
	QString error;
	QStringList warnings;
	if (!DeviceConfig::importFromJson(m_pCurrentDevice, doc.object(), error,
									  warnings)) {
		QMessageBox::warning(this, tr("Configuration"), error);
		return;
	}
	reinitDevice();
	QString message = tr("Configuration imported from %1.").arg(path);
	if (!warnings.isEmpty())
		message += "\n\n" + warnings.join("\n");
	QMessageBox::information(this, tr("Configuration"), message);
}

void MioMain::openUsbHostDialog() {
	if (!m_pCurrentDevice) {
		QMessageBox::information(this, tr("USB Host Devices"),
								 tr("No device is open."));
		return;
	}
	UsbHostWidget dialog(m_pCurrentDevice, this);
	dialog.exec();
}

void switchTranslator(QTranslator &translator, const QString &filename) {
	// remove the old translator
	qApp->removeTranslator(&translator);

	// load the new translator
	if (translator.load(filename))
		qApp->installTranslator(&translator);
}
