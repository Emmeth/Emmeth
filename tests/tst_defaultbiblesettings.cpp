#include <QMenu>
#include <QMenuBar>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include "defaultbiblesettings.h"
#include "documentio.h"
#include "mainwindow.h"
#include "pathmanager.h"
#include "resourceregistry.h"
#include "thememanager.h"
#include "testsupport.h"

using Role = DefaultBibleSettings::Role;
using Status = DefaultBibleSettings::Status;

class TestDefaultBibleSettings : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDir;
    QTemporaryDir libraryDir;
    QTemporaryDir userDir;

    QString bibles() const { return QDir(libraryDir.path()).filePath("bibles"); }

    QStringList ids(const QList<BibleResource> &resources) const
    {
        QStringList result;
        for(const BibleResource &resource : resources)
            result << resource.id;
        result.sort();
        return result;
    }

private slots:
    void initTestCase()
    {
        QVERIFY(settingsDir.isValid() && libraryDir.isValid() && userDir.isValid());
        TestSupport::isolate(settingsDir.path(), "tst_defaultbiblesettings");
        QVERIFY(TestSupport::createLibrary(libraryDir.path()));
    }

    void init()
    {
        QSettings().clear();
    }

    void registryFindsSupportedResourcesWithStableIds()
    {
        ResourceRegistry registry;
        registry.scanDirectory(bibles());
        QCOMPARE(ids(registry.resources()),
                 QStringList({"bible:deut", "bible:engt", "sblgnt:sblgnt", "tanach:wlc"}));

        const BibleResource tanach = registry.resource("tanach:wlc");
        QCOMPARE(tanach.language, QString("he"));
        QVERIFY(tanach.oldTestament && !tanach.newTestament);
        QCOMPARE(tanach.title, QString("Synthetic Codex"));

        const BibleResource greek = registry.resource("sblgnt:sblgnt");
        QCOMPARE(greek.language, QString("grc"));
        QVERIFY(greek.newTestament && !greek.oldTestament);

        QCOMPARE(registry.resource("bible:engt").language, QString("en"));
        QCOMPARE(registry.resource("bible:deut").language, QString("de"));
        QVERIFY(registry.resource("bible:engt").oldTestament);
        QVERIFY(registry.resource("bible:engt").newTestament);

        // Ids are stable across scans
        ResourceRegistry again;
        again.scanDirectory(bibles());
        QCOMPARE(ids(again.resources()), ids(registry.resources()));

    }

    void registeredResourcesAreProtected()
    {
        PathManager::setLibraryRoot(QString());
        ResourceRegistry registry;
        const QString user = userDir.filePath("protected/own.xml");
        QVERIFY(TestSupport::writeFile(user, TestSupport::simpleBible("OWN", "Own", TestSupport::englishText())));
        QVERIFY(registry.addLocalResource(user).isValid());
        QVERIFY(DocumentIO::protectedPaths().contains(QFileInfo(user).canonicalFilePath()));

        registry.scanDirectory(bibles());
        registry.reload();      // reload publishes all resource paths
        // library root not configured here: only registered user resources remain protected
        QVERIFY(DocumentIO::protectedPaths().contains(QFileInfo(user).canonicalFilePath()));
    }

    void languageDetection()
    {
        QCOMPARE(ResourceRegistry::detectLanguage(TestSupport::hebrewText(), "X"), QString("he"));
        QCOMPARE(ResourceRegistry::detectLanguage(TestSupport::greekText(), "X"), QString("grc"));
        QCOMPARE(ResourceRegistry::detectLanguage(TestSupport::englishText(), "X"), QString("en"));
        QCOMPARE(ResourceRegistry::detectLanguage(TestSupport::germanText(), "X"), QString("de"));
        QCOMPARE(ResourceRegistry::detectLanguage("lorem ipsum", "KJV"), QString("en"));
        QCOMPARE(ResourceRegistry::detectLanguage("xyz", "X", "de-CH"), QString("de"));
        QCOMPARE(ResourceRegistry::detectLanguage("xyz", "X"), QString("und"));
    }

    void candidatesPerRole()
    {
        ResourceRegistry registry;
        registry.scanDirectory(bibles());
        const auto resources = registry.resources();

        QCOMPARE(ids(DefaultBibleSettings::candidates(Role::General, resources)).size(), 4);
        QCOMPARE(ids(DefaultBibleSettings::candidates(Role::HebrewOT, resources)), QStringList({"tanach:wlc"}));
        QCOMPARE(ids(DefaultBibleSettings::candidates(Role::GreekNT, resources)), QStringList({"sblgnt:sblgnt"}));
        QVERIFY(DefaultBibleSettings::candidates(Role::GreekOT, resources).isEmpty());   // no Septuagint
        QCOMPARE(ids(DefaultBibleSettings::candidates(Role::German, resources)), QStringList({"bible:deut"}));
        QCOMPARE(ids(DefaultBibleSettings::candidates(Role::English, resources)), QStringList({"bible:engt"}));

        // A Greek OT (Septuagint) becomes a candidate once available
        const QString lxx = userDir.filePath("lxx.xml");
        QVERIFY(TestSupport::writeFile(lxx, TestSupport::simpleBible("LXXT", "Greek OT", TestSupport::greekText(), false)));
        QVERIFY(registry.addLocalResource(lxx).isValid());
        QCOMPARE(ids(DefaultBibleSettings::candidates(Role::GreekOT, registry.resources())),
                 QStringList({"bible:lxxt"}));
        QVERIFY(!DefaultBibleSettings::matches(Role::GreekNT, registry.resource("bible:lxxt")));
    }

    void settingsArePersistent()
    {
        DefaultBibleSettings::setResourceId(Role::General, "bible:engt");
        DefaultBibleSettings::setResourceId(Role::HebrewOT, "tanach:wlc");
        DefaultBibleSettings::setOpenOnStartup(true);
        DefaultBibleSettings::setRestoreLastPassage(true);

        QSettings settings;
        settings.sync();
        QCOMPARE(settings.value("bibles/default/general").toString(), QString("bible:engt"));
        QCOMPARE(DefaultBibleSettings::resourceId(Role::HebrewOT), QString("tanach:wlc"));
        QVERIFY(DefaultBibleSettings::openOnStartup());
        QVERIFY(DefaultBibleSettings::restoreLastPassage());

        DefaultBibleSettings::setResourceId(Role::HebrewOT, QString());
        QVERIFY(DefaultBibleSettings::resourceId(Role::HebrewOT).isEmpty());

        QSet<QString> keys;
        for(Role role : DefaultBibleSettings::roles())
            keys.insert(DefaultBibleSettings::settingsKey(role));
        QCOMPARE(keys.size(), 6);
    }

    void sblgntIsInitialGreekNewTestament()
    {
        ResourceRegistry registry;
        registry.scanDirectory(bibles());

        QVERIFY(!DefaultBibleSettings::isExplicit(Role::GreekNT));
        QCOMPARE(DefaultBibleSettings::builtInDefault(Role::GreekNT), QString("sblgnt:sblgnt"));
        QCOMPARE(DefaultBibleSettings::resourceId(Role::GreekNT), QString("sblgnt:sblgnt"));
        auto resolution = DefaultBibleSettings::resolve(Role::GreekNT, registry);
        QCOMPARE(resolution.status, Status::Ok);
        QCOMPARE(resolution.resource.id, QString("sblgnt:sblgnt"));
        for(Role role : DefaultBibleSettings::roles())
            if(role != Role::GreekNT)
                QVERIFY(DefaultBibleSettings::resourceId(role).isEmpty());

        // Without SBLGNT in the library the role is simply not configured (not "missing")
        ResourceRegistry empty;
        QCOMPARE(DefaultBibleSettings::resolve(Role::GreekNT, empty).status, Status::NotConfigured);
        QVERIFY(DefaultBibleSettings::effectiveResourceId(Role::GreekNT, empty).isEmpty());

        // An explicit choice, also "none", overrides the built-in default
        DefaultBibleSettings::setResourceId(Role::GreekNT, QString());
        QVERIFY(DefaultBibleSettings::isExplicit(Role::GreekNT));
        QCOMPARE(DefaultBibleSettings::resolve(Role::GreekNT, registry).status, Status::NotConfigured);
        DefaultBibleSettings::setResourceId(Role::GreekNT, "bible:engt");
        QCOMPARE(DefaultBibleSettings::resolve(Role::GreekNT, registry).resource.id, QString("bible:engt"));
        QSettings().remove(DefaultBibleSettings::settingsKey(Role::GreekNT));
        QCOMPARE(DefaultBibleSettings::resourceId(Role::GreekNT), QString("sblgnt:sblgnt"));
    }

    void resolutionStatus()
    {
        ResourceRegistry registry;
        registry.scanDirectory(bibles());

        QCOMPARE(DefaultBibleSettings::resolve(Role::German, registry).status, Status::NotConfigured);

        DefaultBibleSettings::setResourceId(Role::German, "bible:deut");
        auto resolution = DefaultBibleSettings::resolve(Role::German, registry);
        QCOMPARE(resolution.status, Status::Ok);
        QCOMPARE(resolution.resource.title, QString("Deutsche Testbibel"));

        DefaultBibleSettings::setResourceId(Role::GreekOT, "bible:does-not-exist");
        resolution = DefaultBibleSettings::resolve(Role::GreekOT, registry);
        QCOMPARE(resolution.status, Status::Missing);
        QCOMPARE(resolution.resourceId, QString("bible:does-not-exist"));
        QVERIFY(!resolution.resource.isValid());
    }

    void userResourcesArePersistedAndMissingOnesReported()
    {
        const QString file = userDir.filePath("user-english.xml");
        QVERIFY(TestSupport::writeFile(file, TestSupport::simpleBible("USR", "User Bible", TestSupport::englishText())));

        QString id;
        {
            ResourceRegistry registry;
            QSignalSpy spy(&registry, &ResourceRegistry::resourcesChanged);
            const BibleResource added = registry.addLocalResource(file);
            QVERIFY(added.isValid());
            QVERIFY(added.userAdded);
            QCOMPARE(spy.count(), 1);
            id = added.id;
            QCOMPARE(id, QString("bible:usr"));
            // Adding twice returns the same resource
            QCOMPARE(registry.addLocalResource(file).id, id);
            QVERIFY(DocumentIO::isProtectedPath(userDir.filePath("user-english.html")) == false);
        }
        {
            ResourceRegistry registry;
            registry.reload();
            QVERIFY(registry.resource(id).isValid());
            QVERIFY(registry.missingResources().isEmpty());
        }

        QVERIFY(QFile::remove(file));
        {
            ResourceRegistry registry;
            registry.reload();
            QVERIFY(!registry.resource(id).isValid());
            QCOMPARE(registry.missingResources().size(), 1);
            QCOMPARE(registry.missingResources().first().id, id);
            QCOMPARE(registry.missingResources().first().title, QString("User Bible"));

            DefaultBibleSettings::setResourceId(Role::English, id);
            QCOMPARE(DefaultBibleSettings::resolve(Role::English, registry).status, Status::Missing);

            QVERIFY(registry.removeUserResource(id));
            QVERIFY(registry.missingResources().isEmpty());
        }
    }

    void unsupportedFilesAreRejectedWithExplanation()
    {
        ResourceRegistry registry;
        QString error;
        QVERIFY(!registry.addLocalResource(QDir(bibles()).filePath("lexicon.xml"), &error).isValid());
        QVERIFY(error.contains("Unsupported"));
        QVERIFY(!registry.addLocalResource(userDir.filePath("missing.xml"), &error).isValid());
        QVERIFY(error.contains("does not exist"));
    }

    void duplicateIdsAreDisambiguated()
    {
        const QString copy = userDir.filePath("copy/eng.xml");
        QVERIFY(TestSupport::writeFile(copy, TestSupport::simpleBible("ENGT", "English Copy", TestSupport::englishText())));
        ResourceRegistry registry;
        registry.scanDirectory(bibles());
        const BibleResource added = registry.addLocalResource(copy);
        QVERIFY(added.isValid());
        QVERIFY(added.id.startsWith("bible:engt~"));
        QVERIFY(registry.resource("bible:engt").isValid());
        QVERIFY(registry.resource("bible:engt").path != added.path);
    }

    void toolbarButtonOffersDefaultBibles()
    {
        PathManager::setLibraryRoot(libraryDir.path());
        ResourceRegistry::instance()->reload();
        DefaultBibleSettings::setResourceId(Role::HebrewOT, "tanach:wlc");
        DefaultBibleSettings::setResourceId(Role::German, "bible:missing");

        ThemeManager theme;
        MainWindow window;
        auto *button = window.findChild<QToolButton *>("bibleToolButton");
        QVERIFY(button);
        QCOMPARE(button->popupMode(), QToolButton::MenuButtonPopup);
        QVERIFY(button->defaultAction());
        QCOMPARE(button->defaultAction()->objectName(), QString("actionOpenDefaultBible"));
        QVERIFY(!button->defaultAction()->icon().isNull());

        QMenu *menu = button->menu();
        QVERIFY(menu);
        emit menu->aboutToShow();
        QStringList roleEntries;
        for(QAction *action : menu->actions())
            if(!action->data().toString().isEmpty())
                roleEntries << action->text();
        QCOMPARE(roleEntries.size(), 6);
        QVERIFY(roleEntries.at(1).contains("Tanach.us XML"));        // Hebrew OT configured
        QVERIFY(roleEntries.at(0).contains("not configured"));       // general: offers selection
        QVERIFY(roleEntries.at(4).contains("missing"));              // German: missing resource

        // The same entries are available from the Library menu
        auto *libraryEntry = window.findChild<QAction *>("actionOpenDefaultBible");
        QVERIFY(libraryEntry);
        bool inMenuBar = false;
        for(QAction *action : window.menuBar()->actions())
            if(action->menu() && action->menu()->actions().contains(libraryEntry))
                inMenuBar = true;
        QVERIFY(inMenuBar);
    }
};

QTEST_MAIN(TestDefaultBibleSettings)
#include "tst_defaultbiblesettings.moc"
