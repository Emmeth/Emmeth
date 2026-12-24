/*********************************
 *
 * pathmanager.cpp
 *
 * Central access to platform specific directories.
 *
 **********************************/
#include "pathmanager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSettings>

namespace {

QString cleanAbsolute(const QString &path)
{
    if(path.isEmpty())
        return QString();
    return QDir::cleanPath(QFileInfo(path).absoluteFilePath());
}

bool isExistingDirectory(const QString &path)
{
    if(path.isEmpty())
        return false;
    QFileInfo info(path);
    return info.exists() && info.isDir();
}

} // namespace

QStandardPaths::StandardLocation PathManager::standardLocation(Location location)
{
    switch(location){
    case Location::Documents:    return QStandardPaths::DocumentsLocation;
    case Location::AppData:      return QStandardPaths::AppDataLocation;
    case Location::AppLocalData: return QStandardPaths::AppLocalDataLocation;
    case Location::AppConfig:    return QStandardPaths::AppConfigLocation;
    case Location::Cache:        return QStandardPaths::CacheLocation;
    case Location::Download:     return QStandardPaths::DownloadLocation;
    case Location::Temp:         return QStandardPaths::TempLocation;
    }
    return QStandardPaths::HomeLocation;
}

QString PathManager::location(Location location)
{
    QString path = QStandardPaths::writableLocation(standardLocation(location));
    if(path.isEmpty())
        path = QDir::homePath();
    return QDir::cleanPath(path);
}

bool PathManager::ensureLocation(Location location)
{
    return QDir().mkpath(PathManager::location(location));
}

QString PathManager::documentsDirectory()
{
    return location(Location::Documents);
}

QString PathManager::settingsKey(Role role)
{
    switch(role){
    case Role::DocumentOpen:   return QStringLiteral("paths/lastDocumentOpenDirectory");
    case Role::DocumentSave:   return QStringLiteral("paths/lastDocumentSaveDirectory");
    case Role::BibleOpen:      return QStringLiteral("paths/lastBibleOpenDirectory");
    case Role::ResourceImport: return QStringLiteral("paths/lastResourceImportDirectory");
    case Role::Export:         return QStringLiteral("paths/lastExportDirectory");
    }
    return QStringLiteral("paths/lastDirectory");
}

QString PathManager::fallbackDirectory(Role role)
{
    QStringList candidates;
    switch(role){
    case Role::DocumentOpen:
    case Role::Export:
        candidates << documentsDirectory();
        break;
    case Role::DocumentSave:
        // Saving continues where the user last opened a document.
        candidates << QSettings().value(settingsKey(Role::DocumentOpen)).toString()
                   << documentsDirectory();
        break;
    case Role::BibleOpen:
    case Role::ResourceImport:
        candidates << biblesDirectory() << documentsDirectory();
        break;
    }
    candidates << QDir::homePath();

    for(const QString &candidate : std::as_const(candidates)){
        if(isExistingDirectory(candidate))
            return cleanAbsolute(candidate);
    }
    return QDir::homePath();
}

QString PathManager::lastDirectory(Role role)
{
    const QString stored = QSettings().value(settingsKey(role)).toString();
    if(isExistingDirectory(stored))
        return cleanAbsolute(stored);
    return fallbackDirectory(role);
}

void PathManager::rememberFile(Role role, const QString &filePath)
{
    if(filePath.isEmpty())
        return;     // cancelled dialog: keep the previous value
    rememberDirectory(role, QFileInfo(filePath).absolutePath());
}

void PathManager::rememberDirectory(Role role, const QString &directory)
{
    if(!isExistingDirectory(directory))
        return;
    QSettings().setValue(settingsKey(role), cleanAbsolute(directory));
}

QString PathManager::suggestedSavePath(Role role, const QString &fileName)
{
    const QString name = fileName.isEmpty() ? QString() : QFileInfo(fileName).fileName();
    return QDir(lastDirectory(role)).filePath(name);
}

/* ---- Local library ---------------------------------------------- */

QString PathManager::libraryRootSettingsKey()
{
    return QStringLiteral("library/rootPath");
}

const char *PathManager::libraryEnvironmentVariable()
{
    return "EMMETH_LIBRARY_PATH";
}

QString PathManager::searchUpwardsForLibrary(const QString &startDirectory)
{
    // Development checkouts keep the library next to the source tree.
    // Walk up a limited number of levels instead of hard coding a
    // platform specific relative path (e.g. the macOS bundle layout).
    QDir dir(startDirectory);
    for(int level = 0; level < 12; ++level){
        const QString candidate = dir.filePath(QStringLiteral("library"));
        if(isExistingDirectory(QDir(candidate).filePath(QStringLiteral("bibles"))))
            return cleanAbsolute(candidate);
        if(!dir.cdUp())
            break;
    }
    return QString();
}

QStringList PathManager::libraryRootCandidates()
{
    QStringList candidates;

    const QString configured = QSettings().value(libraryRootSettingsKey()).toString();
    if(!configured.isEmpty())
        candidates << cleanAbsolute(configured);

    const QString fromEnvironment = qEnvironmentVariable(libraryEnvironmentVariable());
    if(!fromEnvironment.isEmpty())
        candidates << cleanAbsolute(fromEnvironment);

    candidates << QDir(location(Location::AppData)).filePath(QStringLiteral("library"));

    if(!qEnvironmentVariableIsSet("EMMETH_NO_LIBRARY_AUTODETECT")
       && QCoreApplication::instance()){
        const QString found = searchUpwardsForLibrary(QCoreApplication::applicationDirPath());
        if(!found.isEmpty())
            candidates << found;
    }

    candidates.removeDuplicates();
    return candidates;
}

QString PathManager::libraryRoot()
{
    const QStringList candidates = libraryRootCandidates();
    for(const QString &candidate : candidates){
        if(isExistingDirectory(candidate))
            return candidate;
    }
    return QString();
}

void PathManager::setLibraryRoot(const QString &path)
{
    QSettings settings;
    if(path.isEmpty())
        settings.remove(libraryRootSettingsKey());
    else
        settings.setValue(libraryRootSettingsKey(), cleanAbsolute(path));
}

QString PathManager::biblesDirectory()
{
    const QString root = libraryRoot();
    if(root.isEmpty())
        return QString();
    const QString bibles = QDir(root).filePath(QStringLiteral("bibles"));
    return isExistingDirectory(bibles) ? cleanAbsolute(bibles) : QString();
}

bool PathManager::isInsideDirectory(const QString &path, const QString &directory)
{
    if(path.isEmpty() || directory.isEmpty())
        return false;

    auto canonical = [](const QString &p){
        QFileInfo info(p);
        QString c = info.canonicalFilePath();
        if(c.isEmpty()){
            // Not existing yet (e.g. a save target): resolve the parent.
            const QString parent = QFileInfo(info.absolutePath()).canonicalFilePath();
            c = parent.isEmpty() ? cleanAbsolute(p)
                                 : QDir(parent).filePath(info.fileName());
        }
        return QDir::cleanPath(c);
    };

    const QString p = canonical(path);
    const QString d = canonical(directory);
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
    const Qt::CaseSensitivity cs = Qt::CaseInsensitive;
#else
    const Qt::CaseSensitivity cs = Qt::CaseSensitive;
#endif
    if(p.compare(d, cs) == 0)
        return true;
    const QString prefix = d.endsWith(QLatin1Char('/')) ? d : d + QLatin1Char('/');
    return p.startsWith(prefix, cs);
}
