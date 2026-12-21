#include <QAction>
#include <QApplication>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "iconmanager.h"
#include "thememanager.h"
#include "testsupport.h"

namespace {

/** Color of the first fully opaque pixel. */
QColor strokeColor(const QIcon &icon, QIcon::Mode mode = QIcon::Normal)
{
    const QImage image = icon.pixmap(QSize(24, 24), 1.0, mode).toImage();
    QColor best;
    int bestAlpha = 0;
    for(int y = 0; y < image.height(); ++y){
        for(int x = 0; x < image.width(); ++x){
            const QColor c = image.pixelColor(x, y);
            if(c.alpha() > bestAlpha){
                bestAlpha = c.alpha();
                best = c;
            }
        }
    }
    best.setAlpha(255);
    return best;
}

} // namespace

class TestIconManager : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDir;
    const QStringList toolbarIcons = {"book-open", "book-plus", "file-plus", "folder-open", "save",
                                      "printer", "copy", "scissors", "clipboard-paste", "undo-2",
                                      "redo-2", "zoom-in", "zoom-out", "search", "settings",
                                      "chevron-left", "chevron-right"};

private slots:
    void initTestCase()
    {
        QVERIFY(settingsDir.isValid());
        TestSupport::isolate(settingsDir.path(), "tst_iconmanager");
    }

    void allIconsAreAvailableWithUniformStroke()
    {
        for(const QString &name : toolbarIcons){
            QVERIFY2(IconManager::hasIcon(name), qPrintable(name));
            QFile file(IconManager::resourcePath(name));
            QVERIFY(file.open(QIODevice::ReadOnly));
            const QByteArray svg = file.readAll();
            QVERIFY2(svg.contains("stroke=\"currentColor\""), qPrintable(name));
            QVERIFY2(svg.contains("stroke-width=\"2\""), qPrintable(name));
            QVERIFY2(svg.contains("viewBox=\"0 0 24 24\""), qPrintable(name));
            QVERIFY(!IconManager::instance()->icon(name).isNull());
        }
        QVERIFY(IconManager::instance()->icon("does-not-exist").isNull());
        QCOMPARE(IconManager::toolbarIconSize(), 20);
    }

    void licenseIsShipped()
    {
        QFile license(QStringLiteral(FIXTURES_DIR "/../../assets/icons/lucide/LICENSE"));
        QVERIFY(license.open(QIODevice::ReadOnly));
        QVERIFY(license.readAll().contains("ISC License"));
    }

    void tinting()
    {
        const QByteArray svg = "<svg stroke=\"currentColor\"><path/></svg>";
        QCOMPARE(IconManager::tintedSvg(svg, QColor("#123456")),
                 QByteArray("<svg stroke=\"#123456\"><path/></svg>"));
        QVERIFY(IconManager::tintedSvg(svg, QColor(0, 0, 0, 128)).contains("opacity=\"0.50"));
    }

    void iconsFollowThePalette()
    {
        ThemeManager theme;
        const QIcon icon = IconManager::instance()->icon("save");

        theme.setTheme(ThemeManager::Light);
        const QColor light = strokeColor(icon);
        QCOMPARE(light, qApp->palette().color(QPalette::WindowText));

        theme.setTheme(ThemeManager::Dark);
        const QColor dark = strokeColor(icon);
        QCOMPARE(dark, qApp->palette().color(QPalette::WindowText));
        QVERIFY(dark.lightness() > light.lightness());

        // Disabled icons use the disabled color
        const QColor disabled = strokeColor(icon, QIcon::Disabled);
        QVERIFY(disabled != dark);
        theme.setTheme(ThemeManager::System);
    }

    void boundActionsAreRefreshedOnThemeChange()
    {
        ThemeManager theme;
        QAction action;
        IconManager::instance()->bind(&action, "copy");
        QVERIFY(!action.icon().isNull());

        QSignalSpy changed(&action, &QAction::changed);
        QSignalSpy refreshed(IconManager::instance(), &IconManager::iconsChanged);
        theme.setTheme(ThemeManager::Dark);
        QCoreApplication::processEvents();
        IconManager::instance()->refresh();
        QVERIFY(refreshed.count() >= 1);
        QVERIFY(changed.count() >= 1);
        QCOMPARE(strokeColor(action.icon()), qApp->palette().color(QPalette::WindowText));
        theme.setTheme(ThemeManager::System);
    }

    void highDpiPixmaps()
    {
        const QIcon icon = IconManager::instance()->icon("zoom-in");
        const QPixmap pixmap = icon.pixmap(QSize(20, 20), 2.0);
        QCOMPARE(pixmap.size(), QSize(40, 40));
        QCOMPARE(pixmap.devicePixelRatio(), 2.0);
    }
};

QTEST_MAIN(TestIconManager)
#include "tst_iconmanager.moc"
