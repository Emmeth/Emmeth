#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextEdit>

#include "documentio.h"
#include "texteditor.h"
#include "testsupport.h"

namespace {

/** First fragment containing the text. */
QTextCharFormat formatOf(const QTextDocument &document, const QString &text)
{
    for(QTextBlock block = document.begin(); block.isValid(); block = block.next()){
        for(auto it = block.begin(); !it.atEnd(); ++it){
            if(it.fragment().text().contains(text))
                return it.fragment().charFormat();
        }
    }
    return QTextCharFormat();
}

QTextBlock blockOf(const QTextDocument &document, const QString &text)
{
    for(QTextBlock block = document.begin(); block.isValid(); block = block.next())
        if(block.text().contains(text))
            return block;
    return QTextBlock();
}

} // namespace

class TestHtmlRoundtrip : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDir;
    QTemporaryDir tempDir;

    const QString hebrew = QString::fromUtf8("\u05d0\u05b8\u05d1 \u05d2\u05bc\u05b4\u05d3");
    const QString greek = QString::fromUtf8("\u1f08\u03b2\u03b3 \u03b4\u1fd6\u03b6");

private slots:
    void initTestCase()
    {
        QVERIFY(settingsDir.isValid());
        QVERIFY(tempDir.isValid());
        TestSupport::isolate(settingsDir.path(), "tst_htmlroundtrip");
    }

    void formatDetection()
    {
        QCOMPARE(DocumentIO::formatForPath("a.html"), DocumentIO::Format::Html);
        QCOMPARE(DocumentIO::formatForPath("a.HTM"), DocumentIO::Format::Html);
        QCOMPARE(DocumentIO::formatForPath("a.txt"), DocumentIO::Format::PlainText);
        QCOMPARE(DocumentIO::formatForPath("a.xml"), DocumentIO::Format::Unsupported);
        QVERIFY(DocumentIO::isEditableDocument("notes.html"));
        QVERIFY(!DocumentIO::isEditableDocument("bible.xml"));
    }

    void htmlRoundTripKeepsFormattingAndDirection()
    {
        QTextDocument original;
        original.setHtml(QStringLiteral(
            "<p dir='rtl'>%1 <b>bold</b></p>"
            "<p dir='ltr'>%2 <i>italic</i> <u>under</u> <s>strike</s></p>"
            "<p align='center'><span style='font-size:20pt; color:#aa0000'>big red</span></p>"
            "<ul><li>item</li></ul>").arg(hebrew, greek));

        const QString path = tempDir.filePath("roundtrip.html");
        QString error;
        QVERIFY2(DocumentIO::save(&original, path, &error), qPrintable(error));

        QTextDocument loaded;
        QVERIFY2(DocumentIO::load(&loaded, path, &error), qPrintable(error));
        QVERIFY(!loaded.isModified());

        QCOMPARE(loaded.toPlainText(), original.toPlainText());
        QVERIFY(loaded.toPlainText().contains(hebrew));
        QVERIFY(loaded.toPlainText().contains(greek));

        QCOMPARE(blockOf(loaded, hebrew).blockFormat().layoutDirection(), Qt::RightToLeft);
        QCOMPARE(blockOf(loaded, greek).blockFormat().layoutDirection(), Qt::LeftToRight);
        QVERIFY(blockOf(loaded, "big red").blockFormat().alignment() & Qt::AlignHCenter);
        QVERIFY(blockOf(loaded, "item").textList() != nullptr);

        QCOMPARE(formatOf(loaded, "bold").fontWeight(), int(QFont::Bold));
        QVERIFY(formatOf(loaded, "italic").fontItalic());
        QVERIFY(formatOf(loaded, "under").fontUnderline());
        QVERIFY(formatOf(loaded, "strike").fontStrikeOut());
        QCOMPARE(formatOf(loaded, "big red").fontPointSize(), 20.0);
        QCOMPARE(formatOf(loaded, "big red").foreground().color(), QColor("#aa0000"));

        // A second round trip is stable
        const QString second = tempDir.filePath("roundtrip2.html");
        QVERIFY(DocumentIO::save(&loaded, second));
        QTextDocument again;
        QVERIFY(DocumentIO::load(&again, second));
        QCOMPARE(again.toHtml(), loaded.toHtml());
    }

    void htmlIsRenderedNotShownAsSource()
    {
        const QString path = tempDir.filePath("source.html");
        QVERIFY(TestSupport::writeFile(path, "<html><body><p>Hello <b>World</b></p></body></html>"));
        TextEditor editor;
        QVERIFY(editor.loadFile(path));
        QCOMPARE(editor.editor()->toPlainText(), QString("Hello World"));
        QCOMPARE(formatOf(*editor.editor()->document(), "World").fontWeight(), int(QFont::Bold));
    }

    void plainTextIsLoadedLiterally()
    {
        const QString path = tempDir.filePath("markup.txt");
        QVERIFY(TestSupport::writeFile(path, "<b>not bold</b>\r\nsecond line"));
        TextEditor editor;
        QVERIFY(editor.loadFile(path));
        QCOMPARE(editor.editor()->toPlainText(), QString("<b>not bold</b>\nsecond line"));
        QVERIFY(!DocumentIO::hasRichFormatting(editor.editor()->document()));
    }

    void utf8RoundTripPlainText()
    {
        const QString text = hebrew + "\n" + greek + QString::fromUtf8("\n\u00e4\u00df \u20ac \U0001F4D6");
        QTextDocument document;
        document.setPlainText(text);
        const QString path = tempDir.filePath("utf8.txt");
        QVERIFY(DocumentIO::save(&document, path));

        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), text.toUtf8());     // UTF-8 without BOM

        QTextDocument loaded;
        QVERIFY(DocumentIO::load(&loaded, path));
        QCOMPARE(loaded.toPlainText(), text);
    }

    void decodingHonoursBomAndCharset()
    {
        // UTF-8 BOM
        QString text;
        QVERIFY(TestSupport::writeFile(tempDir.filePath("bom.txt"), "\xEF\xBB\xBF" "abc\xC3\xA4"));
        QVERIFY(DocumentIO::readText(tempDir.filePath("bom.txt"), &text));
        QCOMPARE(text, QString::fromUtf8("abc\u00e4"));

        // UTF-16 LE BOM
        QByteArray utf16("\xFF\xFE", 2);
        utf16 += QByteArray(reinterpret_cast<const char *>(QStringLiteral("\u05d0b").utf16()), 4);
        QVERIFY(TestSupport::writeFile(tempDir.filePath("utf16.txt"), utf16));
        QVERIFY(DocumentIO::readText(tempDir.filePath("utf16.txt"), &text));
        QCOMPARE(text, QString::fromUtf8("\u05d0b"));

        // Declared legacy charset in HTML
        QVERIFY(TestSupport::writeFile(tempDir.filePath("latin1.html"),
            "<html><head><meta charset=\"iso-8859-1\"></head><body>M\xFCller</body></html>"));
        QTextDocument document;
        QVERIFY(DocumentIO::load(&document, tempDir.filePath("latin1.html")));
        QCOMPARE(document.toPlainText(), QString::fromUtf8("M\u00fcller"));

        // Undeclared invalid UTF-8 falls back to Latin-1 without data loss
        bool fallback = false;
        QCOMPARE(DocumentIO::decode("M\xFCller", DocumentIO::Format::PlainText, &fallback),
                 QString::fromUtf8("M\u00fcller"));
        QVERIFY(fallback);
    }

    void richFormattingDetection()
    {
        QTextDocument plain;
        plain.setPlainText("just text");
        QVERIFY(!DocumentIO::hasRichFormatting(&plain));

        QTextDocument bold;
        bold.setHtml("<p>a <b>b</b></p>");
        QVERIFY(DocumentIO::hasRichFormatting(&bold));

        QTextDocument rtl;
        rtl.setHtml("<p dir='rtl'>x</p>");
        QVERIFY(DocumentIO::hasRichFormatting(&rtl));
    }

    void loadingMissingFileFails()
    {
        QTextDocument document;
        document.setPlainText("keep");
        QString error;
        QVERIFY(!DocumentIO::load(&document, tempDir.filePath("missing.html"), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(document.toPlainText(), QString("keep"));
    }
};

QTEST_MAIN(TestHtmlRoundtrip)
#include "tst_htmlroundtrip.moc"
