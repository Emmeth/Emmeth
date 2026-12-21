#include "thememanager.h"

#include <QApplication>
#include <QPalette>
#include <QSettings>
#include <QStyleFactory>
#include <QStyleHints>

ThemeManager *ThemeManager::s_instance = nullptr;

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent)
{
    s_instance = this;
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
            this, [this](Qt::ColorScheme){
        if(m_theme == System)
            applySystem();
    });
}

ThemeManager *ThemeManager::instance()
{
    return s_instance;
}

void ThemeManager::setTheme(Theme theme)
{
    m_theme = theme;
    switch(theme){
    case Light:  applyLight();  break;
    case Dark:   applyDark();   break;
    case System: applySystem(); break;
    }
    emit themeChanged(theme);
}

ThemeManager::Theme ThemeManager::currentTheme() const
{
    return m_theme;
}

void ThemeManager::saveToSettings()
{
    QSettings settings;
    settings.setValue("appearance/theme", static_cast<int>(m_theme));
}

void ThemeManager::loadFromSettings()
{
    QSettings settings;
    int value = settings.value("appearance/theme", static_cast<int>(Light)).toInt();
    if(value >= Light && value <= System)
        setTheme(static_cast<Theme>(value));
    else
        setTheme(Light);
}

void ThemeManager::applyLight()
{
    qApp->setStyle(QStyleFactory::create("Fusion"));
    qApp->setPalette(QPalette());
}

void ThemeManager::applyDark()
{
    qApp->setStyle(QStyleFactory::create("Fusion"));

    QPalette palette;
    palette.setColor(QPalette::Window,          QColor(53, 53, 53));
    palette.setColor(QPalette::WindowText,      Qt::white);
    palette.setColor(QPalette::Base,            QColor(42, 42, 42));
    palette.setColor(QPalette::AlternateBase,   QColor(66, 66, 66));
    palette.setColor(QPalette::ToolTipBase,     QColor(53, 53, 53));
    palette.setColor(QPalette::ToolTipText,     Qt::white);
    palette.setColor(QPalette::Text,            Qt::white);
    palette.setColor(QPalette::Button,          QColor(53, 53, 53));
    palette.setColor(QPalette::ButtonText,      Qt::white);
    palette.setColor(QPalette::BrightText,      Qt::red);
    palette.setColor(QPalette::Link,            QColor(42, 130, 218));
    palette.setColor(QPalette::Highlight,       QColor(42, 130, 218));
    palette.setColor(QPalette::HighlightedText, Qt::black);
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor(127, 127, 127));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(127, 127, 127));

    qApp->setPalette(palette);
}

void ThemeManager::applySystem()
{
    qApp->setStyle(QStyleFactory::create("Fusion"));

    auto scheme = QGuiApplication::styleHints()->colorScheme();
    if(scheme == Qt::ColorScheme::Dark)
        applyDark();
    else
        applyLight();
}
