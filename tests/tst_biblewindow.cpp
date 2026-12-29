#include <QAction>
#include <QComboBox>
#include <QLabel>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTextEdit>
#include <QToolBar>

#include "biblewindow.h"
#include "defaultbiblesettings.h"
#include "mainwindow.h"
#include "pathmanager.h"
#include "resourceregistry.h"
#include "thememanager.h"
#include "zoomcontroller.h"
#include "scriptfontsettings.h"
#include "testsupport.h"

using Match = BibleWindow::ReferenceMatch;

class TestBibleWindow : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDir;
    QTemporaryDir libraryDir;
    QTemporaryDir userDir;

    static BibleResource res(const QString &id)
    {
        return ResourceRegistry::instance()->resource(id);
    }

    /** Selects a resource in the window's combo box like a user. */
    static bool chooseInCombo(BibleWindow &window, const QString &id)
    {
        QComboBox *combo = window.resourceCombo();
        const int index = combo->findData(id);
        if(index < 0)
            return false;
        combo->setCurrentIndex(index);
        emit combo->activated(index);
        return true;
    }

    static void verifyLocalToolbar(BibleWindow *window)
    {
        QVERIFY(window->toolBar());
        const QStringList required = {"actionBibleZoomOut", "actionBibleZoomIn", "actionBibleZoomReset",
                                      "actionPreviousChapter", "actionNextChapter"};
        for(const QString &name : required){
            auto *action = window->findChild<QAction *>(name);
            QVERIFY2(action, qPrintable(name));
            QVERIFY2(window->toolBar()->actions().contains(action), qPrintable(name));
            QVERIFY2(window->toolBar()->widgetForAction(action), qPrintable(name));
            if(name != QLatin1String("actionBibleZoomReset"))     // text button "100%"
                QVERIFY2(!action->icon().isNull(), qPrintable(name));
        }
        auto *label = window->findChild<QLabel *>("zoomPercentLabel");
        QVERIFY(label);
        QCOMPARE(label->text(), QStringLiteral("%1%").arg(window->zoom()->zoom()));
        for(QComboBox *combo : {window->resourceCombo(), window->bookCombo(),
                                window->chapterCombo(), window->verseCombo()}){
            QVERIFY(combo);
            QVERIFY(window->toolBar()->isAncestorOf(combo) || combo->parentWidget() == window->toolBar());
        }
        QVERIFY(window->resourceCombo()->count() >= 1);
    }

