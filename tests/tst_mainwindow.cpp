#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QMessageBox>
#include <QPointer>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include "aboutDialog.h"
#include "logindialog.h"
#include "mainwindow.h"
#include "thememanager.h"
#include "testsupport.h"

/**
 * Lifetime of the windows MainWindow creates (issue #25): dialogs are
 * shown and deleted when closed, panels are not duplicated, nothing is
 * left behind as a hidden child of the main window.
 */
class TestMainWindow : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDir;

    static QAction *action(MainWindow &window, const char *name)
    {
        auto *found = window.findChild<QAction *>(QString::fromLatin1(name));
        if(!found)
            qWarning("missing action %s", name);
        return found;
    }

private slots:
    void initTestCase()
    {
        QVERIFY(settingsDir.isValid());
        TestSupport::isolate(settingsDir.path(), "tst_mainwindow");
    }

    void aboutDialogIsShownAndDeleted()
    {
        ThemeManager theme;
        MainWindow window;
        QVERIFY(action(window, "actionAbout"));
        action(window, "actionAbout")->trigger();
        auto dialogs = window.findChildren<AboutDialog *>();
        QCOMPARE(dialogs.size(), 1);
        QPointer<AboutDialog> about = dialogs.first();
        QVERIFY(about->isVisible());
        QVERIFY(!about->windowTitle().isEmpty());
        // No second, parentless top-level dialog
        int topLevelDialogs = 0;
        for(QWidget *widget : QApplication::topLevelWidgets())
            if(qobject_cast<QDialog *>(widget) && widget->isVisible())
                ++topLevelDialogs;
        QCOMPARE(topLevelDialogs, 1);

        about->close();
        QTRY_VERIFY(about.isNull());

        action(window, "actionAbout")->trigger();
        action(window, "actionAbout")->trigger();
        QCOMPARE(window.findChildren<AboutDialog *>().size(), 2);
        for(AboutDialog *dialog : window.findChildren<AboutDialog *>())
            dialog->close();
        QTRY_COMPARE(window.findChildren<AboutDialog *>().size(), 0);
    }

    void loginDialogIsShownAndDeleted()
    {
        ThemeManager theme;
        MainWindow window;
        QVERIFY(action(window, "actionLogin"));
        action(window, "actionLogin")->trigger();
        auto dialogs = window.findChildren<loginDialog *>();
        QCOMPARE(dialogs.size(), 1);
        QPointer<loginDialog> login = dialogs.first();
        QVERIFY(login->isVisible());
        login->reject();
        QTRY_VERIFY(login.isNull());
    }

    void scriptingPanelExistsOnce()
    {
        ThemeManager theme;
        MainWindow window;
        QVERIFY(action(window, "actionScripts"));
        action(window, "actionScripts")->trigger();
        action(window, "actionScripts")->trigger();
        const auto docks = window.findChildren<QDockWidget *>("scriptingDock");
        QCOMPARE(docks.size(), 1);
        QVERIFY(docks.first()->widget());
        QCOMPARE(docks.first()->widget()->findChildren<QTextEdit *>().size(), 2);

        // Closed panels are shown again, not duplicated
        docks.first()->close();
        action(window, "actionScripts")->trigger();
        QCOMPARE(window.findChildren<QDockWidget *>("scriptingDock").size(), 1);
        QVERIFY(!docks.first()->isHidden());
    }

    void quitQuestionLeavesNothingBehind()
    {
        ThemeManager theme;
        MainWindow window;
        QVERIFY(action(window, "actionQuit"));
        bool answered = false;
        QTimer::singleShot(0, this, [&answered]{
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if(box){
                QVERIFY(box->checkBox());
                box->button(QMessageBox::Abort)->click();      // keep the application running
                answered = true;
            }
        });
        action(window, "actionQuit")->trigger();
        QVERIFY(answered);
        QCOMPARE(window.findChildren<QMessageBox *>().size(), 0);
    }
};

QTEST_MAIN(TestMainWindow)
#include "tst_mainwindow.moc"
