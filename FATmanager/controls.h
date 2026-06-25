#pragma once

#include <QWidget>

class Controls : public QWidget
{
	Q_OBJECT

  public:
	explicit Controls(QWidget *parent = 0);

  signals:
	void openFatReq(const QString &path);

  public slots:
	void doAbout();
	void doSwitchMount();
	void doExit();
};
