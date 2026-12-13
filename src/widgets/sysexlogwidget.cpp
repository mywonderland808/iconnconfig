#include "sysexlogwidget.h"
#include "../config/sysexlog.h"

#include <QCheckBox>
#include <QFile>
#include <QFileDialog>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollBar>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

SysExLogWidget::SysExLogWidget(QWidget *parent) : QWidget(parent) {
	setWindowTitle(tr("SysEx Log"));
	auto *layout = new QVBoxLayout(this);

	auto *controls = new QHBoxLayout();
	m_pFilter = new QLineEdit(this);
	m_pFilter->setPlaceholderText(tr("Filter by command, port or hex..."));
	m_pFilter->setStatusTip(tr("Show only matching SysEx messages"));
	auto *pause = new QCheckBox(tr("Pause"), this);
	pause->setStatusTip(tr("Stop updating the log"));
	auto *clear = new QPushButton(tr("Clear"), this);
	clear->setStatusTip(tr("Remove all logged messages"));
	auto *save = new QPushButton(tr("Save..."), this);
	save->setStatusTip(tr("Write the log to a text file"));
	controls->addWidget(new QLabel(tr("Filter:"), this));
	controls->addWidget(m_pFilter, 1);
	controls->addWidget(pause);
	controls->addWidget(clear);
	controls->addWidget(save);
	layout->addLayout(controls);

	m_pTable = new QTableWidget(this);
	m_pTable->setColumnCount(8);
	m_pTable->setHorizontalHeaderLabels(QStringList()
		<< tr("Time") << tr("Dir") << tr("Command") << tr("TXN")
		<< tr("Length") << tr("Checksum") << tr("Details") << tr("Raw data"));
	m_pTable->horizontalHeader()->setStretchLastSection(true);
	m_pTable->setColumnWidth(0, 115);
	m_pTable->setColumnWidth(1, 40);
	m_pTable->setColumnWidth(2, 165);
	m_pTable->setColumnWidth(3, 55);
	m_pTable->setColumnWidth(4, 60);
	m_pTable->setColumnWidth(5, 75);
	m_pTable->setColumnWidth(6, 130);
	m_pTable->verticalHeader()->hide();
	m_pTable->setEditTriggers(QTableWidget::NoEditTriggers);
	layout->addWidget(m_pTable, 1);

	connect(pause, &QCheckBox::toggled, this,
			[this](bool checked) { m_paused = checked; });
	connect(clear, &QPushButton::clicked, this, &SysExLogWidget::clearLog);
	connect(save, &QPushButton::clicked, this, &SysExLogWidget::saveLog);
}

void SysExLogWidget::refresh() {
	if (m_paused)
		return;
	const quint64 generation = SysExLog::instance().generation();
	const QVector<SysExLog::Entry> entries = SysExLog::instance().entries();
	const QString filter = m_pFilter->text().trimmed();
	auto isPoll = [](const SysExLog::Entry &entry) {
		return entry.command.contains(QStringLiteral("MidiMonitor")) ||
			   entry.command.contains(QStringLiteral("GetDevice")) ||
			   entry.command.contains(QStringLiteral("RetDevice")) ||
			   entry.command.contains(QStringLiteral("UsbHostDevice"));
	};
	int visible = 0;
	for (const SysExLog::Entry &entry : entries) {
		if (isPoll(entry))
			continue;
		QString search = entry.command + entry.summary + entry.transaction +
						 QString::fromLatin1(entry.data.toHex());
		if (filter.isEmpty() || search.contains(filter, Qt::CaseInsensitive))
			++visible;
	}
	if (m_lastGeneration == generation && m_lastFilter == filter)
		return;
	m_lastGeneration = generation;
	m_lastFilter = filter;

	// Follow the newest entries unless the user scrolled away from the
	// bottom to read history.
	QScrollBar *bar = m_pTable->verticalScrollBar();
	const int previousValue = bar->value();
	const bool wasAtBottom = previousValue >= bar->maximum() - 2;

	int rows = 0;
	for (const SysExLog::Entry &entry : entries) {
		// Periodic status polls would bury user actions in noise.
		if (entry.command.contains(QStringLiteral("MidiMonitor")) ||
			entry.command.contains(QStringLiteral("GetDevice")) ||
			entry.command.contains(QStringLiteral("RetDevice")) ||
			entry.command.contains(QStringLiteral("UsbHostDevice")))
			continue;
		QString search = entry.command + entry.summary + entry.transaction +
						 QString::fromLatin1(entry.data.toHex());
		if (!filter.isEmpty() &&
			!search.contains(filter, Qt::CaseInsensitive))
			continue;
		m_pTable->setRowCount(rows + 1);
		auto set = [this, rows](int col, const QString &text) {
			auto *item = new QTableWidgetItem(text);
			item->setFlags(item->flags() & ~Qt::ItemIsEditable);
			m_pTable->setItem(rows, col, item);
		};
		set(0, entry.time.toString(QStringLiteral("HH:mm:ss.zzz")));
		set(1, entry.direction);
		set(2, entry.command);
		set(3, entry.transaction);
		set(4, QString::number(entry.dataLength));
		set(5, entry.checksumOk ? tr("OK") : tr("BAD"));
		set(6, entry.summary);
		auto *raw = new QTableWidgetItem(
			QString::fromLatin1(entry.data.toHex()));
		raw->setFlags(raw->flags() & ~Qt::ItemIsEditable);
		raw->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
		m_pTable->setItem(rows, 7, raw);
		++rows;
	}
	m_pTable->setRowCount(rows);
	if (wasAtBottom)
		m_pTable->scrollToBottom();
	else
		bar->setValue(qMin(previousValue, bar->maximum()));
}

void SysExLogWidget::clearLog() {
	SysExLog::instance().clear();
	m_paused = false;
	refresh();
}

void SysExLogWidget::saveLog() {
	QString path = QFileDialog::getSaveFileName(
		this, tr("Save SysEx log"), QString(),
		tr("Text files (*.txt);;All files (*)"));
	if (path.isEmpty())
		return;
	QFile file(path);
	if (!file.open(QIODevice::WriteOnly)) {
		QMessageBox::warning(this, tr("SysEx Log"),
							 tr("Could not write %1").arg(path));
		return;
	}
	for (const SysExLog::Entry &entry : SysExLog::instance().entries()) {
		file.write(entry.time.toString(Qt::ISODateWithMs).toUtf8());
		file.write(" ");
		file.write(entry.direction.toUtf8());
		file.write(" ");
		file.write(entry.command.toUtf8());
		file.write(" ");
		file.write(entry.summary.toUtf8());
		file.write(" ");
		file.write(entry.data.toHex());
		file.write("\n");
	}
}
