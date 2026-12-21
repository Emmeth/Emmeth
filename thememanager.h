#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QObject>
#include <QPalette>
#include <QSettings>

class QApplication;

class ThemeManager : public QObject
{
    Q_OBJECT

public:
    enum Theme { Light, Dark, System };
    Q_ENUM(Theme)

    explicit ThemeManager(QObject *parent = nullptr);

    void setTheme(Theme theme);
    Theme currentTheme() const;

    void saveToSettings();
    void loadFromSettings();

    static ThemeManager *instance();

signals:
    void themeChanged(Theme theme);

private:
    void applyLight();
    void applyDark();
    void applySystem();

    Theme m_theme = Light;
    static ThemeManager *s_instance;
};

#endif // THEMEMANAGER_H