private slots:
    void initTestCase()
    {
        QVERIFY(settingsDir.isValid() && libraryDir.isValid() && userDir.isValid());
        TestSupport::isolate(settingsDir.path(), "tst_biblewindow");
        QVERIFY(TestSupport::createLibrary(libraryDir.path()));
        PathManager::setLibraryRoot(libraryDir.path());
        ResourceRegistry::instance()->reload();
        QCOMPARE(ResourceRegistry::instance()->resources().size(), 4);
    }

    void everyWindowHasLocalToolbar()
    {
        BibleWindow empty;
        verifyLocalToolbar(&empty);

        BibleWindow window;
        QVERIFY(window.openResource(res("bible:engt")));
        verifyLocalToolbar(&window);
    }

    void resourceComboListsRegisteredBibles()
    {
        BibleWindow window;
        QVERIFY(window.openResource(res("tanach:wlc")));
        QComboBox *combo = window.resourceCombo();
        QStringList ids;
        for(int i = 0; i < combo->count(); ++i)
            ids << combo->itemData(i).toString();
        ids.sort();
        QCOMPARE(ids, QStringList({"bible:deut", "bible:engt", "sblgnt:sblgnt", "tanach:wlc"}));
        QCOMPARE(combo->currentData().toString(), QString("tanach:wlc"));

        // A newly added bible appears in open windows
        const QString file = userDir.filePath("extra.xml");
        QVERIFY(TestSupport::writeFile(file, TestSupport::simpleBible("XTRA", "Extra", TestSupport::englishText())));
        QVERIFY(ResourceRegistry::instance()->addLocalResource(file).isValid());
        QVERIFY(combo->findData("bible:xtra") >= 0);
        QCOMPARE(combo->currentData().toString(), QString("tanach:wlc"));
        QVERIFY(ResourceRegistry::instance()->removeUserResource("bible:xtra"));
        QCOMPARE(combo->findData("bible:xtra"), -1);
    }

    void switchModernToHebrewKeepsPassage()
    {
        BibleWindow window;
        QVERIFY(window.openResource(res("bible:engt")));
        QVERIFY(window.goTo("Gen", 2, 2));
        QCOMPARE(window.textView()->layoutDirection(), Qt::LeftToRight);

        QSignalSpy resourceSpy(&window, &BibleWindow::resourceChanged);
        QVERIFY(chooseInCombo(window, "tanach:wlc"));
        QCOMPARE(resourceSpy.count(), 1);
        QCOMPARE(window.resource().id, QString("tanach:wlc"));
        QCOMPARE(window.lastReferenceMatch(), Match::Exact);
        QCOMPARE(window.currentOsisId(), QString("Gen"));
        QCOMPARE(window.currentBookKey(), QString("Genesis.xml"));
        QCOMPARE(window.currentChapter(), 2);
        QCOMPARE(window.currentVerse(), 2);
        QVERIFY(window.messageLabel()->isHidden());

        // Book, chapter and verse selection, title, direction and font follow the resource
        QCOMPARE(window.bookCombo()->currentData().toString(), QString("Genesis.xml"));
        QCOMPARE(window.chapterCombo()->count(), 2);
        QCOMPARE(window.verseCombo()->count(), 3);
        QCOMPARE(window.verseCombo()->currentText(), QString("2"));
        QVERIFY(window.windowTitle().contains("Tanach.us XML"));
        QVERIFY(window.windowTitle().contains("Genesis"));
        QCOMPARE(window.textView()->layoutDirection(), Qt::RightToLeft);
        QCOMPARE(window.textView()->font().pointSize(),
                 ScriptFontSettings::instance().font(ScriptFontSettings::Hebrew).pointSize());
        QVERIFY(window.textView()->toPlainText().contains(QString::fromUtf8("\u05d9\u05db")));
    }

    void switchHebrewToModernAdjustsMissingVerse()
    {
        BibleWindow window;
        QVERIFY(window.openResource(res("tanach:wlc")));
        QVERIFY(window.goTo("Genesis.xml", 2, 3));   // ENGT Gen 2 has only 2 verses

        QVERIFY(window.setResource(res("bible:engt")));
        QCOMPARE(window.lastReferenceMatch(), Match::Chapter);
        QCOMPARE(window.currentBookKey(), QString("Gen"));
        QCOMPARE(window.currentChapter(), 2);
        QCOMPARE(window.currentVerse(), 1);
        QCOMPARE(window.textView()->layoutDirection(), Qt::LeftToRight);
        QVERIFY(window.messageLabel()->isVisible() || !window.messageLabel()->isHidden());
        QVERIFY(window.messageLabel()->text().contains("Genesis 2:3"));
        QVERIFY(!window.messageLabel()->property("error").toBool());

        // Missing chapter: start of the same book
        QVERIFY(window.setResource(res("tanach:wlc")));
        QVERIFY(window.goTo("Exodus.xml", 2, 1));
        QVERIFY(window.setResource(res("bible:deut")));
        QCOMPARE(window.lastReferenceMatch(), Match::Book);
        QCOMPARE(window.currentBookKey(), QString("Exod"));
        QCOMPARE(window.currentChapter(), 1);
        QCOMPARE(window.currentVerse(), 1);
    }

    void switchBetweenGreekAndModern()
    {
        BibleWindow window;
        QVERIFY(window.openResource(res("bible:engt")));
        QVERIFY(window.goTo("Matt", 1, 1));

        // SBLGNT uses its own book ids ("Mt"); the passage is still found
        QVERIFY(window.setResource(res("sblgnt:sblgnt")));
        QCOMPARE(window.lastReferenceMatch(), Match::Exact);
        QCOMPARE(window.currentBookKey(), QString("Mt"));
        QCOMPARE(window.currentOsisId(), QString("Matt"));
        QCOMPARE(window.currentChapter(), 1);
        QCOMPARE(window.currentVerse(), 1);
        QCOMPARE(window.textView()->layoutDirection(), Qt::LeftToRight);

        QVERIFY(window.goTo("Mt", 2, 3));
        QVERIFY(window.setResource(res("bible:engt")));   // ENGT Matt has one chapter
        QCOMPARE(window.lastReferenceMatch(), Match::Book);
        QCOMPARE(window.currentBookKey(), QString("Matt"));
        QCOMPARE(window.currentChapter(), 1);
    }

    void bookMissingInTargetUsesValidReference()
    {
        BibleWindow window;
        QVERIFY(window.openResource(res("tanach:wlc")));
        QVERIFY(window.goTo("Exodus.xml", 2, 2));

        QVERIFY(window.setResource(res("sblgnt:sblgnt")));     // NT only
        QCOMPARE(window.lastReferenceMatch(), Match::Fallback);
        QCOMPARE(window.currentBookKey(), QString("Mt"));
        QCOMPARE(window.currentChapter(), 1);
        QCOMPARE(window.currentVerse(), 1);
        QVERIFY(window.messageLabel()->text().contains("Exodus 2:2"));
        // SBLGNT book titles are Greek
        QVERIFY(window.messageLabel()->text().contains(window.currentBookName() + " 1:1"));
    }

    void zoomIsKeptAcrossSwitches()
    {
        BibleWindow window;
        QVERIFY(window.openResource(res("bible:engt")));
        window.zoom()->setZoom(150);
        QVERIFY(window.setResource(res("tanach:wlc")));
        QCOMPARE(window.zoom()->zoom(), 150);
        QVERIFY(window.setResource(res("sblgnt:sblgnt")));
        QCOMPARE(window.zoom()->zoom(), 150);
        QCOMPARE(window.findChild<QLabel *>("zoomPercentLabel")->text(), QString("150%"));
        QCOMPARE(ZoomController::forWidget(&window), window.zoom());
    }

    void localZoomButtons()
    {
        BibleWindow window;
        QVERIFY(window.openResource(res("bible:engt")));
        auto *zoomIn = window.findChild<QAction *>("actionBibleZoomIn");
        auto *zoomOut = window.findChild<QAction *>("actionBibleZoomOut");
        auto *reset = window.findChild<QAction *>("actionBibleZoomReset");
        auto *label = window.findChild<QLabel *>("zoomPercentLabel");
        QVERIFY(!reset->isEnabled());

        zoomIn->trigger();
        QCOMPARE(window.zoom()->zoom(), 110);
        QCOMPARE(label->text(), QString("110%"));
        QVERIFY(reset->isEnabled());
        zoomOut->trigger();
        zoomOut->trigger();
        QCOMPARE(label->text(), QString("90%"));
        reset->trigger();
        QCOMPARE(window.zoom()->zoom(), 100);

        window.zoom()->setZoom(ZoomController::MaximumZoom);
        QVERIFY(!zoomIn->isEnabled());
        window.zoom()->setZoom(ZoomController::MinimumZoom);
        QVERIFY(!zoomOut->isEnabled());
        QVERIFY(zoomIn->isEnabled());
    }

    void chapterStepping()
    {
        BibleWindow window;
        QVERIFY(window.openResource(res("bible:engt")));
        auto *previous = window.findChild<QAction *>("actionPreviousChapter");
        auto *next = window.findChild<QAction *>("actionNextChapter");
        QVERIFY(!previous->isEnabled());           // Genesis 1
        next->trigger();
        QCOMPARE(window.currentChapter(), 2);
        next->trigger();                            // across the book boundary
        QCOMPARE(window.currentBookKey(), QString("Exod"));
        QCOMPARE(window.currentChapter(), 1);
        previous->trigger();
        QCOMPARE(window.currentBookKey(), QString("Gen"));
        QCOMPARE(window.currentChapter(), 2);       // last chapter of the previous book
        QVERIFY(window.goTo("Matt", 1, 1));
        QVERIFY(!next->isEnabled());                // last chapter of the resource
        QVERIFY(!window.nextChapter());
    }

    void missingAndInvalidResourcesLeaveWindowUnchanged()
    {
        BibleWindow window;
        QVERIFY(window.openResource(res("bible:engt")));
        QVERIFY(window.goTo("Gen", 2, 1));
        window.zoom()->setZoom(125);
        const QString html = window.textView()->toHtml();
        const QString title = window.windowTitle();
        QSignalSpy resourceSpy(&window, &BibleWindow::resourceChanged);

        auto verifyUnchanged = [&]{
            QCOMPARE(window.resource().id, QString("bible:engt"));
            QCOMPARE(window.resourceCombo()->currentData().toString(), QString("bible:engt"));
            QCOMPARE(window.currentBookKey(), QString("Gen"));
            QCOMPARE(window.currentChapter(), 2);
            QCOMPARE(window.textView()->toHtml(), html);
            QCOMPARE(window.windowTitle(), title);
            QCOMPARE(window.zoom()->zoom(), 125);
            QCOMPARE(resourceSpy.count(), 0);
            QVERIFY(window.messageLabel()->property("error").toBool());
            QVERIFY(!window.messageLabel()->text().isEmpty());
        };

        // Unknown id
        QString error;
        QVERIFY(!window.setResourceId("bible:does-not-exist", &error));
        QVERIFY(error.contains("bible:does-not-exist"));
        verifyUnchanged();

        // Registered resource whose file disappeared
        const QString vanishing = userDir.filePath("vanishing.xml");
        QVERIFY(TestSupport::writeFile(vanishing, TestSupport::simpleBible("GONE", "Gone", TestSupport::englishText())));
        const BibleResource gone = ResourceRegistry::instance()->addLocalResource(vanishing);
        QVERIFY(gone.isValid());
        const int index = window.resourceCombo()->findData(gone.id);
        QVERIFY(index >= 0);
        QVERIFY(QFile::remove(vanishing));
        window.resourceCombo()->setCurrentIndex(index);
        emit window.resourceCombo()->activated(index);
        verifyUnchanged();
        QVERIFY(window.messageLabel()->text().contains("not available"));
        ResourceRegistry::instance()->removeUserResource(gone.id);

        // Broken file of a supported format
        const QString broken = userDir.filePath("broken.xml");
        QVERIFY(TestSupport::writeFile(broken, "<bible abbrev=\"BRK\" name=\"Broken\"></bible>"));
        BibleResource invalid;
        invalid.id = "bible:brk";
        invalid.title = "Broken";
        invalid.format = "bible-xml";
        invalid.path = broken;
        QVERIFY(!window.setResource(invalid, &error));
        QVERIFY(error.contains("No books"));
        verifyUnchanged();

        // Unsupported format
        invalid.format = "osis";
        QVERIFY(!window.setResource(invalid, &error));
        verifyUnchanged();

        // A successful switch clears the error
        QVERIFY(window.setResource(res("bible:deut")));
        QVERIFY(window.messageLabel()->isHidden());
    }

    void switchInMdiChangesOnlyItsOwnWindow()
    {
        ThemeManager theme;
        MainWindow main;
        auto *mdi = main.findChild<QMdiArea *>();
        QVERIFY(mdi);

        BibleWindow *first = main.openBible(res("bible:engt"));
        BibleWindow *second = main.openBible(res("bible:engt"));
        BibleWindow *third = main.openBibleFile(QDir(libraryDir.path()).filePath("bibles/deu.xml"));
        QVERIFY(first && second && third);
        for(BibleWindow *window : {first, second, third})
            verifyLocalToolbar(window);

        QVERIFY(second->goTo("Gen", 2, 1));
        second->zoom()->setZoom(175);
        const QString secondHtml = second->textView()->toHtml();
        const QString secondTitle = second->windowTitle();
        const int windows = mdi->subWindowList().size();
        QCOMPARE(windows, 3);

        QMdiSubWindow *firstSub = nullptr;
        for(QMdiSubWindow *sub : mdi->subWindowList())
            if(sub->widget() == first)
                firstSub = sub;
        QVERIFY(firstSub);
        mdi->setActiveSubWindow(firstSub);
        first->zoom()->setZoom(80);
        QVERIFY(first->goTo("Gen", 2, 2));

        QVERIFY(chooseInCombo(*first, "tanach:wlc"));

        QCOMPARE(mdi->subWindowList().size(), windows);         // no new window
        QCOMPARE(first->resource().id, QString("tanach:wlc"));
        QCOMPARE(first->currentChapter(), 2);
        QCOMPARE(first->currentVerse(), 2);
        QCOMPARE(first->zoom()->zoom(), 80);
        QVERIFY(firstSub->windowTitle().contains("Tanach.us XML"));   // MDI title follows

        QCOMPARE(second->resource().id, QString("bible:engt"));
        QCOMPARE(second->textView()->toHtml(), secondHtml);
        QCOMPARE(second->windowTitle(), secondTitle);
        QCOMPARE(second->zoom()->zoom(), 175);
        QCOMPARE(second->currentChapter(), 2);
        QCOMPARE(third->resource().id, QString("bible:deut"));

        // The last passage follows the switched window
        QCOMPARE(DefaultBibleSettings::lastPassage().resourceId, QString("tanach:wlc"));

        mdi->closeAllSubWindows();
    }
};

QTEST_MAIN(TestBibleWindow)
#include "tst_biblewindow.moc"
