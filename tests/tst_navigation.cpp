#include <QComboBox>
#include <QScrollBar>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBlock>
#include <QTextEdit>

#include "biblewindow.h"
#include "defaultbiblesettings.h"
#include "resourceregistry.h"
#include "testsupport.h"

namespace {

/** True if the document contains an anchor with the given name. */
bool hasAnchor(const QTextDocument *document, const QString &name)
{
    for(QTextBlock block = document->begin(); block.isValid(); block = block.next()){
        for(auto it = block.begin(); !it.atEnd(); ++it){
            if(it.fragment().charFormat().anchorNames().contains(name))
                return true;
        }
    }
    return false;
}

/** Simple bible with many verses so that scrolling is observable. */
QByteArray longBible()
{
    QByteArray xml = "<bible abbrev=\"LONG\" name=\"Long Test Bible\"><book num=\"Gen\">";
    for(int c = 1; c <= 5; ++c){
        xml += "<chapter num=\"" + QByteArray::number(c) + "\">";
        for(int v = 1; v <= 30; ++v)
            xml += "<verse num=\"" + QByteArray::number(v) + "\">And the lamp of the house that was there "
                   "and the door of the garden and the wall of the city.</verse>";
        xml += "</chapter>";
    }
    xml += "</book></bible>";
    return xml;
}

} // namespace

class TestNavigation : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDir;
    QTemporaryDir libraryDir;
    ResourceRegistry *registry = nullptr;

    BibleResource resourceWithFormat(const QString &format) const
    {
        for(const BibleResource &resource : registry->resources())
            if(resource.format == format)
                return resource;
        return BibleResource();
    }

private slots:
    void initTestCase()
    {
        QVERIFY(settingsDir.isValid());
        QVERIFY(libraryDir.isValid());
        TestSupport::isolate(settingsDir.path(), "tst_navigation");
        QVERIFY(TestSupport::createLibrary(libraryDir.path()));
        QVERIFY(TestSupport::writeFile(QDir(libraryDir.path()).filePath("bibles/long.xml"), longBible()));
        registry = new ResourceRegistry(this);
        registry->scanDirectory(QDir(libraryDir.path()).filePath("bibles"));
        QVERIFY(registry->resources().size() >= 4);
    }

    void tanachNavigation()
    {
        BibleWindow window;
        QString error;
        QVERIFY2(window.openResource(resourceWithFormat("tanach-xml"), QString(), &error), qPrintable(error));

        QCOMPARE(window.bookCombo()->count(), 2);
        QCOMPARE(window.bookCombo()->itemText(0), QString("Genesis"));
        QCOMPARE(window.currentBookKey(), QString("Genesis.xml"));
        QCOMPARE(window.chapterCount(), 2);
        QCOMPARE(window.verseCombo()->count(), 2);   // chapter 1 has 2 verses

        QVERIFY(window.goToChapter(2));
        QCOMPARE(window.verseCombo()->count(), 3);
        QVERIFY(window.goToVerse(3));
        QCOMPARE(window.currentVerse(), 3);
        QVERIFY(!window.goToVerse(4));                // out of range
        QVERIFY(!window.goToChapter(3));

        QVERIFY(hasAnchor(window.textView()->document(), BibleWindow::chapterAnchor(2)));
        QVERIFY(hasAnchor(window.textView()->document(), BibleWindow::verseAnchor(2, 3)));
        QCOMPARE(window.textView()->layoutDirection(), Qt::RightToLeft);
    }

    void bookChangeViaCombo()
    {
        BibleWindow window;
        QVERIFY(window.openResource(resourceWithFormat("tanach-xml")));
        QSignalSpy spy(&window, &BibleWindow::passageChanged);
        window.bookCombo()->setCurrentIndex(1);
        QCOMPARE(window.currentBookKey(), QString("Exodus.xml"));
        QCOMPARE(window.currentChapter(), 1);
        QVERIFY(spy.count() >= 1);
        QVERIFY(window.windowTitle().contains("Exodus"));
    }

    void sblgntNavigation()
    {
        BibleWindow window;
        QVERIFY(window.openResource(resourceWithFormat("sblgnt-xml"), "Mt"));
        QCOMPARE(window.bookCombo()->count(), 2);
        QCOMPARE(window.chapterCount(), 2);
        QVERIFY(window.goTo("Mt", 2, 3));
        QCOMPARE(window.currentChapter(), 2);
        QCOMPARE(window.currentVerse(), 3);
        QVERIFY(hasAnchor(window.textView()->document(), BibleWindow::verseAnchor(2, 3)));
        QVERIFY(window.goTo("Mk", 1, 1));
        QCOMPARE(window.currentBookKey(), QString("Mk"));
    }

    void scrollingFollowsNavigation()
    {
        BibleWindow window;
        window.resize(500, 300);
        BibleResource resource = registry->resourceForPath(QDir(libraryDir.path()).filePath("bibles/long.xml"));
        QVERIFY(resource.isValid());
        QVERIFY(window.openResource(resource));
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        QScrollBar *bar = window.textView()->verticalScrollBar();
        QVERIFY(bar->maximum() > 0);
        bar->setValue(0);
        QVERIFY(window.goToChapter(4));
        const int chapter4 = bar->value();
        QVERIFY(chapter4 > 0);
        QVERIFY(window.goToVerse(20));
        QVERIFY(bar->value() >= chapter4);
        QVERIFY(window.goToChapter(1));
        QVERIFY(bar->value() < chapter4);
    }

    void windowsNavigateIndependently()
    {
        const BibleResource resource = resourceWithFormat("tanach-xml");
        BibleWindow first;
        BibleWindow second;
        QVERIFY(first.openResource(resource));
        QVERIFY(second.openResource(resource));
        QVERIFY(first.goTo("Exodus.xml", 2, 3));
        QCOMPARE(second.currentBookKey(), QString("Genesis.xml"));
        QCOMPARE(second.currentChapter(), 1);
        QCOMPARE(first.currentChapter(), 2);
    }

    void passageIsPersisted()
    {
        BibleWindow window;
        const BibleResource resource = resourceWithFormat("tanach-xml");
        QVERIFY(window.openResource(resource));
        QVERIFY(window.goTo("Exodus.xml", 2, 2));
        DefaultBibleSettings::setLastPassage(window.passage());

        const auto restored = DefaultBibleSettings::lastPassage();
        QCOMPARE(restored.resourceId, resource.id);
        QCOMPARE(restored.bookKey, QString("Exodus.xml"));
        QCOMPARE(restored.chapter, 2);
        QCOMPARE(restored.verse, 2);

        BibleWindow other;
        QVERIFY(other.openResource(registry->resource(restored.resourceId), restored.bookKey));
        QVERIFY(other.goTo(restored.bookKey, restored.chapter, restored.verse));
        QCOMPARE(other.passage().verse, 2);
    }

    void unavailableResourceIsRejected()
    {
        BibleWindow window;
        BibleResource missing;
        missing.id = "bible:missing";
        missing.path = QDir(libraryDir.path()).filePath("nope.xml");
        missing.format = "bible-xml";
        QString error;
        QVERIFY(!window.openResource(missing, QString(), &error));
        QVERIFY(!error.isEmpty());
    }
};

QTEST_MAIN(TestNavigation)
#include "tst_navigation.moc"
