/*********************************
 *
 * defaultbiblesettings.cpp
 *
 * Persistent configuration of the default bibles.
 *
 **********************************/
#include "defaultbiblesettings.h"

#include <QObject>
#include <QSettings>

QList<DefaultBibleSettings::Role> DefaultBibleSettings::roles()
{
    return {General, HebrewOT, GreekNT, GreekOT, German, English};
}

QString DefaultBibleSettings::roleKey(Role role)
{
    switch(role){
    case General:  return QStringLiteral("general");
    case HebrewOT: return QStringLiteral("hebrewOT");
    case GreekNT:  return QStringLiteral("greekNT");
    case GreekOT:  return QStringLiteral("greekOT");
    case German:   return QStringLiteral("german");
    case English:  return QStringLiteral("english");
    }
    return QString();
}

QString DefaultBibleSettings::roleLabel(Role role)
{
    switch(role){
    case General:  return QObject::tr("General default bible");
    case HebrewOT: return QObject::tr("Hebrew Old Testament");
    case GreekNT:  return QObject::tr("Greek New Testament");
    case GreekOT:  return QObject::tr("Greek Old Testament / Septuagint");
    case German:   return QObject::tr("German bible");
    case English:  return QObject::tr("English bible");
    }
    return QString();
}

QString DefaultBibleSettings::settingsKey(Role role)
{
    return QStringLiteral("bibles/default/") + roleKey(role);
}

QString DefaultBibleSettings::builtInDefault(Role role)
{
    // SBLGNT is the initial Greek New Testament.
    return role == GreekNT ? QStringLiteral("sblgnt:sblgnt") : QString();
}

bool DefaultBibleSettings::isExplicit(Role role)
{
    return QSettings().contains(settingsKey(role));
}

QString DefaultBibleSettings::resourceId(Role role)
{
    QSettings settings;
    if(settings.contains(settingsKey(role)))
        return settings.value(settingsKey(role)).toString();
    return builtInDefault(role);
}

QString DefaultBibleSettings::effectiveResourceId(Role role, const ResourceRegistry &registry)
{
    const QString id = resourceId(role);
    if(!isExplicit(role) && !registry.resource(id).isValid())
        return QString();
    return id;
}

void DefaultBibleSettings::setResourceId(Role role, const QString &id)
{
    // An empty id is stored, too: "not configured" overrides the built-in default.
    QSettings().setValue(settingsKey(role), id);
}

bool DefaultBibleSettings::matches(Role role, const BibleResource &resource)
{
    if(!resource.isValid())
        return false;
    switch(role){
    case General:  return true;
    case HebrewOT: return resource.language == QLatin1String("he") && resource.oldTestament;
    case GreekNT:  return resource.language == QLatin1String("grc") && resource.newTestament;
    case GreekOT:  return resource.language == QLatin1String("grc") && resource.oldTestament;
    case German:   return resource.language == QLatin1String("de");
    case English:  return resource.language == QLatin1String("en");
    }
    return false;
}

QList<BibleResource> DefaultBibleSettings::candidates(Role role, const QList<BibleResource> &resources)
{
    QList<BibleResource> result;
    for(const BibleResource &resource : resources){
        if(resource.isAvailable() && matches(role, resource))
            result << resource;
    }
    return result;
}

DefaultBibleSettings::Resolution DefaultBibleSettings::resolve(Role role, const ResourceRegistry &registry)
{
    Resolution resolution;
    resolution.resourceId = effectiveResourceId(role, registry);
    if(resolution.resourceId.isEmpty())
        return resolution;

    resolution.resource = registry.resource(resolution.resourceId);
    resolution.status = resolution.resource.isValid() ? Status::Ok : Status::Missing;
    return resolution;
}

bool DefaultBibleSettings::openOnStartup()
{
    return QSettings().value(QStringLiteral("bibles/openOnStartup"), false).toBool();
}

void DefaultBibleSettings::setOpenOnStartup(bool enabled)
{
    QSettings().setValue(QStringLiteral("bibles/openOnStartup"), enabled);
}

bool DefaultBibleSettings::restoreLastPassage()
{
    return QSettings().value(QStringLiteral("bibles/restoreLastPassage"), false).toBool();
}

void DefaultBibleSettings::setRestoreLastPassage(bool enabled)
{
    QSettings().setValue(QStringLiteral("bibles/restoreLastPassage"), enabled);
}

DefaultBibleSettings::Passage DefaultBibleSettings::lastPassage()
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("bibles/lastPassage"));
    Passage passage;
    passage.resourceId = settings.value(QStringLiteral("resource")).toString();
    passage.bookKey = settings.value(QStringLiteral("book")).toString();
    passage.chapter = settings.value(QStringLiteral("chapter"), 0).toInt();
    passage.verse = settings.value(QStringLiteral("verse"), 0).toInt();
    settings.endGroup();
    return passage;
}

void DefaultBibleSettings::setLastPassage(const Passage &passage)
{
    QSettings settings;
    settings.beginGroup(QStringLiteral("bibles/lastPassage"));
    settings.setValue(QStringLiteral("resource"), passage.resourceId);
    settings.setValue(QStringLiteral("book"), passage.bookKey);
    settings.setValue(QStringLiteral("chapter"), passage.chapter);
    settings.setValue(QStringLiteral("verse"), passage.verse);
    settings.endGroup();
}
