#include <QAbstractTextDocumentLayout>
#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTextEdit>
#include <QWheelEvent>

#include "biblewindow.h"
#include "documentio.h"
#include "mainwindow.h"
#include "pathmanager.h"
#include "resourceregistry.h"
#include "texteditor.h"
#include "thememanager.h"
#include "zoomcontroller.h"
#include "testsupport.h"

namespace {

void sendWheel(QWidget *target, int delta, Qt::KeyboardModifiers modifiers)
{
    const QPointF position(target->width() / 2.0, target->height() / 2.0);
    QWheelEvent event(position, target->mapToGlobal(position), QPoint(), QPoint(0, delta),
                      Qt::NoButton, modifiers, Qt::NoScrollPhase, false);
    QApplication::sendEvent(target, &event);
}

qreal documentHeight(QTextEdit *view)
{
    return view->document()->documentLayout()->documentSize().height();
}

} // namespace

class TestZoom : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDir;
    QTemporaryDir libraryDir;
    BibleResource bible;

private slots:
    void initTestCase()
    {
        QVERIFY(settingsDir.isValid());
        QVERIFY(libraryDir.isValid());
        TestSupport::isolate(settingsDir.path(), "tst_zoom");
        QVERIFY(TestSupport::createLibrary(libraryDir.path()));
        PathManager::setLibraryRoot(libraryDir.path());
        ResourceRegistry::instance()->reload();
        bible = ResourceRegistry::instance()->resourceForPath(
            QDir(libraryDir.path()).filePath("bibles/eng.xml"));
        QVERIFY(bible.isValid());
    }

    void defaultsAndRange()
    {
        QTextEdit view;
        ZoomController zoom(&view);
        QCOMPARE(zoom.zoom(), 100);
        zoom.setZoom(10);
        QCOMPARE(zoom.zoom(), ZoomController::MinimumZoom);
        zoom.setZoom(1000);
        QCOMPARE(zoom.zoom(), ZoomController::MaximumZoom);
        zoom.resetZoom();
        QCOMPARE(zoom.zoom(), 100);
        QCOMPARE(ZoomController::clamp(49), 50);
        QCOMPARE(ZoomController::clamp(301), 300);
    }

    void stepping()
    {
        QTextEdit view;
        ZoomController zoom(&view);
        QSignalSpy spy(&zoom, &ZoomController::zoomChanged);
        zoom.zoomIn();
        QCOMPARE(zoom.zoom(), 110);
        zoom.zoomOut();
        zoom.zoomOut();
        QCOMPARE(zoom.zoom(), 90);
        QCOMPARE(spy.count(), 3);
        for(int i = 0; i < 30; ++i)
            zoom.zoomIn();
        QCOMPARE(zoom.zoom(), 300);
        for(int i = 0; i < 30; ++i)
            zoom.zoomOut();
        QCOMPARE(zoom.zoom(), 50);
        // Non-step values continue with the next step
        zoom.setZoom(133);
        zoom.zoomIn();
        QCOMPARE(zoom.zoom(), 150);
    }

    void zoomScalesLayoutButNotDocument()
    {
        QTextEdit view;
        view.resize(400, 300);
        view.show();    // a hidden QTextEdit has no layout to measure
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        view.setHtml("<p>plain text <span style='font-size:20pt'>explicit</span></p><h1>Head</h1>");
        ZoomController zoom(&view);
        const QString html = view.toHtml();
        const QFont font = view.document()->defaultFont();
        const qreal height = documentHeight(&view);

        zoom.setZoom(200);
        QVERIFY(documentHeight(&view) > height * 1.7);   // explicit sizes scale too
        QCOMPARE(view.toHtml(), html);
        QCOMPARE(view.document()->defaultFont(), font);
        QVERIFY(!view.document()->isModified());
        QVERIFY(!view.document()->isUndoAvailable());

        zoom.setZoom(50);
        QVERIFY(documentHeight(&view) < height * 0.7);
        zoom.resetZoom();
        QCOMPARE(documentHeight(&view), height);
    }

    void twoBibleWindowsHaveIndependentZoom()
    {
        BibleWindow first;
        BibleWindow second;
        QVERIFY(first.openResource(bible));
        QVERIFY(second.openResource(bible));
        first.resize(500, 400);
        second.resize(500, 400);
        first.show();
        second.show();
        QVERIFY(QTest::qWaitForWindowExposed(&first));
        QVERIFY(QTest::qWaitForWindowExposed(&second));
        const qreal height = documentHeight(second.textView());

        first.zoom()->setZoom(150);
        second.zoom()->setZoom(75);
        QCOMPARE(first.zoom()->zoom(), 150);
        QCOMPARE(second.zoom()->zoom(), 75);
        QVERIFY(documentHeight(first.textView()) > documentHeight(second.textView()));
        QVERIFY(documentHeight(second.textView()) < height);

        // Navigation keeps the zoom of the window
        QVERIFY(first.showBook("Exod"));
        QCOMPARE(first.zoom()->zoom(), 150);
        QCOMPARE(second.zoom()->zoom(), 75);
        QCOMPARE(ZoomController::forWidget(&first), first.zoom());
    }

    void controlWheelZooms()
    {
        BibleWindow window;
        QVERIFY(window.openResource(bible));
        QWidget *viewport = window.textView()->viewport();

        sendWheel(viewport, 120, Qt::ControlModifier);
        QCOMPARE(window.zoom()->zoom(), 110);
        sendWheel(viewport, -120, Qt::ControlModifier);
        sendWheel(viewport, -120, Qt::ControlModifier);
        QCOMPARE(window.zoom()->zoom(), 90);

        // Small trackpad deltas accumulate to one step
        for(int i = 0; i < 4; ++i)
            sendWheel(viewport, 30, Qt::ControlModifier);
        QCOMPARE(window.zoom()->zoom(), 100);

        // Without modifier the wheel scrolls and does not zoom
        sendWheel(viewport, 120, Qt::NoModifier);
        QCOMPARE(window.zoom()->zoom(), 100);
    }

    void zoomDoesNotChangeSavedDocument()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("doc.html");
        QVERIFY(TestSupport::writeFile(path, "<p>Text <span style='font-size:18pt'>sized</span></p>"));

        TextEditor editor;
        QVERIFY(editor.loadFile(path));
        QTextCursor cursor(editor.editor()->document());
        cursor.insertText("x");
        QVERIFY(editor.save());
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray unzoomed = file.readAll();
        file.close();

        editor.zoom()->setZoom(250);
        cursor.insertText("y");
        cursor.deletePreviousChar();
        QVERIFY(editor.save());
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), unzoomed);
        QCOMPARE(editor.zoom()->zoom(), 250);
    }

    void actionsActOnActiveMdiWindow()
    {
        ThemeManager theme;
        MainWindow window;
        auto *mdi = window.findChild<QMdiArea *>();
        QVERIFY(mdi);

        auto *first = new BibleWindow;
        auto *second = new BibleWindow;
        QVERIFY(first->openResource(bible));
        QVERIFY(second->openResource(bible));
        QMdiSubWindow *firstWindow = mdi->addSubWindow(first);
        QMdiSubWindow *secondWindow = mdi->addSubWindow(second);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        firstWindow->show();
        secondWindow->show();

        auto *zoomIn = window.findChild<QAction *>("actionZoomIn");
        auto *zoomOut = window.findChild<QAction *>("actionZoomOut");
        auto *reset = window.findChild<QAction *>("actionZoomOriginal");
        auto *label = window.findChild<QLabel *>("zoomLabel");
        QVERIFY(zoomIn && zoomOut && reset && label);

        mdi->setActiveSubWindow(firstWindow);
        zoomIn->trigger();
        zoomIn->trigger();
        QCOMPARE(first->zoom()->zoom(), 125);
        QCOMPARE(second->zoom()->zoom(), 100);
        QCOMPARE(label->text(), QString("Zoom: 125%"));

        mdi->setActiveSubWindow(secondWindow);
        QCOMPARE(label->text(), QString("Zoom: 100%"));
        zoomOut->trigger();
        QCOMPARE(second->zoom()->zoom(), 90);
        QCOMPARE(first->zoom()->zoom(), 125);
        QCOMPARE(label->text(), QString("Zoom: 90%"));

        mdi->setActiveSubWindow(firstWindow);
        reset->trigger();
        QCOMPARE(first->zoom()->zoom(), 100);
        QCOMPARE(second->zoom()->zoom(), 90);

        // Shortcuts are configured
        QVERIFY(zoomIn->shortcuts().contains(QKeySequence(QKeySequence::ZoomIn)));
        QCOMPARE(reset->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_0));

        mdi->closeAllSubWindows();
    }
};

QTEST_MAIN(TestZoom)
#include "tst_zoom.moc"
