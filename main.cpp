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
#include "scriptfontsettings.h"
#include <QApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QSettings>
#include <QString>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication emmeth(argc, argv);
    emmeth.setOrganizationName("emmeth.org");
    emmeth.setApplicationName("Emmeth");

    QSettings settings;
    const QString language = settings.value("Common/language").toString();
    QLocale locale = language.isEmpty() ? QLocale::system() : QLocale(language);

    QTranslator qtTranslator;
    if(qtTranslator.load(locale, QStringLiteral("qtbase"), QStringLiteral("_"),
                         QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        emmeth.installTranslator(&qtTranslator);

    QTranslator appTranslator;
    if(appTranslator.load(locale, QStringLiteral("emmeth"), QStringLiteral("_"),
                          QStringLiteral(":/translations")))
        emmeth.installTranslator(&appTranslator);

    ThemeManager themeManager;
    themeManager.loadFromSettings();
    ScriptFontSettings::instance().loadFromSettings();

    MainWindow w;
    w.show();

    return emmeth.exec();
}
