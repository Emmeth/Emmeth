/*********************************
 *
 * pathmanager.h
 *
 * Central access to platform specific directories (based on
 * QStandardPaths) and to the last used directories of the
 * different file dialogs.
 *
 **********************************/
#ifndef PATHMANAGER_H
#define PATHMANAGER_H

#include <QStandardPaths>
#include <QString>
#include <QStringList>

class PathManager
{
public:
    /** Directory kinds the application distinguishes. */
    enum class Location {
        Documents,
        AppData,
        AppLocalData,
        AppConfig,
        Cache,
        Download,
        Temp
    };

    /** File dialog roles with an independent "last used directory". */
    enum class Role {
        DocumentOpen,
        DocumentSave,
        BibleOpen,
        ResourceImport,
        Export
    };

    static QStandardPaths::StandardLocation standardLocation(Location location);

    /**
     * Writable directory for the given location. Never returns an empty
     * string: falls back to the home directory if the platform does not
     * provide the location.
     */
    static QString location(Location location);

    /** Creates the directory for the location if needed. */
    static bool ensureLocation(Location location);

    /** Initial directory for user documents (DocumentsLocation). */
    static QString documentsDirectory();

    /** QSettings key that stores the last directory of a role. */
    static QString settingsKey(Role role);

    /**
     * Last used directory for the role. A stored directory is only
     * returned if it still exists; otherwise a role specific fallback
     * is used (Documents, library, home).
     */
    static QString lastDirectory(Role role);

    /** Fallback directory used when nothing valid is stored. */
    static QString fallbackDirectory(Role role);

    /**
     * Stores the directory of a successfully selected file. An empty
     * path (cancelled dialog) does not change the settings.
     */
    static void rememberFile(Role role, const QString &filePath);

    /** Stores a successfully selected directory (ignored if empty or missing). */
    static void rememberDirectory(Role role, const QString &directory);

    /** Suggested absolute path for a save dialog. */
    static QString suggestedSavePath(Role role, const QString &fileName);

    /* ---- Local library ------------------------------------------ */

    /** QSettings key for an explicitly configured library root. */
    static QString libraryRootSettingsKey();

    /** Environment variable that overrides the library location. */
    static const char *libraryEnvironmentVariable();

    /**
     * Candidate library roots in priority order:
     *  1. explicitly configured root (QSettings)
     *  2. EMMETH_LIBRARY_PATH environment variable
     *  3. <AppDataLocation>/library
     *  4. a "library" directory found by walking up from the
     *     application directory (development checkouts); disabled
     *     when EMMETH_NO_LIBRARY_AUTODETECT is set (tests)
     */
    static QStringList libraryRootCandidates();

    /** First existing library root or an empty string. */
    static QString libraryRoot();

    static void setLibraryRoot(const QString &path);

    /** <libraryRoot>/bibles or an empty string. */
    static QString biblesDirectory();

    /** True if path equals directory or lies inside it (symlinks resolved). */
    static bool isInsideDirectory(const QString &path, const QString &directory);

private:
    static QString searchUpwardsForLibrary(const QString &startDirectory);
};

#endif // PATHMANAGER_H
