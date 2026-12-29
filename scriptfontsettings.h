#ifndef SCRIPTFONTSETTINGS_H
#define SCRIPTFONTSETTINGS_H

#include <QFont>
#include <QObject>
#include <QString>

class ScriptFontSettings : public QObject
{
    Q_OBJECT

public:
    enum Script { Latin, Hebrew, Greek, Syriac, ScriptCount };

    static ScriptFontSettings &instance();

    QFont font(Script script) const;
    void setFont(Script script, const QFont &font);

    void loadFromSettings();
    void saveToSettings();
    void apply();

    static QString scriptName(Script script);
    static QString settingsKey(Script script);
    static QFont defaultFont(Script script);

    static Script scriptForLanguage(const QString &langCode);

signals:
    void fontsChanged();

private:
    ScriptFontSettings();
    QFont m_fonts[ScriptCount];
};

#endif // SCRIPTFONTSETTINGS_H
