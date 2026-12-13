#ifndef USBHOSTWIDGET_H
#define USBHOSTWIDGET_H

#include "../device.h"
#include <QDialog>

class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;

class UsbHostWidget : public QDialog {
	Q_OBJECT

  public:
	explicit UsbHostWidget(Device *device, QWidget *parent = nullptr);

  protected:
	void done(int r) override;

  private slots:
	void refresh();
	void autoAssign();
	void releaseAll();
	void applyReservation();

  private:
	struct HostedDevice {
		int jack = 0;
		int hostId = 0;
		int midiInPorts = 0;
		int midiOutPorts = 0;
		QString vendor;
		QString product;
		int portCount() const { return qMax(midiInPorts, midiOutPorts); }
	};

	struct Entry {
		int hostId = 0;
		int port = 0;
		QString label;
	};

	void buildUi();
	QComboBox *comboForRow(int row) const;
	int indexOfEntry(int hostId, int port) const;

	Device *m_pDevice;
	QTableWidget *m_pTable;
	QPushButton *m_pRefreshButton;
	QPushButton *m_pAutoAssignButton;
	QPushButton *m_pReleaseButton;
	QPushButton *m_pApplyButton;
	QLabel *m_pStatus;
	QVector<HostedDevice> m_devices;
	QVector<Entry> m_entries;
	QVector<int> m_portIds;
	QVector<int> m_hostPortNumbers;
};

#endif // USBHOSTWIDGET_H
