#include "controls.h"

#include "mainwindow.h"

#include <QFileDialog>
#include <QtWidgets>

Controls::Controls(QWidget *parent) : QWidget(parent) {}

void Controls::doAbout()
{
	QMessageBox::about(
		this,
		"О программе FAT Manager",
		"<h2>FAT Manager</h2>"
		"<p><b>Двухпанельный файловый менеджер с поддержкой FAT16/FAT32</b></p>"
		"<p>Версия: 2.0<br>"
		"Сборка: Qt 5.12.12, C++20</p>"
		"<hr>"
		"<p><b>Основные возможности:</b></p>"
		"<ul>"
		"<li>Левая панель: стандартный просмотр файловой системы (QFileSystemModel).</li>"
		"<li>Правая панель: ручной парсинг FAT16/FAT32 без сторонних библиотек.</li>"
		"<li>Поддержка длинных имён файлов и отображение метаданных (размер, дата).</li>"
		"<li>Горячие клавиши (F1-F10) для быстрого доступа к функциям.</li>"
		"<li>Из бонусов сделаны F7 и F8 + есть выделение нескольких элементов и функции это учитывают</li>"
		"</ul>"
		"<hr>"
		"<p>© 2025, Артемьев Марк Федорович M3134<br></p>");
}

void Controls::doSwitchMount()
{
	QString path = QFileDialog::getOpenFileName(this, "Open the FAT image", "C:/");

	if (path.isEmpty())
		return;

	emit openFatReq(path);
}

void Controls::doExit()
{
	qApp->quit();
}
