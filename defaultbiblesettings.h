/*********************************
 *
 * defaultbiblesettings.h
 *
 * Persistent configuration of the default bibles (general, Hebrew OT,
 * Greek NT, Greek OT/Septuagint, German, English), stored as stable
 * resource identifiers in QSettings.
 *
 **********************************/
#ifndef DEFAULTBIBLESETTINGS_H
#define DEFAULTBIBLESETTINGS_H

#include "resourceregistry.h"

#include <QList>
#include <QString>

class DefaultBibleSettings
{
public:
    enum Role {
        General,
        HebrewOT,
        GreekNT,
        GreekOT,
        German,
        English
    };

    enum class Status {
        Ok,             ///< configured and available
        NotConfigured,  ///< nothing selected
        Missing         ///< configured resource is not available
    };

    struct Resolution
    {
        Status status = Status::NotConfigured;
        QString resourceId;
        BibleResource resource;
    };

    struct Passage
    {
        QString resourceId;
        QString bookKey;
        int chapter = 0;    ///< 1-based chapter index, 0 = none
        int verse = 0;      ///< 1-based verse, 0 = none
        bool isValid() const { return !resourceId.isEmpty(); }
    };

    static QList<Role> roles();
    static QString roleKey(Role role);
    static QString roleLabel(Role role);
    static QString settingsKey(Role role);

    /**
     * Configured resource id. Without an explicit choice the built-in
     * default is returned (SBLGNT for the Greek New Testament).
     */
    static QString resourceId(Role role);
    /** Built-in default of a role ("sblgnt:sblgnt" for GreekNT, else empty). */
    static QString builtInDefault(Role role);
    /** true if the user stored a choice (also "not configured"). */
    static bool isExplicit(Role role);
    /**
     * Id shown as current selection: an unavailable built-in default
     * counts as not configured.
     */
    static QString effectiveResourceId(Role role, const ResourceRegistry &registry);
    /** An empty id clears the role. */
    static void setResourceId(Role role, const QString &id);

    /** True if the resource is suitable for the role (language/testament). */
    static bool matches(Role role, const BibleResource &resource);

    /** Available resources suitable for the role. */
    static QList<BibleResource> candidates(Role role, const QList<BibleResource> &resources);

    static Resolution resolve(Role role, const ResourceRegistry &registry);

    static bool openOnStartup();
    static void setOpenOnStartup(bool enabled);

    static bool restoreLastPassage();
    static void setRestoreLastPassage(bool enabled);

    static Passage lastPassage();
    static void setLastPassage(const Passage &passage);
};

#endif // DEFAULTBIBLESETTINGS_H
