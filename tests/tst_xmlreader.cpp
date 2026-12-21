#include <QTest>
#include <QDebug>
#include <QDir>
#include "../xmlreader.h"

class TestXmlReader : public QObject
{
    Q_OBJECT

private:
    QString fixturesPath;

private slots:
    void initTestCase()
    {
        fixturesPath = QDir(QCoreApplication::applicationDirPath()).absoluteFilePath("fixtures");
        if (!QDir(fixturesPath).exists())
            fixturesPath = QString(FIXTURES_DIR);
    }

    void loadTanachReturnsContent()
    {
        xmlReader reader;
        QString result = reader.load(fixturesPath + "/test_tanach.xml");
        QVERIFY(!result.isEmpty());
    }

    void loadTanachContainsHebrew()
    {
        xmlReader reader;
        QString result = reader.load(fixturesPath + "/test_tanach.xml");
        QVERIFY2(result.contains(QString::fromUtf8("רֵאשִׁ")),
                 "Result should contain Hebrew characters from Genesis 1:1");
    }

    void loadTanachContainsChapterAnchors()
    {
        xmlReader reader;
        QString result = reader.load(fixturesPath + "/test_tanach.xml");
        QVERIFY2(result.contains("id=\"ch_1\""), "Missing chapter 1 anchor");
        QVERIFY2(result.contains("id=\"ch_2\""), "Missing chapter 2 anchor");
    }

    void loadTanachContainsVerseAnchors()
    {
        xmlReader reader;
        QString result = reader.load(fixturesPath + "/test_tanach.xml");
        QVERIFY2(result.contains("id=\"c1_v1\""), "Missing verse anchor c1_v1");
        QVERIFY2(result.contains("id=\"c1_v2\""), "Missing verse anchor c1_v2");
        QVERIFY2(result.contains("id=\"c1_v3\""), "Missing verse anchor c1_v3");
        QVERIFY2(result.contains("id=\"c2_v1\""), "Missing verse anchor c2_v1");
        QVERIFY2(!result.contains("id=\"c0_v"), "Chapter counter should not produce c0_ anchors");
    }

    void loadTanachContainsParashah()
    {
        xmlReader reader;
        QString result = reader.load(fixturesPath + "/test_tanach.xml");
        QVERIFY2(result.contains(QString::fromUtf8("פ")), "Missing pe marker");
        QVERIFY2(result.contains(QString::fromUtf8("ס")), "Missing samekh marker");
    }

    void loadSblgntReturnsContent()
    {
        xmlReader reader;
        QString result = reader.load(fixturesPath + "/test_sblgnt.xml");
        QVERIFY(!result.isEmpty());
    }

    void loadSblgntContainsGreek()
    {
        xmlReader reader;
        QString result = reader.load(fixturesPath + "/test_sblgnt.xml");
        QVERIFY2(result.contains(QString::fromUtf8("λόγος")),
                 "Result should contain Greek word logos");
    }

    void loadSblgntContainsTitle()
    {
        xmlReader reader;
        QString result = reader.load(fixturesPath + "/test_sblgnt.xml");
        QVERIFY2(result.contains(QString::fromUtf8("ΚΑΤΑ ΙΩΑΝΝΗΝ")),
                 "Result should contain book title");
    }

    void loadSblgntContainsVerseNumbers()
    {
        xmlReader reader;
        QString result = reader.load(fixturesPath + "/test_sblgnt.xml");
        QVERIFY2(result.contains("1:1"), "Missing verse number 1:1");
        QVERIFY2(result.contains("1:2"), "Missing verse number 1:2");
    }

    void readChapterVersesCountsCorrectly()
    {
        xmlReader reader;
        QStringList verses = reader.readChapterVerses(fixturesPath + "/test_tanach.xml");
        QCOMPARE(verses.count(), 2);
        QCOMPARE(verses[0].toInt(), 3);
        QCOMPARE(verses[1].toInt(), 3);
    }

    void readBookTitleExtractsCorrectly()
    {
        xmlReader reader;
        QString title = reader.readBookTitle(fixturesPath + "/test_tanach.xml");
        QCOMPARE(title, QString("Genesis"));
    }

    void loadInvalidFileReturnsEmpty()
    {
        xmlReader reader;
        QString result = reader.load("/nonexistent/path/file.xml");
        QVERIFY(result.isEmpty());
    }

    void readChapterVersesInvalidFileReturnsEmpty()
    {
        xmlReader reader;
        QStringList result = reader.readChapterVerses("/nonexistent/path/file.xml");
        QVERIFY(result.isEmpty());
    }

    void readBookTitleInvalidFileReturnsEmpty()
    {
        xmlReader reader;
        QString result = reader.readBookTitle("/nonexistent/path/file.xml");
        QVERIFY(result.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestXmlReader)
#include "tst_xmlreader.moc"
