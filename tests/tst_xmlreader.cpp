#include <QTest>
#include <QDebug>
#include <QDir>
#include "../xmlreader.h"
#include "testsupport.h"
#include <QTemporaryDir>

class TestXmlReader : public QObject
{
    Q_OBJECT

private:
    QString fixturesPath;
    QTemporaryDir tempDir;

    QString path(const QString &relative) const { return QDir(tempDir.path()).filePath(relative); }

private slots:
    void initTestCase()
    {
        fixturesPath = QDir(QCoreApplication::applicationDirPath()).absoluteFilePath("fixtures");
        if (!QDir(fixturesPath).exists())
            fixturesPath = QString(FIXTURES_DIR);
        QVERIFY(tempDir.isValid());
        QVERIFY(TestSupport::createLibrary(tempDir.path()));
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
    /* ---- Format aware API ------------------------------------------ */

    void detectFormats()
    {
        QCOMPARE(xmlReader::detectFormat(path("bibles/tanach-xml")), xmlReader::Format::TanachXml);
        QCOMPARE(xmlReader::detectFormat(path("bibles/tanach-xml/Genesis.xml")), xmlReader::Format::TanachXml);
        QCOMPARE(xmlReader::detectFormat(path("bibles/SBLGNTxml/sblgnt.xml")), xmlReader::Format::SblgntXml);
        QCOMPARE(xmlReader::detectFormat(path("bibles/eng.xml")), xmlReader::Format::SimpleBibleXml);
        QCOMPARE(xmlReader::detectFormat(path("bibles/lexicon.xml")), xmlReader::Format::Unknown);
        QCOMPARE(xmlReader::detectFormat(path("does-not-exist.xml")), xmlReader::Format::Unknown);
        QCOMPARE(xmlReader::detectFormat(fixturesPath + "/test_sblgnt.xml"), xmlReader::Format::SblgntXml);
    }

    void formatNamesRoundTrip()
    {
        for(auto format : {xmlReader::Format::TanachXml, xmlReader::Format::SblgntXml,
                           xmlReader::Format::SimpleBibleXml})
            QCOMPARE(xmlReader::formatFromName(xmlReader::formatName(format)), format);
        QCOMPARE(xmlReader::formatFromName("osis"), xmlReader::Format::Unknown);
    }

    void tanachBooksInCanonicalOrderWithoutIndexFiles()
    {
        const auto books = xmlReader::readBooks(path("bibles/tanach-xml"), xmlReader::Format::TanachXml);
        QCOMPARE(books.size(), 2);
        QCOMPARE(books.at(0).key, QString("Genesis.xml"));   // not alphabetical (Exodus < Genesis)
        QCOMPARE(books.at(1).key, QString("Exodus.xml"));
        QVERIFY(books.at(0).oldTestament);
    }

    void renderTanachBook()
    {
        const RenderedBook book = xmlReader::renderBook(path("bibles/tanach-xml"),
                                                        xmlReader::Format::TanachXml, "Exodus.xml");
        QVERIFY2(book.isValid(), qPrintable(book.error));
        QVERIFY(book.rightToLeft);
        QCOMPARE(book.chapters, QStringList({"1", "2"}));
        QCOMPARE(book.verseCounts, QList<int>({2, 3}));
        QVERIFY(book.html.contains("id=\"ch_2\""));
        QVERIFY(book.html.contains("id=\"c2_v3\""));
        QVERIFY(book.html.contains("dir=\"rtl\""));
        // Morpheme separators removed, no space after maqaf
        QVERIFY(book.html.contains(QString::fromUtf8("אבג ")));
        QVERIFY(book.html.contains(QString::fromUtf8("דה־וז")));
        // Tanach.us note markers (<x>) inside words are not text
        QVERIFY(book.html.contains(QString::fromUtf8("חט ")));
        QVERIFY(!book.html.contains(QString::fromUtf8("חטc")));
        QVERIFY(!book.html.contains(QString::fromUtf8("חט1")));
    }

    void sblgntBooksAndRendering()
    {
        const QString file = path("bibles/SBLGNTxml/sblgnt.xml");
        const auto books = xmlReader::readBooks(file, xmlReader::Format::SblgntXml);
        QCOMPARE(books.size(), 2);
        QCOMPARE(books.at(0).key, QString("Mt"));
        QCOMPARE(books.at(0).name, QString::fromUtf8("αβγ"));
        QVERIFY(books.at(0).newTestament);

        const RenderedBook book = xmlReader::renderBook(file, xmlReader::Format::SblgntXml, "Mt");
        QVERIFY2(book.isValid(), qPrintable(book.error));
        QVERIFY(!book.rightToLeft);
        QCOMPARE(book.chapters, QStringList({"1", "2"}));
        QCOMPARE(book.verseCounts, QList<int>({2, 3}));
        QVERIFY(book.html.contains("id=\"c1_v1\""));
        QVERIFY(book.html.contains("id=\"c2_v3\""));
        QVERIFY(!book.html.contains("<p></p>"));

        const RenderedBook mark = xmlReader::renderBook(file, xmlReader::Format::SblgntXml, "Mk");
        QVERIFY(mark.isValid());
        QCOMPARE(mark.chapters.size(), 1);
        QVERIFY(!mark.html.contains(QString::fromUtf8("αβγ")));   // only the requested book
    }

    void simpleBibleBooksAndRendering()
    {
        const QString file = path("bibles/eng.xml");
        const auto books = xmlReader::readBooks(file, xmlReader::Format::SimpleBibleXml);
        QCOMPARE(books.size(), 3);
        QCOMPARE(books.at(0).key, QString("Gen"));
        QCOMPARE(books.at(0).name, QString("Genesis"));
        QVERIFY(books.at(0).oldTestament);
        QVERIFY(books.at(2).newTestament);

        const RenderedBook book = xmlReader::renderBook(file, xmlReader::Format::SimpleBibleXml, "Gen");
        QVERIFY2(book.isValid(), qPrintable(book.error));
        QCOMPARE(book.verseCounts, QList<int>({3, 2}));
        QVERIFY(book.html.contains("<i>marked</i> alpha"));     // italics kept, spacing intact
        QVERIFY(!book.html.contains("six zeta"));               // other book not rendered
        QVERIFY(!book.rightToLeft);
    }

    void simpleBibleHebrewIsRightToLeft()
    {
        const QString file = path("hebrew.xml");
        QVERIFY(TestSupport::writeFile(file, TestSupport::simpleBible("HEB", "Hebrew", TestSupport::hebrewText(), false)));
        const RenderedBook book = xmlReader::renderBook(file, xmlReader::Format::SimpleBibleXml, "Gen");
        QVERIFY(book.isValid());
        QVERIFY(book.rightToLeft);
        QVERIFY(book.html.contains("dir=\"rtl\""));
    }

    void htmlSpecialCharactersAreEscaped()
    {
        const QString file = path("escape.xml");
        QVERIFY(TestSupport::writeFile(file, TestSupport::simpleBible("ESC", "Escape", "a &lt;b&gt; &amp; c", false)));
        const RenderedBook book = xmlReader::renderBook(file, xmlReader::Format::SimpleBibleXml, "Gen");
        QVERIFY(book.isValid());
        QVERIFY(book.html.contains("a &lt;b&gt; &amp; c"));
        QVERIFY(!book.html.contains("<b> &"));
    }

    void osisIdsAcrossFormats()
    {
        using F = xmlReader::Format;
        QCOMPARE(xmlReader::osisIdForBook(F::TanachXml, "Genesis.xml"), QString("Gen"));
        QCOMPARE(xmlReader::osisIdForBook(F::TanachXml, "Samuel_1.xml"), QString("1Sam"));
        QCOMPARE(xmlReader::osisIdForBook(F::TanachXml, "Song_of_Songs.xml"), QString("Song"));
        QCOMPARE(xmlReader::osisIdForBook(F::TanachXml, "Chronicles_2.xml"), QString("2Chr"));
        QCOMPARE(xmlReader::osisIdForBook(F::SblgntXml, "Mt"), QString("Matt"));
        QCOMPARE(xmlReader::osisIdForBook(F::SblgntXml, "Lu"), QString("Luke"));
        QCOMPARE(xmlReader::osisIdForBook(F::SblgntXml, "Jam"), QString("Jas"));
        QCOMPARE(xmlReader::osisIdForBook(F::SblgntXml, "Re"), QString("Rev"));
        QCOMPARE(xmlReader::osisIdForBook(F::SimpleBibleXml, "Exod"), QString("Exod"));
        QCOMPARE(xmlReader::osisIdForBook(F::SimpleBibleXml, "matt"), QString("Matt"));
        QVERIFY(xmlReader::osisIdForBook(F::SimpleBibleXml, "Tob").isEmpty());
        QVERIFY(xmlReader::osisIdForBook(F::TanachXml, "TanachIndex.xml").isEmpty());

        // readBooks() fills the id for every format
        const QString bibles = path("bibles");
        for(const BibleBook &book : xmlReader::readBooks(bibles + "/tanach-xml", F::TanachXml))
            QVERIFY2(!book.osisId.isEmpty(), qPrintable(book.key));
        const auto greek = xmlReader::readBooks(bibles + "/SBLGNTxml/sblgnt.xml", F::SblgntXml);
        QCOMPARE(greek.first().osisId, QString("Matt"));
        QCOMPARE(greek.last().osisId, QString("Mark"));
    }

    void unknownBookAndBrokenXmlReportErrors()
    {
        const RenderedBook missing = xmlReader::renderBook(path("bibles/eng.xml"),
                                                           xmlReader::Format::SimpleBibleXml, "Rev");
        QVERIFY(!missing.isValid());
        QVERIFY(!missing.error.isEmpty());

        const QString broken = path("broken.xml");
        QVERIFY(TestSupport::writeFile(broken, "<bible><book num=\"Gen\"><chapter num=\"1\"><verse num=\"1\">x</chapter>"));
        const RenderedBook result = xmlReader::renderBook(broken, xmlReader::Format::SimpleBibleXml, "Gen");
        QVERIFY(!result.isValid());
        QVERIFY(!result.error.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestXmlReader)
#include "tst_xmlreader.moc"
