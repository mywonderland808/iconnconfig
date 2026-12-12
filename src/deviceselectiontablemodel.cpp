#include "deviceselectiontablemodel.h"
#include "config/configuration.h"

#include <QStandardItem>
#include <QString>
#include <QtGui>

namespace {
QString deviceNameOrDefault(const std::shared_ptr<Device> &device) {
	std::string name = device->getDeviceName();
	if (!name.empty())
		return QString::fromStdString(name);
	return QString("Device (PID %1)")
		.arg(static_cast<int>(device->getProductId()->getLongValue()));
}

QString modelNameOrDefault(const std::shared_ptr<Device> &device) {
	std::string name = device->getModelName();
	if (!name.empty())
		return QString::fromStdString(name);
	return QString("iConnectivity");
}
} // namespace

DeviceSelectionTableModel::DeviceSelectionTableModel(Devices *devices) {
	for (Devices::iterator it = devices->begin(); it != devices->end(); ++it)
		m_pTableData.push_back(it->second);
}

int DeviceSelectionTableModel::rowCount(const QModelIndex &parent
										__attribute__((unused))) const {
	return static_cast<int>(m_pTableData.size());
}

int DeviceSelectionTableModel::columnCount(const QModelIndex &parent
										   __attribute__((unused))) const {
	return 4;
}

QVariant DeviceSelectionTableModel::data(const QModelIndex &index,
										 int role) const {
	if (role == Qt::DisplayRole) {
		std::shared_ptr<Device> current =
			m_pTableData.at(static_cast<unsigned long>(index.row()));
		switch (index.column()) {
		case 0:
			return QVariant(); // checkbox only
		case 1:
			return deviceNameOrDefault(current);
		case 2:
			return modelNameOrDefault(current);
		case 3:
			return current->getSerialNumberString() != ""
					   ? QString::fromStdString(current->getSerialNumberString())
					   : QString::number(
							 current->getSerialNumber()->getLongValue());
		default:
			return QVariant();
		}
	}
	if ((role == Qt::CheckStateRole) && (index.column() == 0)) {
		std::shared_ptr<Device> current =
			m_pTableData.at(static_cast<unsigned long>(index.row()));
		return current->getDefault() ? Qt::Checked : Qt::Unchecked;
	}
	return QVariant::Invalid;
}

bool DeviceSelectionTableModel::setData(const QModelIndex &index,
										const QVariant &value, int role) {
	bool success = true;

	if (index.isValid()) {
		std::shared_ptr<Device> current =
			m_pTableData.at(static_cast<unsigned long>(index.row()));
		if (role == Qt::CheckStateRole) {
			if (index.column() == 0) {
				if (current->getDefault()) {
					success = false;
				} else {
					current->setDefault(value.toBool());
					Configuration::getInstance().setDefaultDevice(
						current->getSerialNumber()->getLongValue());
					for (unsigned int i = 0; i < m_pTableData.size(); i++) {
						if (static_cast<int>(i) != index.row()) {
							if (m_pTableData.at(i)->getDefault()) {
								m_pTableData.at(i)->setDefault(false);
								QModelIndex upd =
									createIndex(static_cast<int>(i), 0);
								emit dataChanged(upd, upd);
							}
						}
					}
					QModelIndex topLeft = index;
					QModelIndex bottomRight = index;
					emit dataChanged(topLeft, bottomRight);
					success = true;
				}
			} else
				success = false;
		}
	}
	return success;
}

QVariant DeviceSelectionTableModel::headerData(int section,
											   Qt::Orientation orientation,
											   int role) const {
	if (role == Qt::DisplayRole && orientation == Qt::Horizontal) {
		switch (section) {
		case 0:
			return tr("Default");
		case 1:
			return tr("Device Name");
		case 2:
			return tr("Device Model");
		case 3:
			return tr("Serial Number");
		default:
			return QVariant::Invalid;
		}
	}
	return QVariant::Invalid;
}

Qt::ItemFlags DeviceSelectionTableModel::flags(const QModelIndex &index) const {
	if (index.column() == 0) {
		return QAbstractTableModel::flags(index) | Qt::ItemIsUserCheckable |
			   Qt::ItemIsEditable;
	}
	return QAbstractTableModel::flags(index);
}
