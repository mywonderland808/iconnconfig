#include "infotablewidget.h"
#include "../config/thememanager.h"

#include <QGridLayout>
#include <QGuiApplication>
#include <QHeaderView>
#include <QPalette>

InfoTableWidget::InfoTableWidget(
	QWidget *parent,
	std::map<SysExMessage::DeviceInfoItem, std::shared_ptr<RetSetInfo>>
		*retSetInfos)
	: QWidget(parent), m_pRetSetInfos(retSetInfos) {

	QGridLayout *lo = new QGridLayout();
	const QColor mutedText = ThemeManager::mutedTextColor();
	const QColor valueText = QGuiApplication::palette().color(QPalette::Text);

	setLayout(lo);

	int i = 0;
	if (this->m_pRetSetInfos) {
		setupTable();
		for (std::map<SysExMessage::DeviceInfoItem,
					  std::shared_ptr<RetSetInfo>>::iterator it =
				 retSetInfos->begin();
			 it != retSetInfos->end(); ++it) {
			SysExMessage::DeviceInfoItem infoItem = it->first;

			RetSetInfo *info = it->second.get();

			QTableWidgetItem *name =
				new QTableWidgetItem(info->getItemName().c_str());
			QTableWidgetItem *value =
				new QTableWidgetItem(info->getValue().c_str());
			QTableWidgetItem *itemType = new QTableWidgetItem(
				QString::number(static_cast<int>(infoItem)));

			// Values always stay readable; read-only state is conveyed by
			// the edit flag and tooltip, not by dimming the data.
			value->setForeground(valueText);
			name->setForeground(mutedText);
			name->setFlags(name->flags() & ~Qt::ItemIsEditable);

			if (!info->isItemEditable()) {
				value->setFlags(value->flags() & ~Qt::ItemIsEditable);
				value->setToolTip(tr("Read-only value"));
			}
			m_pTableWidget->setItem(i, 0, name);
			m_pTableWidget->setItem(i, 1, value);
			m_pTableWidget->setItem(i, 2, itemType);
			++i;
		}
		lo->addWidget(m_pTableWidget, 0, 0);
		connect(m_pTableWidget, SIGNAL(cellChanged(int, int)), this,
				SLOT(onDeviceInfoChanged(int, int)));
	}
}

void InfoTableWidget::setupTable() {
	m_pTableWidget =
		new QTableWidget(static_cast<int>(m_pRetSetInfos->size()), 3, this);
	const QColor headerText = ThemeManager::mutedTextColor();
	QTableWidgetItem *nameHeader = new QTableWidgetItem(tr("Name"));
	nameHeader->setForeground(headerText);
	m_pTableWidget->setHorizontalHeaderItem(0, nameHeader);
	QTableWidgetItem *valueHeader = new QTableWidgetItem(tr("Value"));
	valueHeader->setForeground(headerText);
	m_pTableWidget->setHorizontalHeaderItem(1, valueHeader);
	m_pTableWidget->verticalHeader()->hide();
	m_pTableWidget->horizontalHeader()->setSectionResizeMode(
		QHeaderView::ResizeMode::ResizeToContents);
	m_pTableWidget->setColumnHidden(2, true);
}

/**
 * @brief InfoTableWidget::onDeviceInfoChanged
 * translate row and coult to item and new value of changed information
 * @param row
 * @param column
 */
void InfoTableWidget::onDeviceInfoChanged(int row, int column) {
	std::cout << "InfoTableWidget: Row " << row << " column " << column
			  << std::endl;
	if (column == 1) {
		std::string val;
		int i = -1;
		val = m_pTableWidget->item(row, column)->text().toStdString();
		i = m_pTableWidget->item(row, 2)->text().toInt();
		SysExMessage::DeviceInfoItem item =
			static_cast<SysExMessage::DeviceInfoItem>(i);
		if (i > 0)
			emit deviceInfoChanged(item, val);
	}
}
