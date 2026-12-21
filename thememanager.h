#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QObject>
#include <QPalette>
#include <QString>

/**
 * Light, Dark and System appearance.
 *
 * The preferred mechanism is QStyleHints::setColorScheme() (Qt >= 6.8):
 * the platform theme then provides a matching native palette and style.
 * Only if the platform cannot override its color scheme (e.g. the
 * offscreen platform, some Linux desktops) an explicit Fusion palette is
 * applied as a fallback. In System mode the override is removed and
 * changes of the operating system theme are followed.
 */
class ThemeManager : public QObject
{
    Q_OBJECT

public:
    enum Theme { Light, Dark, System };
    Q_ENUM(Theme)

    explicit ThemeManager(QObject *parent = nullptr);
    ~ThemeManager() override;

    void setTheme(Theme theme);
    Theme currentTheme() const;

    /** Scheme that is actually displayed (derived from the palette). */
    Qt::ColorScheme effectiveColorScheme() const;

    /** True if the explicit fallback palette is in use. */
    bool usesFallbackPalette() const;

    void saveToSettings();
    void loadFromSettings();

    static QString settingsKey();
    static QString themeToString(Theme theme);
    static Theme themeFromString(const QString &value, Theme fallback = System);

    static QPalette lightPalette();
    static QPalette darkPalette();

    static ThemeManager *instance();

signals:
    /** The selected theme changed. */
    void themeChanged(ThemeManager::Theme theme);
    /** The displayed colors changed (theme switch or OS change in System mode). */
    void colorSchemeApplied(Qt::ColorScheme scheme);

private:
    void apply();
    void applyFallback(Qt::ColorScheme scheme);
    void resetToPlatform();
    void systemColorSchemeChanged(Qt::ColorScheme scheme);

    Theme m_theme = System;
    bool m_fallback = false;
    QString m_platformStyle;
    static ThemeManager *s_instance;
};

#endif // THEMEMANAGER_H
