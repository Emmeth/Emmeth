#include <QDir>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include "pathmanager.h"
#include "testsupport.h"

using Role = PathManager::Role;
using Location = PathManager::Location;

class TestPathManager : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDir;
    QTemporaryDir tempDir;

private slots:
    void initTestCase()
    {
        QVERIFY(settingsDir.isValid());
        QVERIFY(tempDir.isValid());
        TestSupport::isolate(settingsDir.path(), "tst_pathmanager");
    }

    void init()
    {
        QSettings().clear();
        qunsetenv(PathManager::libraryEnvironmentVariable());
    }

    void locationsMapToStandardPaths()
    {
        QCOMPARE(PathManager::standardLocation(Location::Documents), QStandardPaths::DocumentsLocation);
        QCOMPARE(PathManager::standardLocation(Location::AppData), QStandardPaths::AppDataLocation);
        QCOMPARE(PathManager::standardLocation(Location::AppLocalData), QStandardPaths::AppLocalDataLocation);
        QCOMPARE(PathManager::standardLocation(Location::AppConfig), QStandardPaths::AppConfigLocation);
        QCOMPARE(PathManager::standardLocation(Location::Cache), QStandardPaths::CacheLocation);
        QCOMPARE(PathManager::standardLocation(Location::Download), QStandardPaths::DownloadLocation);
        QCOMPARE(PathManager::standardLocation(Location::Temp), QStandardPaths::TempLocation);

        for(Location location : {Location::Documents, Location::AppData, Location::AppLocalData,
                                 Location::AppConfig, Location::Cache, Location::Download, Location::Temp}){
            QVERIFY(!PathManager::location(location).isEmpty());
        }
        // Application specific locations differ from user folders
        QVERIFY(PathManager::location(Location::AppData) != PathManager::location(Location::Documents));
        QVERIFY(PathManager::ensureLocation(Location::Cache));
        QVERIFY(QDir(PathManager::location(Location::Cache)).exists());
    }

    void documentsIsInitialDirectory()
    {
        QDir().mkpath(PathManager::documentsDirectory());
        QCOMPARE(PathManager::lastDirectory(Role::DocumentOpen), PathManager::documentsDirectory());
        QCOMPARE(PathManager::lastDirectory(Role::DocumentSave), PathManager::documentsDirectory());
        QCOMPARE(PathManager::lastDirectory(Role::Export), PathManager::documentsDirectory());
    }

    void rolesAreStoredSeparately()
    {
        const QString a = tempDir.filePath("a");
        const QString b = tempDir.filePath("b");
        const QString c = tempDir.filePath("c");
        QVERIFY(QDir().mkpath(a) && QDir().mkpath(b) && QDir().mkpath(c));

        PathManager::rememberFile(Role::DocumentOpen, a + "/doc.html");
        PathManager::rememberFile(Role::BibleOpen, b + "/bible.xml");
        PathManager::rememberFile(Role::Export, c + "/out.pdf");

        QCOMPARE(PathManager::lastDirectory(Role::DocumentOpen), QDir::cleanPath(a));
        QCOMPARE(PathManager::lastDirectory(Role::BibleOpen), QDir::cleanPath(b));
        QCOMPARE(PathManager::lastDirectory(Role::Export), QDir::cleanPath(c));

        QSet<QString> keys;
        for(Role role : {Role::DocumentOpen, Role::DocumentSave, Role::BibleOpen,
                         Role::ResourceImport, Role::Export})
            keys.insert(PathManager::settingsKey(role));
        QCOMPARE(keys.size(), 5);
    }

    void cancelledDialogDoesNotChangeSettings()
    {
        const QString a = tempDir.filePath("keep");
        QVERIFY(QDir().mkpath(a));
        PathManager::rememberFile(Role::DocumentSave, a + "/x.html");
        PathManager::rememberFile(Role::DocumentSave, QString());     // cancelled dialog
        PathManager::rememberDirectory(Role::DocumentSave, QString());
        QCOMPARE(PathManager::lastDirectory(Role::DocumentSave), QDir::cleanPath(a));
    }

    void missingDirectoryFallsBack()
    {
        const QString gone = tempDir.filePath("gone");
        QVERIFY(QDir().mkpath(gone));
        PathManager::rememberFile(Role::DocumentOpen, gone + "/file.txt");
        QVERIFY(QDir(gone).removeRecursively());
        QDir().mkpath(PathManager::documentsDirectory());
        QCOMPARE(PathManager::lastDirectory(Role::DocumentOpen), PathManager::documentsDirectory());

        // Remembering a non-existing directory is ignored
        PathManager::rememberDirectory(Role::Export, tempDir.filePath("never-created"));
        QVERIFY(!QSettings().contains(PathManager::settingsKey(Role::Export)));
    }

    void saveFallsBackToLastOpenDirectory()
    {
        const QString opened = tempDir.filePath("opened");
        QVERIFY(QDir().mkpath(opened));
        PathManager::rememberFile(Role::DocumentOpen, opened + "/a.txt");
        QCOMPARE(PathManager::lastDirectory(Role::DocumentSave), QDir::cleanPath(opened));
        QCOMPARE(PathManager::suggestedSavePath(Role::DocumentSave, "new.html"),
                 QDir(opened).filePath("new.html"));
    }

    void libraryRootPriority()
    {
        const QString configured = tempDir.filePath("configured-library");
        const QString environment = tempDir.filePath("env-library");
        QVERIFY(QDir().mkpath(configured + "/bibles"));
        QVERIFY(QDir().mkpath(environment + "/bibles"));

        QVERIFY(PathManager::libraryRoot().isEmpty() || !PathManager::libraryRoot().contains("library"));

        qputenv(PathManager::libraryEnvironmentVariable(), environment.toUtf8());
        QCOMPARE(PathManager::libraryRoot(), QDir::cleanPath(environment));
        QCOMPARE(PathManager::biblesDirectory(), QDir::cleanPath(environment + "/bibles"));

        PathManager::setLibraryRoot(configured);
        QCOMPARE(PathManager::libraryRoot(), QDir::cleanPath(configured));

        // A configured but missing root is skipped
        PathManager::setLibraryRoot(tempDir.filePath("missing-library"));
        QCOMPARE(PathManager::libraryRoot(), QDir::cleanPath(environment));

        // Bible and import dialogs start in the library
        QCOMPARE(PathManager::lastDirectory(Role::BibleOpen), QDir::cleanPath(environment + "/bibles"));
        QCOMPARE(PathManager::lastDirectory(Role::ResourceImport), QDir::cleanPath(environment + "/bibles"));
    }

    void insideDirectory()
    {
        const QString root = tempDir.filePath("root");
        QVERIFY(QDir().mkpath(root + "/sub"));
        QVERIFY(PathManager::isInsideDirectory(root + "/sub/file.txt", root));
        QVERIFY(PathManager::isInsideDirectory(root + "/sub/../sub/new.txt", root));
        QVERIFY(PathManager::isInsideDirectory(root, root));
        QVERIFY(!PathManager::isInsideDirectory(root + "-other/file.txt", root));
        QVERIFY(!PathManager::isInsideDirectory(tempDir.filePath("file.txt"), root));
        QVERIFY(!PathManager::isInsideDirectory(QString(), root));
    }
};

QTEST_GUILESS_MAIN(TestPathManager)
#include "tst_pathmanager.moc"
