#include "thememanager.h"

#include <QApplication>
#include <QGuiApplication>
#include <QPalette>
#include <QSettings>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>

ThemeManager *ThemeManager::s_instance = nullptr;

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent)
{
    s_instance = this;
    if(qApp->style())
        m_platformStyle = qApp->style()->name();
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
            this, &ThemeManager::systemColorSchemeChanged);
}

ThemeManager::~ThemeManager()
{
    if(s_instance == this)
        s_instance = nullptr;
}

ThemeManager *ThemeManager::instance()
{
    return s_instance;
}

void ThemeManager::setTheme(Theme theme)
{
    const bool changed = (m_theme != theme);
    m_theme = theme;
    apply();
    if(changed)
        emit themeChanged(theme);
}

ThemeManager::Theme ThemeManager::currentTheme() const
{
    return m_theme;
}

bool ThemeManager::usesFallbackPalette() const
{
    return m_fallback;
}

Qt::ColorScheme ThemeManager::effectiveColorScheme() const
{
    const QColor window = qApp->palette().color(QPalette::Window);
    const QColor text = qApp->palette().color(QPalette::WindowText);
    return text.lightness() > window.lightness() ? Qt::ColorScheme::Dark
                                                 : Qt::ColorScheme::Light;
}

void ThemeManager::resetToPlatform()
{
    // Undo a previous fallback: native style and platform palette.
    if(m_fallback){
        if(!m_platformStyle.isEmpty())
            qApp->setStyle(QStyleFactory::create(m_platformStyle));
        m_fallback = false;
    }
    // A default constructed palette resets the application palette, so
    // the platform theme provides the colors again.
    qApp->setPalette(QPalette());
}

void ThemeManager::applyFallback(Qt::ColorScheme scheme)
{
    // Most native styles ignore custom palettes; Fusion honours them.
    if(!m_fallback)
        qApp->setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    m_fallback = true;
    qApp->setPalette(scheme == Qt::ColorScheme::Dark ? darkPalette() : lightPalette());
}

void ThemeManager::apply()
{
    QStyleHints *hints = QGuiApplication::styleHints();

    if(m_theme == System){
        hints->unsetColorScheme();
        resetToPlatform();
    } else {
        const Qt::ColorScheme requested = (m_theme == Dark) ? Qt::ColorScheme::Dark
                                                            : Qt::ColorScheme::Light;
        hints->setColorScheme(requested);
        if(hints->colorScheme() == requested){
            // Supported by the platform: native palette, no overrides.
            resetToPlatform();
        } else {
            applyFallback(requested);
        }
    }
    emit colorSchemeApplied(effectiveColorScheme());
}

void ThemeManager::systemColorSchemeChanged(Qt::ColorScheme)
{
    // Explicit Light/Dark ignore the OS; System follows it.
    if(m_theme == System){
        resetToPlatform();
        emit colorSchemeApplied(effectiveColorScheme());
    }
}

QString ThemeManager::settingsKey()
{
    return QStringLiteral("appearance/theme");
}

QString ThemeManager::themeToString(Theme theme)
{
    switch(theme){
    case Light:  return QStringLiteral("light");
    case Dark:   return QStringLiteral("dark");
    case System: return QStringLiteral("system");
    }
    return QStringLiteral("system");
}

ThemeManager::Theme ThemeManager::themeFromString(const QString &value, Theme fallback)
{
    const QString v = value.trimmed().toLower();
    if(v == QLatin1String("light")) return Light;
    if(v == QLatin1String("dark"))  return Dark;
    if(v == QLatin1String("system")) return System;
    // Legacy integer values (0 = Light, 1 = Dark, 2 = System)
    bool ok = false;
    const int number = v.toInt(&ok);
    if(ok && number >= Light && number <= System)
        return static_cast<Theme>(number);
    return fallback;
}

void ThemeManager::saveToSettings()
{
    QSettings().setValue(settingsKey(), themeToString(m_theme));
}

void ThemeManager::loadFromSettings()
{
    const QString value = QSettings().value(settingsKey()).toString();
    m_theme = themeFromString(value, System);
    apply();
    emit themeChanged(m_theme);
}

QPalette ThemeManager::lightPalette()
{
    QStyle *fusion = QStyleFactory::create(QStringLiteral("Fusion"));
    QPalette palette = fusion ? fusion->standardPalette() : QPalette(QColor(239, 239, 239));
    delete fusion;
    return palette;
}

QPalette ThemeManager::darkPalette()
{
    QPalette palette;
    palette.setColor(QPalette::Window,          QColor(53, 53, 53));
    palette.setColor(QPalette::WindowText,      Qt::white);
    palette.setColor(QPalette::Base,            QColor(42, 42, 42));
    palette.setColor(QPalette::AlternateBase,   QColor(66, 66, 66));
    palette.setColor(QPalette::ToolTipBase,     QColor(53, 53, 53));
    palette.setColor(QPalette::ToolTipText,     Qt::white);
    palette.setColor(QPalette::PlaceholderText, QColor(160, 160, 160));
    palette.setColor(QPalette::Text,            Qt::white);
    palette.setColor(QPalette::Button,          QColor(53, 53, 53));
    palette.setColor(QPalette::ButtonText,      Qt::white);
    palette.setColor(QPalette::BrightText,      Qt::red);
    palette.setColor(QPalette::Light,           QColor(80, 80, 80));
    palette.setColor(QPalette::Midlight,        QColor(70, 70, 70));
    palette.setColor(QPalette::Mid,             QColor(45, 45, 45));
    palette.setColor(QPalette::Dark,            QColor(30, 30, 30));
    palette.setColor(QPalette::Shadow,          QColor(20, 20, 20));
    palette.setColor(QPalette::Link,            QColor(42, 130, 218));
    palette.setColor(QPalette::Highlight,       QColor(42, 130, 218));
    palette.setColor(QPalette::HighlightedText, Qt::black);
    palette.setColor(QPalette::Disabled, QPalette::Text,       QColor(127, 127, 127));
    palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(127, 127, 127));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(127, 127, 127));
    return palette;
}
