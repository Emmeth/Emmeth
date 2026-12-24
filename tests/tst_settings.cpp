#include <QTest>
#include <QSettings>
#include <QCoreApplication>
#include <QTemporaryDir>
#include "testsupport.h"

class TestSettings : public QObject
{
    Q_OBJECT

    QTemporaryDir settingsDir;

private slots:
    void initTestCase()
    {
        QVERIFY(settingsDir.isValid());
        TestSupport::isolate(settingsDir.path(), "tst_settings");
    }

    void cleanupTestCase()
    {
        QSettings settings;
        settings.clear();
    }

    void saveAndLoadLanguage()
    {
        {
            QSettings settings;
            settings.beginGroup("Common");
            settings.setValue("language", "Deutsch");
            settings.endGroup();
        }
        {
            QSettings settings;
            settings.beginGroup("Common");
            QString lang = settings.value("language").toString();
            settings.endGroup();
            QCOMPARE(lang, QString("Deutsch"));
        }
    }

    void saveAndLoadTheme()
    {
        {
            QSettings settings;
            settings.setValue("appearance/theme", 1);
        }
        {
            QSettings settings;
            int theme = settings.value("appearance/theme", 0).toInt();
            QCOMPARE(theme, 1);
        }
    }

    void saveAndLoadFont()
    {
        {
            QSettings settings;
            settings.beginGroup("Editor");
            settings.setValue("fontFamily", "SBL Hebrew");
            settings.setValue("fontSize", 18);
            settings.endGroup();
        }
        {
            QSettings settings;
            settings.beginGroup("Editor");
            QCOMPARE(settings.value("fontFamily").toString(), QString("SBL Hebrew"));
            QCOMPARE(settings.value("fontSize").toInt(), 18);
            settings.endGroup();
        }
    }

    void saveAndLoadWindowGeometry()
    {
        QByteArray geometry("fake_geometry_data");
        {
            QSettings settings;
            settings.setValue("mainwindow/geometry", geometry);
        }
        {
            QSettings settings;
            QByteArray loaded = settings.value("mainwindow/geometry").toByteArray();
            QCOMPARE(loaded, geometry);
        }
    }

    void defaultValueForMissingSetting()
    {
        QSettings settings;
        int val = settings.value("nonexistent/key", 42).toInt();
        QCOMPARE(val, 42);
    }
};

QTEST_GUILESS_MAIN(TestSettings)
#include "tst_settings.moc"
