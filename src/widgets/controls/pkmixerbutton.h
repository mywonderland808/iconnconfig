#ifndef PKMIXERBUTTON_H
#define PKMIXERBUTTON_H

#include <QToolButton>

class PKMixerButton : public QToolButton {
  public:
	PKMixerButton(QWidget *parent = nullptr);
	void setColor(int r, int g, int b);

	// QWidget interface
  protected:
	void paintEvent(QPaintEvent *event) override;
	void changeEvent(QEvent *event) override;

  private:
	int m_r = 255, m_g = 255, m_b = 255;
	bool m_hasColor = false;
};

#endif // PKMIXERBUTTON_H
