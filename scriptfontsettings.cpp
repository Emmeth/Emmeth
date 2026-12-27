#include "scriptfontsettings.h"
#include <QFontDatabase>
#include <QSettings>
#include <QCoreApplication>

ScriptFontSettings::ScriptFontSettings()
{
    for(int i = 0; i < ScriptCount; ++i)
        m_fonts[i] = defaultFont(static_cast<Script>(i));
}

ScriptFontSettings &ScriptFontSettings::instance()
{
    static ScriptFontSettings s;
    return s;
}

QFont ScriptFontSettings::font(Script script) const
{
    if(script < 0 || script >= ScriptCount)
        return QFont();
    return m_fonts[script];
}

void ScriptFontSettings::setFont(Script script, const QFont &font)
{
    if(script >= 0 && script < ScriptCount)
        m_fonts[script] = font;
}

void ScriptFontSettings::loadFromSettings()
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("Fonts"));
    for(int i = 0; i < ScriptCount; ++i){
        const Script s = static_cast<Script>(i);
        const QString key = settingsKey(s);
        const QString family = settings.value(key + QStringLiteral("/family")).toString();
        const int size = settings.value(key + QStringLiteral("/size"), 0).toInt();
        if(!family.isEmpty()){
            m_fonts[i].setFamily(family);
            if(size > 0)
                m_fonts[i].setPointSize(size);
        }
    }
    settings.endGroup();
}

void ScriptFontSettings::saveToSettings()
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("Fonts"));
    for(int i = 0; i < ScriptCount; ++i){
        const QString key = settingsKey(static_cast<Script>(i));
        settings.setValue(key + QStringLiteral("/family"), m_fonts[i].family());
        settings.setValue(key + QStringLiteral("/size"), m_fonts[i].pointSize());
    }
    settings.endGroup();
    emit fontsChanged();
}

void ScriptFontSettings::apply()
{
    emit fontsChanged();
}

QString ScriptFontSettings::scriptName(Script script)
{
    switch(script){
    case Latin:  return QCoreApplication::translate("ScriptFontSettings", "Latin / Western");
    case Hebrew: return QCoreApplication::translate("ScriptFontSettings", "Hebrew");
    case Greek:  return QCoreApplication::translate("ScriptFontSettings", "Greek");
    case Syriac: return QCoreApplication::translate("ScriptFontSettings", "Syriac");
    default:     return QString();
    }
}

QString ScriptFontSettings::settingsKey(Script script)
{
    switch(script){
    case Latin:  return QStringLiteral("latin");
    case Hebrew: return QStringLiteral("hebrew");
    case Greek:  return QStringLiteral("greek");
    case Syriac: return QStringLiteral("syriac");
    default:     return QStringLiteral("unknown");
    }
}

QFont ScriptFontSettings::defaultFont(Script script)
{
    const QStringList families = QFontDatabase::families();
    QFont font;
    switch(script){
    case Latin:
        font.setPointSize(14);
        break;
    case Hebrew:
        if(families.contains(QStringLiteral("SBL Hebrew")))
            font.setFamily(QStringLiteral("SBL Hebrew"));
        else if(families.contains(QStringLiteral("Ezra SIL")))
            font.setFamily(QStringLiteral("Ezra SIL"));
        else if(families.contains(QStringLiteral("Frank Ruehl")))
            font.setFamily(QStringLiteral("Frank Ruehl"));
        font.setPointSize(18);
        break;
    case Greek:
        if(families.contains(QStringLiteral("SBL Greek")))
            font.setFamily(QStringLiteral("SBL Greek"));
        else if(families.contains(QStringLiteral("Gentium Plus")))
            font.setFamily(QStringLiteral("Gentium Plus"));
        font.setPointSize(16);
        break;
    case Syriac:
        if(families.contains(QStringLiteral("Estrangelo Edessa")))
            font.setFamily(QStringLiteral("Estrangelo Edessa"));
        else if(families.contains(QStringLiteral("Noto Sans Syriac")))
            font.setFamily(QStringLiteral("Noto Sans Syriac"));
        else if(families.contains(QStringLiteral("Serto Jerusalem")))
            font.setFamily(QStringLiteral("Serto Jerusalem"));
        font.setPointSize(18);
        break;
    default:
        break;
    }
    return font;
}

ScriptFontSettings::Script ScriptFontSettings::scriptForLanguage(const QString &langCode)
{
    if(langCode == QLatin1String("he") || langCode == QLatin1String("hbo"))
        return Hebrew;
    if(langCode == QLatin1String("grc") || langCode == QLatin1String("el"))
        return Greek;
    if(langCode == QLatin1String("syc") || langCode == QLatin1String("syr"))
        return Syriac;
    return Latin;
}
