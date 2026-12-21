#include <QApplication>
#include <QSettings>
#include <QSignalSpy>
#include <QStyle>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QTest>

#include "thememanager.h"
#include "testsupport.h"

namespace {

int windowLightness()
{
    return qApp->palette().color(QPalette::Window).lightness();
}

} // namespace

class TestThemeManager : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDir;

private slots:
    void initTestCase()
    {
        QVERIFY(settingsDir.isValid());
        TestSupport::isolate(settingsDir.path(), "tst_thememanager");
    }

    void init()
    {
        QSettings().clear();
    }

    void defaultThemeIsSystem()
    {
        ThemeManager tm;
        QCOMPARE(tm.currentTheme(), ThemeManager::System);
        tm.loadFromSettings();
        QCOMPARE(tm.currentTheme(), ThemeManager::System);
        QCOMPARE(ThemeManager::instance(), &tm);
    }

    void lightAndDarkAreApplied()
    {
        ThemeManager tm;
        tm.setTheme(ThemeManager::Dark);
        QCOMPARE(tm.effectiveColorScheme(), Qt::ColorScheme::Dark);
        QVERIFY(windowLightness() < 128);

        tm.setTheme(ThemeManager::Light);
        QCOMPARE(tm.effectiveColorScheme(), Qt::ColorScheme::Light);
        QVERIFY(windowLightness() > 128);
    }

    void switchingFromSystemToLightWorks()
    {
        // Regression: Light used to stay dark after System/Dark.
        ThemeManager tm;
        tm.setTheme(ThemeManager::Dark);
        tm.setTheme(ThemeManager::System);
        tm.setTheme(ThemeManager::Light);
        QCOMPARE(tm.currentTheme(), ThemeManager::Light);
        QCOMPARE(tm.effectiveColorScheme(), Qt::ColorScheme::Light);
        QVERIFY(windowLightness() > 128);
    }

    void systemRemovesOverrides()
    {
        ThemeManager tm;
        tm.setTheme(ThemeManager::Dark);
        tm.setTheme(ThemeManager::System);
        QVERIFY(!tm.usesFallbackPalette());
        // No explicit application palette is left behind
        QCOMPARE(qApp->palette().resolveMask(), QPalette().resolveMask());
    }

    void fallbackIsUsedOnlyWhenOverrideIsUnsupported()
    {
        ThemeManager tm;
        tm.setTheme(ThemeManager::Dark);
        const bool supported = QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
        QCOMPARE(tm.usesFallbackPalette(), !supported);
        if(tm.usesFallbackPalette())
            QCOMPARE(qApp->style()->name(), QString("fusion"));
        tm.setTheme(ThemeManager::System);
        QVERIFY(!tm.usesFallbackPalette());
    }

    void signalsAreEmitted()
    {
        ThemeManager tm;
        QSignalSpy themeSpy(&tm, &ThemeManager::themeChanged);
        QSignalSpy schemeSpy(&tm, &ThemeManager::colorSchemeApplied);
        tm.setTheme(ThemeManager::Dark);
        QCOMPARE(themeSpy.count(), 1);
        QCOMPARE(schemeSpy.count(), 1);
        QCOMPARE(schemeSpy.first().first().value<Qt::ColorScheme>(), Qt::ColorScheme::Dark);
        tm.setTheme(ThemeManager::Dark);      // same theme: re-applied, no theme change
        QCOMPARE(themeSpy.count(), 1);
    }

    void systemModeFollowsOperatingSystemChanges()
    {
        ThemeManager tm;
        QSignalSpy schemeSpy(&tm, &ThemeManager::colorSchemeApplied);

        tm.setTheme(ThemeManager::Light);
        schemeSpy.clear();
        emit QGuiApplication::styleHints()->colorSchemeChanged(Qt::ColorScheme::Dark);
        QCOMPARE(schemeSpy.count(), 0);                       // explicit theme ignores the OS
        QCOMPARE(tm.effectiveColorScheme(), Qt::ColorScheme::Light);

        tm.setTheme(ThemeManager::System);
        schemeSpy.clear();
        emit QGuiApplication::styleHints()->colorSchemeChanged(Qt::ColorScheme::Dark);
        QCOMPARE(schemeSpy.count(), 1);                       // System re-applies
    }

    void persistence()
    {
        {
            ThemeManager tm;
            tm.setTheme(ThemeManager::Dark);
            tm.saveToSettings();
        }
        QCOMPARE(QSettings().value(ThemeManager::settingsKey()).toString(), QString("dark"));
        {
            ThemeManager tm;
            tm.loadFromSettings();
            QCOMPARE(tm.currentTheme(), ThemeManager::Dark);
            QCOMPARE(tm.effectiveColorScheme(), Qt::ColorScheme::Dark);
        }
        // Legacy integer values are still accepted
        QSettings().setValue(ThemeManager::settingsKey(), 0);
        ThemeManager tm;
        tm.loadFromSettings();
        QCOMPARE(tm.currentTheme(), ThemeManager::Light);
    }

    void stringConversion()
    {
        for(auto theme : {ThemeManager::Light, ThemeManager::Dark, ThemeManager::System})
            QCOMPARE(ThemeManager::themeFromString(ThemeManager::themeToString(theme)), theme);
        QCOMPARE(ThemeManager::themeFromString("garbage", ThemeManager::Dark), ThemeManager::Dark);
        QCOMPARE(ThemeManager::themeFromString(" LIGHT "), ThemeManager::Light);
    }

    void cleanupTestCase()
    {
        QGuiApplication::styleHints()->unsetColorScheme();
    }
};

QTEST_MAIN(TestThemeManager)
#include "tst_thememanager.moc"
