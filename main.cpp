/*********************************
 *
 * main.cpp
 *
 * (C) Benjamin Schnabel, 2016
 *
 * LGPL
 *
 * The main class.
 *
 **********************************/
#include "mainwindow.h"
#include "thememanager.h"
#include <QApplication>
#include <QString>

int main(int argc, char *argv[])
{
    QApplication emmeth(argc, argv);
    emmeth.setOrganizationName("emmeth.org");
    emmeth.setApplicationName("Emmeth");

    ThemeManager themeManager;
    themeManager.loadFromSettings();

    MainWindow w;
    w.show();

    return emmeth.exec();
}
