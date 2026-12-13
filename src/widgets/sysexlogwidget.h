#ifndef SYSEXLOGWIDGET_H
#define SYSEXLOGWIDGET_H

#include <QWidget>

class QLineEdit;
class QTableWidget;

class SysExLogWidget : public QWidget {
	Q_OBJECT

  public:
	explicit SysExLogWidget(QWidget *parent = nullptr);
	void refresh();

  private slots:
	void clearLog();
	void saveLog();

  private:
	QLineEdit *m_pFilter;
	QTableWidget *m_pTable;
	bool m_paused = false;
	quint64 m_lastGeneration = 0;
	QString m_lastFilter;
};

#endif // SYSEXLOGWIDGET_H
