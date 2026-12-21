#include <QTest>
#include <QSignalSpy>
#include <QSettings>
#include <QApplication>
#include "../thememanager.h"

class TestThemeManager : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QCoreApplication::setOrganizationName("EmmethTest");
        QCoreApplication::setApplicationName("tst_thememanager");
        QSettings settings;
        settings.clear();
    }

    void cleanupTestCase()
    {
        QSettings settings;
        settings.clear();
    }

    void defaultThemeIsLight()
    {
        ThemeManager tm;
        QCOMPARE(tm.currentTheme(), ThemeManager::Light);
    }

    void setDarkChangesTheme()
    {
        ThemeManager tm;
        tm.setTheme(ThemeManager::Dark);
        QCOMPARE(tm.currentTheme(), ThemeManager::Dark);
    }

    void setSystemDoesNotCrash()
    {
        ThemeManager tm;
        tm.setTheme(ThemeManager::System);
        QVERIFY(tm.currentTheme() == ThemeManager::System);
    }

    void setLightResetsTheme()
    {
        ThemeManager tm;
        tm.setTheme(ThemeManager::Dark);
        tm.setTheme(ThemeManager::Light);
        QCOMPARE(tm.currentTheme(), ThemeManager::Light);
    }

    void saveAndLoadRoundTrip()
    {
        {
            ThemeManager tm;
            tm.setTheme(ThemeManager::Dark);
            tm.saveToSettings();
        }
        {
            ThemeManager tm;
            QCOMPARE(tm.currentTheme(), ThemeManager::Light);
            tm.loadFromSettings();
            QCOMPARE(tm.currentTheme(), ThemeManager::Dark);
        }
    }

    void themeChangedSignalEmitted()
    {
        ThemeManager tm;
        QSignalSpy spy(&tm, &ThemeManager::themeChanged);
        tm.setTheme(ThemeManager::Dark);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.first().first().value<ThemeManager::Theme>(), ThemeManager::Dark);
    }

    void instanceReturnsPointer()
    {
        ThemeManager tm;
        QCOMPARE(ThemeManager::instance(), &tm);
    }
};

QTEST_MAIN(TestThemeManager)
#include "tst_thememanager.moc"
