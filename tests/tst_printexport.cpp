#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QMdiArea>
#include <QMimeData>
#include <QMdiSubWindow>
#include <QPainter>
#include <QPdfWriter>
#include <QProcess>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QXmlStreamReader>
#include <QtPrintSupport/QPrintPreviewWidget>

#include "biblepassage.h"
#include "biblewindow.h"
#include "documentexporter.h"
#include "documentio.h"
#include "documentprinter.h"
#include "mainwindow.h"
#include "pathmanager.h"
#include "printdialog.h"
#include "printsettings.h"
#include "resourceregistry.h"
#include "thememanager.h"
#include "wordbridge.h"
#include "xmlreader.h"
#include "testsupport.h"

using Kind = BiblePassage::Range::Kind;

namespace {

int pdfPageCount(const QString &fileName)
{
    QFile file(fileName);
    if(!file.open(QIODevice::ReadOnly))
        return -1;
    static const QRegularExpression page(QStringLiteral("/Type\\s*/Page(?!s)"));
    return int(QString::fromLatin1(file.readAll()).count(page));
}

QByteArray readFile(const QString &fileName)
{
    QFile file(fileName);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

/** Leftmost x of a dark pixel. */
int leftInk(const QImage &image)
{
    for(int x = 0; x < image.width(); ++x)
        for(int y = 0; y < image.height(); ++y)
            if(qGray(image.pixel(x, y)) < 128)
                return x;
    return -1;
}

QImage renderPage(DocumentPrinter &printer, int page)
{
    QImage image(QSize(794, 1123), QImage::Format_RGB32);    // A4 at 96 dpi
    image.setDotsPerMeterX(3780);
    image.setDotsPerMeterY(3780);
    image.fill(Qt::white);
    QPainter painter(&image);
    printer.paintPage(&painter, &image, page);
    return image;
}

QString unzipEntry(const QString &archive, const QString &entry)
{
    QProcess unzip;
    unzip.start(QStringLiteral("unzip"), {QStringLiteral("-p"), archive, entry});
    unzip.waitForFinished(10000);
    return QString::fromUtf8(unzip.readAllStandardOutput());
}

bool toolAvailable(const QString &program)
{
    return !QStandardPaths::findExecutable(program).isEmpty();
}

} // namespace

class TestPrintExport : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDir;
    QTemporaryDir libraryDir;
    QTemporaryDir outDir;
    const QString hebrew = QString::fromUtf8("\u05d9\u05db");      // text of Genesis 2:1 in the fixture

    static BibleResource res(const QString &id) { return ResourceRegistry::instance()->resource(id); }

    QString out(const QString &name) const { return QDir(outDir.path()).filePath(name); }

    std::unique_ptr<QTextDocument> renderedBook(const QString &id, const QString &key, RenderedBook *rendered)
    {
        const BibleResource resource = res(id);
        *rendered = xmlReader::renderBook(resource.path, xmlReader::formatFromName(resource.format), key);
        auto document = std::make_unique<QTextDocument>();
        document->setHtml(rendered->html);
        return document;
    }

    BiblePassage::Source source(const RenderedBook &rendered, const QString &book)
    {
        BiblePassage::Source s;
        s.resourceName = QStringLiteral("TEST");
        s.bookName = book;
        s.chapterLabels = rendered.chapters;
        s.rightToLeft = rendered.rightToLeft;
        return s;
    }

    std::unique_ptr<QTextDocument> longDocument()
    {
        auto document = std::make_unique<QTextDocument>();
        QString html;
        for(int i = 1; i <= 120; ++i)
            html += QStringLiteral("<p>Paragraph %1 with some text that fills the line and wraps around "
                                   "the page in a predictable way.</p>").arg(i);
        document->setHtml(html);
        QFont font = document->defaultFont();
        font.setPointSize(12);
        document->setDefaultFont(font);
        return document;
    }

private slots:
    void initTestCase()
    {
        QVERIFY(settingsDir.isValid() && libraryDir.isValid() && outDir.isValid());
        TestSupport::isolate(settingsDir.path(), "tst_printexport");
        QVERIFY(TestSupport::createLibrary(libraryDir.path()));
        PathManager::setLibraryRoot(libraryDir.path());
        ResourceRegistry::instance()->reload();
    }

    // ------------------------------------------------------- settings

    void pageGeometry()
    {
        PrintSettings s;
        s.marginInner = 30;
        s.marginOuter = 10;
        s.marginTop = 15;
        s.marginBottom = 25;
        s.gutter = 8;
        QCOMPARE(s.paperSize(), QSizeF(210, 297));
        QCOMPARE(s.contentSize(), QSizeF(210 - 30 - 10 - 8, 297 - 15 - 25));
        // One-sided: binding always on the left
        QCOMPARE(s.contentRect(1).left(), 38.0);
        QCOMPARE(s.contentRect(2).left(), 38.0);
        // Facing pages: inside margin + gutter alternate
        s.mirrorMargins = true;
        QCOMPARE(s.contentRect(1).left(), 38.0);
        QCOMPARE(s.contentRect(2).left(), 10.0);
        QCOMPARE(s.contentRect(2).right(), 210.0 - 38.0);
        // Gutter at the top
        s.gutterPosition = PrintSettings::GutterPosition::Top;
        QCOMPARE(s.contentRect(1).top(), 23.0);
        QCOMPARE(s.contentSize().width(), 210.0 - 40.0);
        // Landscape
        s.orientation = QPageLayout::Landscape;
        QCOMPARE(s.paperSize(), QSizeF(297, 210));
        // Invalid margins
        s.marginInner = 290;
        QVERIFY(!s.isValid());
    }

    void pageRangeAndPersistence()
    {
        PrintSettings s;
        QVERIFY(s.includesPage(1) && s.includesPage(99));
        s.fromPage = 2;
        s.toPage = 3;
        QVERIFY(!s.includesPage(1) && s.includesPage(2) && s.includesPage(3) && !s.includesPage(4));

        PrintSettings stored;
        stored.pageSize = QPageSize(QPageSize::A5);
        stored.orientation = QPageLayout::Landscape;
        stored.marginInner = 25;
        stored.marginOuter = 12;
        stored.gutter = 7;
        stored.gutterPosition = PrintSettings::GutterPosition::Top;
        stored.mirrorMargins = true;
        stored.scalePercent = 85;
        stored.header = false;
        stored.duplex = PrintSettings::Duplex::LongEdge;
        stored.colorMode = PrintSettings::ColorMode::BlackWhite;
        stored.copies = 4;              // per job, not stored
        stored.save();
        const PrintSettings loaded = PrintSettings::load();
        QCOMPARE(loaded.pageSize.id(), QPageSize::A5);
        QCOMPARE(loaded.orientation, QPageLayout::Landscape);
        QCOMPARE(loaded.marginInner, 25.0);
        QCOMPARE(loaded.marginOuter, 12.0);
        QCOMPARE(loaded.gutter, 7.0);
        QCOMPARE(loaded.gutterPosition, PrintSettings::GutterPosition::Top);
        QVERIFY(loaded.mirrorMargins);
        QCOMPARE(loaded.scalePercent, 85);
        QVERIFY(!loaded.header);
        QCOMPARE(loaded.duplex, PrintSettings::Duplex::LongEdge);
        QCOMPARE(loaded.colorMode, PrintSettings::ColorMode::BlackWhite);
        QCOMPARE(loaded.copies, 1);
        QSettings().remove("print");
    }

    void colorModes()
    {
        using Mode = PrintSettings::ColorMode;
        QCOMPARE(PrintSettings().colorMode, Mode::Color);
        const QColor green("#66CC99");
        QCOMPARE(PrintSettings::mapColor(green, Mode::Color), green);
        const QColor gray = PrintSettings::mapColor(green, Mode::Grayscale);
        QVERIFY(gray.red() == gray.green() && gray.green() == gray.blue());
        QCOMPARE(gray.red(), qGray(green.rgb()));
        QCOMPARE(PrintSettings::mapColor(green, Mode::BlackWhite), QColor(Qt::black));

        // Settings of earlier versions ("grayscale" = true) are taken over
        QSettings().remove("print");
        QSettings().setValue("print/grayscale", true);
        QCOMPARE(PrintSettings::load().colorMode, Mode::Grayscale);
        PrintSettings::load().save();
        QVERIFY(!QSettings().contains("print/grayscale"));
        QSettings().remove("print");
        QCOMPARE(PrintSettings::load().colorMode, Mode::Color);

        // Document colours
        QTextDocument document;
        document.setHtml("<p style='background-color:#FFFF00'><span style='color:#CC0000; "
                         "background-color:#00FF00'>red</span> plain</p>");
        auto colorOf = [](const QTextDocument &d){ return d.begin().begin().fragment().charFormat(); };
        std::unique_ptr<QTextDocument> copy(document.clone());
        DocumentPrinter::applyColorMode(copy.get(), Mode::Color);
        QCOMPARE(copy->toHtml(), document.toHtml());
        DocumentPrinter::applyColorMode(copy.get(), Mode::Grayscale);
        const QColor grayText = colorOf(*copy).foreground().color();
        QVERIFY(grayText.red() == grayText.green() && grayText.green() == grayText.blue());
        QCOMPARE(grayText.red(), qGray(QColor("#CC0000").rgb()));
        QVERIFY(colorOf(*copy).hasProperty(QTextFormat::BackgroundBrush));
        QCOMPARE(copy->toPlainText(), document.toPlainText());
        QVERIFY(!copy->isModified());

        copy.reset(document.clone());
        DocumentPrinter::applyColorMode(copy.get(), Mode::BlackWhite);
        QCOMPARE(colorOf(*copy).foreground().color(), QColor(Qt::black));
        QVERIFY(!colorOf(*copy).hasProperty(QTextFormat::BackgroundBrush));
        QVERIFY(!copy->begin().blockFormat().hasProperty(QTextFormat::BackgroundBrush));
        // The source document is never changed
        QCOMPARE(document.begin().begin().fragment().charFormat().foreground().color(), QColor("#CC0000"));
    }

    void printedPagesFollowColorMode()
    {
        // Rendered bible chapter: green verse numbers and headings
        RenderedBook rendered;
        auto book = renderedBook("bible:engt", "Gen", &rendered);
        auto countPixels = [](const QImage &image, int *colored, int *gray){
            *colored = *gray = 0;
            for(int y = 0; y < image.height(); y += 2){
                for(int x = 0; x < image.width(); x += 2){
                    const QColor c = image.pixelColor(x, y);
                    const int spread = qMax(qMax(c.red(), c.green()), c.blue())
                                       - qMin(qMin(c.red(), c.green()), c.blue());
                    if(spread > 24)
                        ++*colored;
                    else if(c.lightness() > 40 && c.lightness() < 215)
                        ++*gray;
                }
            }
        };
        PrintSettings s;
        int colored = 0, gray = 0;

        DocumentPrinter color(book.get(), s, "Genesis", "Synthetic.");
        countPixels(renderPage(color, 1), &colored, &gray);
        QVERIFY2(colored > 20, qPrintable(QString::number(colored)));

        s.colorMode = PrintSettings::ColorMode::Grayscale;
        DocumentPrinter grayscale(book.get(), s, "Genesis", "Synthetic.");
        int grayColored = 0, grayTones = 0;
        countPixels(renderPage(grayscale, 1), &grayColored, &grayTones);
        QCOMPARE(grayColored, 0);
        QVERIFY(grayTones > 0);

        s.colorMode = PrintSettings::ColorMode::BlackWhite;
        DocumentPrinter blackWhite(book.get(), s, "Genesis", "Synthetic.");
        // Without anti-aliasing every pixel is black or white
        QImage image(QSize(794, 1123), QImage::Format_RGB32);
        image.setDotsPerMeterX(3780);
        image.setDotsPerMeterY(3780);
        image.fill(Qt::white);
        {
            QPainter painter(&image);
            painter.setRenderHint(QPainter::TextAntialiasing, false);
            painter.setRenderHint(QPainter::Antialiasing, false);
            QFont font = painter.font();
            font.setStyleStrategy(QFont::NoAntialias);
            painter.setFont(font);
            blackWhite.paintPage(&painter, &image, 1);
        }
        int bwColored = 0, bwTones = 0;
        countPixels(image, &bwColored, &bwTones);
        QCOMPARE(bwColored, 0);
        // Verse numbers and footer are black: the darkest pixels are black
        int black = 0;
        for(int y = 0; y < image.height(); ++y)
            for(int x = 0; x < image.width(); ++x)
                if(qGray(image.pixel(x, y)) < 30)
                    ++black;
        QVERIFY(black > 100);
    }

    void exportsFollowColorMode()
    {
        RenderedBook rendered;
        auto book = renderedBook("bible:engt", "Gen", &rendered);
        DocumentExporter::Content content;
        content.document = book.get();
        content.title = "Genesis";
        content.bibliography = "Synthetic.";

        content.settings.colorMode = PrintSettings::ColorMode::Color;
        QVERIFY(DocumentExporter::exportTo(content, out("color.rtf"), DocumentExporter::Format::Rtf));
        QVERIFY(readFile(out("color.rtf")).contains("\\red102\\green204\\blue153"));   // #66CC99

        content.settings.colorMode = PrintSettings::ColorMode::BlackWhite;
        QVERIFY(DocumentExporter::exportTo(content, out("bw.rtf"), DocumentExporter::Format::Rtf));
        const QByteArray rtf = readFile(out("bw.rtf"));
        const QByteArray table = rtf.mid(rtf.indexOf("{\\colortbl"), rtf.indexOf('}', rtf.indexOf("{\\colortbl"))
                                                                    - rtf.indexOf("{\\colortbl"));
        QVERIFY2(!table.isEmpty(), rtf.left(300).constData());
        QVERIFY2(!QString::fromLatin1(table).contains(QRegularExpression("\\\\red[1-9]")), table.constData());
        QVERIFY(!QString::fromLatin1(table).contains(QRegularExpression("\\\\(green|blue)[1-9]")));

        content.settings.colorMode = PrintSettings::ColorMode::Grayscale;
        QVERIFY(DocumentExporter::exportTo(content, out("gray.html"), DocumentExporter::Format::Html));
        const QString html = QString::fromUtf8(readFile(out("gray.html")));
        QVERIFY(!html.contains("#66cc99", Qt::CaseInsensitive));
        const int g = qGray(QColor("#66CC99").rgb());
        QVERIFY(html.contains(QColor(g, g, g).name(), Qt::CaseInsensitive));

        if(toolAvailable("unzip")){
            content.settings.colorMode = PrintSettings::ColorMode::BlackWhite;
            QVERIFY(DocumentExporter::exportTo(content, out("bw.docx"), DocumentExporter::Format::Docx));
            const QString xml = unzipEntry(out("bw.docx"), "word/document.xml")
                                + unzipEntry(out("bw.docx"), "word/footer1.xml");
            const QRegularExpression colors("w:color w:val=\"([0-9A-F]{6})\"");
            auto it = colors.globalMatch(xml);
            int count = 0;
            while(it.hasNext()){
                QCOMPARE(it.next().captured(1), QString("000000"));
                ++count;
            }
            QVERIFY(count > 0);
        }

        // Clipboard as well
        std::unique_ptr<QMimeData> mime(DocumentExporter::mimeData(content));
        QVERIFY(!mime->html().contains("#66cc99", Qt::CaseInsensitive));
        QVERIFY(content.document->toHtml().contains("#66cc99", Qt::CaseInsensitive));   // source unchanged
    }

    // ---------------------------------------------------------- passages

    void passageRanges()
    {
        RenderedBook rendered;
        auto book = renderedBook("bible:engt", "Gen", &rendered);
        const auto src = source(rendered, "Genesis");
        BiblePassage::Options options;
        options.title = false;

        BiblePassage::Range range;
        range.kind = Kind::Chapters;
        range.chapterFrom = range.chapterTo = 2;
        auto chapter = BiblePassage::extract(book.get(), src, range, options);
        QVERIFY(chapter);
        QVERIFY(chapter->toPlainText().contains("four delta"));
        QVERIFY(chapter->toPlainText().contains("five epsilon"));
        QVERIFY(!chapter->toPlainText().contains("three gamma"));
        QCOMPARE(BiblePassage::reference(book.get(), src, range), QString("Genesis 2"));

        range.chapterFrom = 1;
        QCOMPARE(BiblePassage::reference(book.get(), src, range), QString::fromUtf8("Genesis 1\u20132"));
        QVERIFY(BiblePassage::extract(book.get(), src, range, options)->toPlainText().contains("one"));

        range.kind = Kind::Verses;
        range.chapter = 1;
        range.verseFrom = 2;
        range.verseTo = 3;
        auto verses = BiblePassage::extract(book.get(), src, range, options);
        QVERIFY(verses->toPlainText().contains("two beta"));
        QVERIFY(verses->toPlainText().contains("three gamma"));
        QVERIFY(!verses->toPlainText().contains("one"));
        QVERIFY(!verses->toPlainText().contains("four delta"));    // next chapter not included
        QCOMPARE(BiblePassage::reference(book.get(), src, range), QString::fromUtf8("Genesis 1:2\u20133"));

        range.kind = Kind::Book;
        const QString all = BiblePassage::extract(book.get(), src, range, options)->toPlainText();
        QVERIFY(all.contains("one") && all.contains("five epsilon"));

        // Errors
        range.kind = Kind::Chapters;
        range.chapterFrom = range.chapterTo = 9;
        QString error;
        QVERIFY(!BiblePassage::extract(book.get(), src, range, options, &error));
        QVERIFY(error.contains("9"));
        range.kind = Kind::Verses;
        range.chapter = 1;
        range.verseFrom = 1;
        range.verseTo = 7;
        QVERIFY(!BiblePassage::extract(book.get(), src, range, options, &error));
    }

    void selectionIsWidenedToWholeVerses()
    {
        RenderedBook rendered;
        auto book = renderedBook("bible:engt", "Gen", &rendered);
        const auto src = source(rendered, "Genesis");
        const QString text = book->toPlainText();
        BiblePassage::Range range;
        range.kind = Kind::Selection;
        // From inside verse 1:2 ("beta") to inside 1:3 ("gam")
        range.selectionStart = text.indexOf("beta");
        range.selectionEnd = text.indexOf("gamma") + 3;
        BiblePassage::Options options;
        options.title = false;
        const QString passage = BiblePassage::extract(book.get(), src, range, options)->toPlainText();
        QVERIFY(passage.contains("two beta"));
        QVERIFY(passage.contains("three gamma."));
        QVERIFY(!passage.contains("one"));
        QCOMPARE(BiblePassage::reference(book.get(), src, range), QString::fromUtf8("Genesis 1:2\u20133"));

        // Across a chapter boundary
        range.selectionEnd = text.indexOf("delta");
        QCOMPARE(BiblePassage::reference(book.get(), src, range), QString::fromUtf8("Genesis 1:2\u20132:1"));

        range.selectionEnd = range.selectionStart;
        QVERIFY(!BiblePassage::extract(book.get(), src, range, options));
    }

    void passageOptionsAndDirection()
    {
        RenderedBook rendered;
        auto book = renderedBook("tanach:wlc", "Genesis.xml", &rendered);
        auto src = source(rendered, "Genesis");
        QVERIFY(src.rightToLeft);
        BiblePassage::Range range;
        range.kind = Kind::Chapters;
        range.chapterFrom = range.chapterTo = 2;

        BiblePassage::Options options;
        auto full = BiblePassage::extract(book.get(), src, range, options);
        QCOMPARE(full->begin().text(), QString("Genesis 2 (TEST)"));            // title line
        QCOMPARE(full->begin().blockFormat().layoutDirection(), Qt::LeftToRight);
        QCOMPARE(full->lastBlock().blockFormat().layoutDirection(), Qt::RightToLeft);
        QVERIFY(full->toPlainText().contains(hebrew));
        QVERIFY(full->toPlainText().contains("1 " + hebrew));

        options.verseNumbers = false;
        options.chapterHeadings = false;
        options.title = false;
        auto bare = BiblePassage::extract(book.get(), src, range, options);
        const QString text = bare->toPlainText();
        QVERIFY(text.startsWith(hebrew));                 // no heading "2", no verse number
        QVERIFY(!text.contains(QRegularExpression("\\d")));
    }

    void bibliographyFromMetadata()
    {
        QCOMPARE(xmlReader::bibliography(res("tanach:wlc").path, xmlReader::Format::TanachXml),
                 QString("Synthetic Codex."));
        QCOMPARE(xmlReader::bibliography(res("sblgnt:sblgnt").path, xmlReader::Format::SblgntXml),
                 QString("Synthetic Greek Text."));
        QCOMPARE(xmlReader::bibliography(res("bible:engt").path, xmlReader::Format::SimpleBibleXml),
                 QString("English Test Bible (ENGT)."));
        QVERIFY(xmlReader::bibliography(outDir.filePath("missing.xml"), xmlReader::Format::SimpleBibleXml).isEmpty());
    }

    // ---------------------------------------------------------- printing

    void paginationPageRangeAndPdf()
    {
        auto document = longDocument();
        PrintSettings s;
        DocumentPrinter printer(document.get(), s, "Long", "Source of the text.");
        const QString pdf = out("long.pdf");
        QVERIFY(DocumentPrinter::exportPdf(document.get(), s, "Long", "Source of the text.", pdf));
        const int pages = pdfPageCount(pdf);
        QVERIFY2(pages >= 3, qPrintable(QString::number(pages)));
        QVERIFY(readFile(pdf).startsWith("%PDF"));

        // Larger text and margins give more pages
        PrintSettings larger = s;
        larger.scalePercent = 150;
        larger.marginTop = larger.marginBottom = 40;
        QVERIFY(DocumentPrinter::exportPdf(document.get(), larger, "Long", QString(), out("larger.pdf")));
        QVERIFY(pdfPageCount(out("larger.pdf")) > pages);

        // Page range (printers only; a PDF file always contains all pages)
        PrintSettings range = s;
        range.fromPage = 2;
        range.toPage = 3;
        QPdfWriter writer(out("range.pdf"));
        writer.setResolution(1200);
        DocumentPrinter rangePrinter(document.get(), range, "Long");
        QVERIFY(rangePrinter.print(&writer));
        QCOMPARE(pdfPageCount(out("range.pdf")), 2);

        range.fromPage = range.toPage = 999;
        QPdfWriter empty(out("empty.pdf"));
        QString error;
        QVERIFY(!DocumentPrinter(document.get(), range).print(&empty, &error));
        QVERIFY(!error.isEmpty());
    }

    void mirroredMarginsAndGutterOnPaper()
    {
        auto document = longDocument();
        PrintSettings s;
        s.marginInner = 30;
        s.marginOuter = 10;
        s.gutter = 10;
        s.mirrorMargins = true;
        s.header = false;
        s.pageNumbers = false;
        DocumentPrinter printer(document.get(), s);
        const double mm = 96 / 25.4;
        const int right = leftInk(renderPage(printer, 1));
        const int left = leftInk(renderPage(printer, 2));
        QVERIFY2(qAbs(right - 40 * mm) < 6, qPrintable(QString::number(right)));
        QVERIFY2(qAbs(left - 10 * mm) < 6, qPrintable(QString::number(left)));
    }

    void printedTextIsBlackInDarkMode()
    {
        ThemeManager theme;
        theme.setTheme(ThemeManager::Dark);
        QVERIFY(qApp->palette().color(QPalette::Text).lightness() > 128);
        auto document = longDocument();
        PrintSettings s;
        s.header = s.pageNumbers = false;
        DocumentPrinter printer(document.get(), s);
        const QImage page = renderPage(printer, 1);
        int darkest = 255;
        for(int y = 0; y < page.height(); y += 2)
            for(int x = 0; x < page.width(); x += 2)
                darkest = qMin(darkest, qGray(page.pixel(x, y)));
        QVERIFY2(darkest < 60, qPrintable(QString::number(darkest)));
        theme.setTheme(ThemeManager::System);
    }

    void footerShowsBibliography()
    {
        QTextDocument document;
        document.setPlainText("Body");
        PrintSettings s;
        s.header = false;
        s.pageNumbers = false;
        DocumentPrinter without(&document, s);
        DocumentPrinter with(&document, s, QString(), "Biblia Hebraica Stuttgartensia. Stuttgart 1997.");
        const QImage a = renderPage(without, 1);
        const QImage b = renderPage(with, 1);
        // Ink below the text area (bottom margin) only with a bibliography
        const int footerTop = int((297 - 20 + 3) * 96 / 25.4);
        auto inkBelow = [footerTop](const QImage &image){
            for(int y = footerTop; y < image.height(); ++y)
                for(int x = 0; x < image.width(); ++x)
                    if(qGray(image.pixel(x, y)) < 200)
                        return true;
            return false;
        };
        QVERIFY(!inkBelow(a));
        QVERIFY(inkBelow(b));
    }

    // ----------------------------------------------------------- exports

    void exportFormats()
    {
        RenderedBook rendered;
        auto book = renderedBook("tanach:wlc", "Genesis.xml", &rendered);
        BiblePassage::Range range;
        range.kind = Kind::Book;
        auto document = BiblePassage::extract(book.get(), source(rendered, "Genesis"), range, {});
        DocumentExporter::Content content;
        content.document = document.get();
        content.title = "Genesis (TEST)";
        content.bibliography = "Synthetic Codex.";
        content.settings.mirrorMargins = true;
        content.settings.gutter = 12;
        content.settings.marginInner = 25;

        for(DocumentExporter::Format format : DocumentExporter::formats()){
            const QString file = out("genesis." + DocumentExporter::suffix(format));
            QString error;
            QVERIFY2(DocumentExporter::exportTo(content, file, format, &error), qPrintable(error));
            QVERIFY2(QFileInfo(file).size() > 20, qPrintable(file));
        }

        const QString text = QString::fromUtf8(readFile(out("genesis.txt")));
        QVERIFY(text.contains(hebrew));
        QVERIFY(text.trimmed().endsWith("Synthetic Codex."));

        const QString html = QString::fromUtf8(readFile(out("genesis.html")));
        QVERIFY(html.contains(hebrew));
        QVERIFY(html.contains("Synthetic Codex."));
        QVERIFY(html.contains("dir=\"rtl\"") || html.contains("dir='rtl'"));

        const QByteArray rtf = readFile(out("genesis.rtf"));
        QVERIFY(rtf.startsWith("{\\rtf1"));
        QVERIFY(rtf.contains("\\rtlpar"));
        QVERIFY(rtf.contains("\\u1497?"));               // yod
        QVERIFY(rtf.contains("\\margmirror"));
        QVERIFY(rtf.contains("\\gutter680"));            // 12 mm
        QVERIFY(rtf.contains("\\margl1417"));            // 25 mm
        QVERIFY(rtf.contains("{\\footer"));
        QVERIFY(rtf.contains("Synthetic Codex."));
        QVERIFY(rtf.contains("PAGE"));

        QVERIFY(readFile(out("genesis.pdf")).startsWith("%PDF"));
        QVERIFY(readFile(out("genesis.odt")).startsWith("PK"));
        QVERIFY(readFile(out("genesis.docx")).startsWith("PK"));
    }

    void docxPackage()
    {
        if(!toolAvailable("unzip"))
            QSKIP("unzip is not available");
        const QString file = out("genesis.docx");
        QVERIFY(QFileInfo::exists(file));
        QProcess test;
        test.start("unzip", {"-t", file});
        QVERIFY(test.waitForFinished(10000));
        QCOMPARE(test.exitCode(), 0);

        const QString document = unzipEntry(file, "word/document.xml");
        QVERIFY(document.contains("<w:bidi/>"));
        QVERIFY(document.contains("<w:rtl/>"));
        QVERIFY(document.contains(hebrew));
        QVERIFY(document.contains("w:gutter=\"680\""));
        QVERIFY(document.contains("w:left=\"1417\""));
        QVERIFY(document.contains("footerReference"));
        QVERIFY(unzipEntry(file, "word/settings.xml").contains("<w:mirrorMargins/>"));
        const QString footer = unzipEntry(file, "word/footer1.xml");
        QVERIFY(footer.contains("Synthetic Codex."));
        QVERIFY(footer.contains("PAGE"));
        // unzip treats [] as a wildcard pattern
        QVERIFY(unzipEntry(file, "\\[Content_Types].xml").contains("wordprocessingml.document.main+xml"));
    }

    void docxFollowsTheSchema()
    {
        // Word refuses files ("may be damaged") that only lenient readers accept:
        // unknown core properties, Strict-only attributes, wrong element order.
        if(!toolAvailable("unzip"))
            QSKIP("unzip is not available");
        QTextDocument document;
        document.setHtml("<p style='margin-left:20px; text-indent:10px'>Indented <b>bold</b></p>"
                         "<p dir='rtl'>" + hebrew + "</p>");
        QFont privateFont(".AppleSystemUIFont");
        document.setDefaultFont(privateFont);
        DocumentExporter::Content content;
        content.document = &document;
        content.title = "Genesis 1:1\u20137 (KJV)";
        content.bibliography = "King James Bible (KJV).";
        content.settings.mirrorMargins = true;
        content.settings.gutterPosition = PrintSettings::GutterPosition::Top;
        const QString file = out("schema.docx");
        QVERIFY(DocumentExporter::exportTo(content, file, DocumentExporter::Format::Docx));

        const QStringList parts = {"[Content_Types].xml", "_rels/.rels", "word/document.xml",
                                   "word/_rels/document.xml.rels", "word/settings.xml",
                                   "word/footer1.xml", "word/header1.xml", "docProps/core.xml"};
        QHash<QString, QString> xml;
        for(const QString &part : parts){
            QString entry = part;
            entry.replace("[", "\\[");                        // unzip pattern syntax
            xml[part] = unzipEntry(file, entry);
            QVERIFY2(!xml[part].isEmpty(), qPrintable(part));
            QXmlStreamReader reader(xml[part]);
            while(!reader.atEnd())
                reader.readNext();
            QVERIFY2(!reader.hasError(), qPrintable(part + ": " + reader.errorString()));
        }

        // Core properties: only the elements of the OPC schema
        const QStringList allowedCore = {"category", "contentStatus", "created", "creator", "description",
                                         "identifier", "keywords", "language", "lastModifiedBy", "lastPrinted",
                                         "modified", "revision", "subject", "title", "version"};
        QXmlStreamReader core(xml["docProps/core.xml"]);
        int depth = 0;
        QStringList coreElements;
        while(!core.atEnd()){
            core.readNext();
            if(core.isStartElement() && ++depth == 2)
                coreElements << core.name().toString();
            else if(core.isEndElement())
                --depth;
        }
        for(const QString &name : coreElements)
            QVERIFY2(allowedCore.contains(name), qPrintable("core property " + name));
        QVERIFY(coreElements.contains("title") && coreElements.contains("description"));
        QVERIFY(xml["docProps/core.xml"].contains("King James Bible (KJV)."));

        // Transitional attributes and real font names only
        for(const QString &part : parts){
            QVERIFY2(!xml[part].contains("w:start="), qPrintable(part));
            QVERIFY2(!xml[part].contains("=\".AppleSystemUIFont\""), qPrintable(part));
        }
        QVERIFY(xml["word/document.xml"].contains("<w:ind w:left="));
        QVERIFY(xml["word/document.xml"].contains("w:ascii=\"Arial\""));

        // Child order of the elements Word validates strictly (ECMA-376 sequences)
        const QHash<QString, QStringList> sequences = {
            {"pPr", {"pStyle", "keepNext", "keepLines", "pageBreakBefore", "framePr", "widowControl", "numPr",
                     "suppressLineNumbers", "pBdr", "shd", "tabs", "suppressAutoHyphens", "kinsoku", "wordWrap",
                     "overflowPunct", "topLinePunct", "autoSpaceDE", "autoSpaceDN", "bidi", "adjustRightInd",
                     "snapToGrid", "spacing", "ind", "contextualSpacing", "mirrorIndents", "suppressOverlap",
                     "jc", "textDirection", "textAlignment", "textboxTightWrap", "outlineLvl", "divId",
                     "cnfStyle", "rPr", "sectPr", "pPrChange"}},
            {"rPr", {"rStyle", "rFonts", "b", "bCs", "i", "iCs", "caps", "smallCaps", "strike", "dstrike",
                     "outline", "shadow", "emboss", "imprint", "noProof", "snapToGrid", "vanish", "webHidden",
                     "color", "spacing", "w", "kern", "position", "sz", "szCs", "highlight", "u", "effect",
                     "bdr", "shd", "fitText", "vertAlign", "rtl", "cs", "em", "lang", "eastAsianLayout",
                     "specVanish", "oMath"}},
            {"sectPr", {"headerReference", "footerReference", "footnotePr", "endnotePr", "type", "pgSz",
                        "pgMar", "paperSrc", "pgBorders", "lnNumType", "pgNumType", "cols", "formProt",
                        "vAlign", "noEndnote", "titlePg", "textDirection", "bidi", "rtlGutter", "docGrid"}},
            {"settings", {"writeProtection", "view", "zoom", "removePersonalInformation",
                          "removeDateAndTime", "doNotDisplayPageBoundaries", "displayBackgroundShape",
                          "printPostScriptOverText", "printFractionalCharacterWidth", "printFormsData",
                          "embedTrueTypeFonts", "embedSystemFonts", "saveSubsetFonts", "saveFormsData",
                          "mirrorMargins", "alignBordersAndEdges", "bordersDoNotSurroundHeader",
                          "bordersDoNotSurroundFooter", "gutterAtTop", "hideSpellingErrors",
                          "hideGrammaticalErrors", "activeWritingStyle", "proofState", "formsDesign",
                          "attachedTemplate", "linkStyles", "stylePaneFormatFilter", "stylePaneSortMethod",
                          "documentType", "mailMerge", "revisionView", "trackRevisions", "doNotTrackMoves",
                          "doNotTrackFormatting", "documentProtection", "autoFormatOverride",
                          "styleLockTheme", "styleLockQFSet", "defaultTabStop", "compat"}},
        };
        int checked = 0;
        for(const QString &part : {"word/document.xml", "word/footer1.xml", "word/header1.xml",
                                   "word/settings.xml"}){
            QXmlStreamReader reader(xml[part]);
            QList<QPair<QString, int>> stack;          // container name, index of last child
            while(!reader.atEnd()){
                reader.readNext();
                if(reader.isStartElement()){
                    const QString name = reader.name().toString();
                    if(!stack.isEmpty() && sequences.contains(stack.last().first)){
                        const int index = sequences[stack.last().first].indexOf(name);
                        QVERIFY2(index >= 0, qPrintable(part + ": unknown " + name + " in " + stack.last().first));
                        QVERIFY2(index >= stack.last().second,
                                 qPrintable(part + ": " + name + " out of order in " + stack.last().first));
                        stack.last().second = index;
                        ++checked;
                    }
                    stack.append({name, 0});
                } else if(reader.isEndElement()){
                    stack.removeLast();
                }
            }
        }
        QVERIFY(checked > 20);
    }

    void wordProcessorsReadTheFiles()
    {
        if(!toolAvailable("textutil"))
            QSKIP("textutil (macOS) is not available");
        for(const QString suffix : {"docx", "rtf", "odt"}){
            QProcess convert;
            convert.start("textutil", {"-convert", "txt", "-stdout", out("genesis." + suffix)});
            QVERIFY(convert.waitForFinished(20000));
            const QString text = QString::fromUtf8(convert.readAllStandardOutput());
            QVERIFY2(text.contains("Genesis (TEST)") || text.contains("Genesis"), qPrintable(suffix));
            QVERIFY2(text.contains(hebrew), qPrintable(suffix + ": " + text.left(200)));
        }
    }

    void exportRefusesProtectedResources()
    {
        QTextDocument document;
        document.setPlainText("x");
        DocumentExporter::Content content;
        content.document = &document;
        const QString resource = QDir(libraryDir.path()).filePath("bibles/eng.html");
        QString error;
        QVERIFY(!DocumentExporter::exportTo(content, resource, DocumentExporter::Format::Html, &error));
        QVERIFY(!QFileInfo::exists(resource));
        QVERIFY(!error.isEmpty());
    }

    void formatLookup()
    {
        DocumentExporter::Format format;
        QVERIFY(DocumentExporter::formatForPath("a.DOCX", &format));
        QCOMPARE(format, DocumentExporter::Format::Docx);
        QVERIFY(DocumentExporter::formatForPath("a.htm", &format));
        QCOMPARE(format, DocumentExporter::Format::Html);
        QVERIFY(!DocumentExporter::formatForPath("a.doc", &format));
        QVERIFY(DocumentExporter::formatForFilter(DocumentExporter::filter(DocumentExporter::Format::Rtf), &format));
        QCOMPARE(format, DocumentExporter::Format::Rtf);
        QCOMPARE(DocumentExporter::filters().count(";;"), 5);
    }

    void clipboardData()
    {
        QTextDocument document;
        document.setHtml("<p><b>Bold</b> " + hebrew + "</p>");
        DocumentExporter::Content content;
        content.document = &document;
        content.bibliography = "Synthetic Codex.";
        std::unique_ptr<QMimeData> mime(DocumentExporter::mimeData(content));
        QVERIFY(mime->hasHtml() && mime->hasText());
        QVERIFY(mime->html().contains("font-weight:700"));
        QVERIFY(mime->text().contains(hebrew));
        QVERIFY(mime->text().contains("Synthetic Codex."));
    }

    void zipIsReadable()
    {
        const QByteArray archive = DocumentExporter::zip({{"a.txt", "alpha"}, {"dir/b.txt", QByteArray(1000, 'b')}});
        QVERIFY(archive.startsWith("PK\x03\x04"));
        QVERIFY(archive.contains("PK\x05\x06"));
        if(!toolAvailable("unzip"))
            return;
        QFile file(out("test.zip"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(archive);
        file.close();
        QCOMPARE(unzipEntry(out("test.zip"), "a.txt"), QString("alpha"));
        QCOMPARE(unzipEntry(out("test.zip"), "dir/b.txt").size(), 1000);
    }

    void wordBridgeCommand()
    {
        // Only the command is checked; Word is never started by the tests.
        const QStringList args = WordBridge::arguments("/tmp/Emmeth/x y.docx");
#if defined(Q_OS_MACOS)
        QCOMPARE(WordBridge::program(), QString("/usr/bin/osascript"));
        QVERIFY(args.join('\n').contains("insert file at (text object of selection) file name docPath"));
        QVERIFY(args.join('\n').contains("open (POSIX file docPath)"));
        QCOMPARE(args.last(), QString("/tmp/Emmeth/x y.docx"));
#elif defined(Q_OS_WIN)
        QVERIFY(args.join(' ').contains("InsertFile"));
#endif
        const QString exchange = WordBridge::exchangeDirectory();
        QVERIFY(QFileInfo(exchange).isDir());
        QVERIFY(QFileInfo(exchange).isWritable());
    }

    // ------------------------------------------------------------ dialog

    void dialogPreselectsCurrentPassage()
    {
        BibleWindow window;
        QVERIFY(window.openResource(res("bible:engt")));
        QVERIFY(window.goTo("Gen", 2, 2));
        PrintDialog dialog(&window);

        QVERIFY(dialog.isBible());
        QCOMPARE(dialog.findChild<QComboBox *>("bookCombo")->currentData().toString(), QString("Gen"));
        QVERIFY(dialog.findChild<QRadioButton *>("rangeChapters")->isChecked());
        QCOMPARE(dialog.findChild<QComboBox *>("chapterFrom")->currentText(), QString("2"));
        QCOMPARE(dialog.findChild<QComboBox *>("chapterTo")->currentText(), QString("2"));
        QCOMPARE(dialog.findChild<QComboBox *>("verseChapter")->currentText(), QString("2"));
        QCOMPARE(dialog.findChild<QSpinBox *>("verseFrom")->value(), 2);
        QCOMPARE(dialog.findChild<QSpinBox *>("verseFrom")->maximum(), 2);     // Gen 2 has 2 verses
        QVERIFY(!dialog.findChild<QRadioButton *>("rangeSelection")->isEnabled());
        QCOMPARE(dialog.title(), QString("Genesis 2 (ENGT)"));
        QCOMPARE(dialog.bibliography(), QString("English Test Bible (ENGT)."));

        auto document = dialog.buildDocument();
        QVERIFY(document);
        QVERIFY(document->toPlainText().contains("four delta"));
        QVERIFY(!document->toPlainText().contains("one"));
        QVERIFY(dialog.pageCount() >= 1);
        QVERIFY(dialog.findChild<QPrintPreviewWidget *>("preview"));

        // Every action and setting is offered
        for(const char *name : {"printButton", "saveButton", "clipboardButton", "wordButton", "closeButton"})
            QVERIFY2(dialog.findChild<QPushButton *>(name), name);
        for(const char *name : {"marginTop", "marginBottom", "marginInner", "marginOuter", "gutter"})
            QVERIFY2(dialog.findChild<QDoubleSpinBox *>(name), name);
        for(const char *name : {"paperSize", "printerCombo", "duplex", "colorMode", "gutterPosition"})
            QVERIFY2(dialog.findChild<QComboBox *>(name), name);
        auto *colorMode = dialog.findChild<QComboBox *>("colorMode");
        QCOMPARE(colorMode->count(), 3);
        QCOMPARE(colorMode->currentData().toInt(), int(PrintSettings::ColorMode::Color));
        colorMode->setCurrentIndex(colorMode->findData(int(PrintSettings::ColorMode::BlackWhite)));
        QCOMPARE(dialog.settings().colorMode, PrintSettings::ColorMode::BlackWhite);
        colorMode->setCurrentIndex(colorMode->findData(int(PrintSettings::ColorMode::Grayscale)));
        QCOMPARE(dialog.settings().colorMode, PrintSettings::ColorMode::Grayscale);
    }

    void dialogRangesAndOtherBooks()
    {
        BibleWindow window;
        QVERIFY(window.openResource(res("bible:engt")));
        PrintDialog dialog(&window);
        auto *book = dialog.findChild<QComboBox *>("bookCombo");
        book->setCurrentIndex(book->findData("Exod"));
        dialog.findChild<QRadioButton *>("rangeBook")->setChecked(true);
        auto document = dialog.buildDocument();
        QVERIFY(document->toPlainText().contains("six zeta"));
        QCOMPARE(dialog.title(), QString("Exodus (ENGT)"));

        book->setCurrentIndex(book->findData("Gen"));
        dialog.findChild<QRadioButton *>("rangeVerses")->setChecked(true);
        dialog.findChild<QComboBox *>("verseChapter")->setCurrentIndex(0);
        dialog.findChild<QSpinBox *>("verseFrom")->setValue(2);
        dialog.findChild<QSpinBox *>("verseTo")->setValue(3);
        dialog.findChild<QCheckBox *>("optVerseNumbers")->setChecked(false);
        document = dialog.buildDocument();
        QCOMPARE(dialog.title(), QString::fromUtf8("Genesis 1:2\u20133 (ENGT)"));
        QVERIFY(document->toPlainText().contains("two beta"));
        QVERIFY(!document->toPlainText().contains("2 And"));     // no verse numbers
        QVERIFY(!document->toPlainText().contains("3 And"));

        // Verse "to" never smaller than "from"
        dialog.findChild<QSpinBox *>("verseTo")->setValue(1);
        QCOMPARE(dialog.findChild<QSpinBox *>("verseFrom")->value(), 1);
    }

    void dialogSelectionAndBibliographyOverride()
    {
        BibleWindow window;
        QVERIFY(window.openResource(res("bible:engt")));
        QTextCursor cursor = window.textView()->document()->find("beta");
        cursor.setPosition(window.textView()->toPlainText().indexOf("gamma") + 2, QTextCursor::KeepAnchor);
        window.textView()->setTextCursor(cursor);

        {
            PrintDialog dialog(&window);
            QVERIFY(dialog.findChild<QRadioButton *>("rangeSelection")->isChecked());
            QCOMPARE(dialog.title(), QString::fromUtf8("Genesis 1:2\u20133 (ENGT)"));
            dialog.findChild<QLineEdit *>("bibliographyEdit")->setText("My own citation.");
            QCOMPARE(dialog.bibliography(), QString("My own citation."));
            dialog.findChild<QCheckBox *>("optBibliography")->setChecked(false);
            QVERIFY(dialog.bibliography().isEmpty());
            dialog.findChild<QCheckBox *>("optBibliography")->setChecked(true);
            dialog.reject();        // stores the settings
        }
        {
            PrintDialog dialog(&window);
            QCOMPARE(dialog.bibliography(), QString("My own citation."));   // remembered per resource
            dialog.findChild<QPushButton *>("bibliographyDefault")->click();
            QCOMPARE(dialog.bibliography(), dialog.defaultBibliography());
            dialog.reject();
        }
        QVERIFY(!QSettings().contains("print/bibliography/bible:engt"));
    }

    void dialogSettingsAndSaving()
    {
        BibleWindow window;
        QVERIFY(window.openResource(res("tanach:wlc")));
        {
            PrintDialog dialog(&window);
            dialog.findChild<QDoubleSpinBox *>("marginInner")->setValue(27);
            dialog.findChild<QDoubleSpinBox *>("gutter")->setValue(9);
            auto *duplex = dialog.findChild<QComboBox *>("duplex");
            duplex->setCurrentIndex(duplex->findData(int(PrintSettings::Duplex::LongEdge)));
            QVERIFY(dialog.findChild<QCheckBox *>("mirrorMargins")->isChecked());  // book printing
            auto *paper = dialog.findChild<QComboBox *>("paperSize");
            paper->setCurrentIndex(paper->findData(int(QPageSize::A5)));
            dialog.findChild<QRadioButton *>("landscape")->setChecked(true);

            const PrintSettings s = dialog.settings();
            QCOMPARE(s.marginInner, 27.0);
            QCOMPARE(s.gutter, 9.0);
            QCOMPARE(s.pageSize.id(), QPageSize::A5);
            QCOMPARE(s.orientation, QPageLayout::Landscape);
            QVERIFY(s.mirrorMargins);

            for(const QString suffix : {"pdf", "docx", "rtf", "html", "txt", "odt"}){
                const QString file = out("dialog." + suffix);
                QVERIFY2(dialog.saveAs(file), qPrintable(dialog.statusText()));
                QVERIFY(QFileInfo(file).size() > 0);
            }
            QVERIFY(!dialog.saveAs(out("dialog.xyz")));
            QVERIFY(!dialog.saveAs(QDir(libraryDir.path()).filePath("bibles/x.txt")));  // protected
            QVERIFY(dialog.statusText().contains("not overwritten"));

            QVERIFY(dialog.copyToClipboard());
            // Genesis 1 is preselected (window position)
            QVERIFY(QApplication::clipboard()->mimeData()->text().contains(QString::fromUtf8("\u05d0\u05d1\u05d2")));
            dialog.reject();
        }
        // Settings are remembered
        PrintDialog again(&window);
        QCOMPARE(again.settings().marginInner, 27.0);
        QCOMPARE(again.settings().pageSize.id(), QPageSize::A5);
        QCOMPARE(again.settings().duplex, PrintSettings::Duplex::LongEdge);
        again.reject();
        QSettings().remove("print");
    }

    void invalidMarginsDisableOutput()
    {
        BibleWindow window;
        QVERIFY(window.openResource(res("bible:engt")));
        PrintDialog dialog(&window);
        dialog.findChild<QDoubleSpinBox *>("marginInner")->setValue(80);
        dialog.findChild<QDoubleSpinBox *>("marginOuter")->setValue(80);
        dialog.findChild<QDoubleSpinBox *>("gutter")->setValue(50);
        dialog.updatePreview();
        QVERIFY(!dialog.findChild<QPushButton *>("saveButton")->isEnabled());
        QVERIFY(!dialog.findChild<QPushButton *>("printButton")->isEnabled());
        QVERIFY(dialog.statusText().contains("margins"));
        dialog.reject();
        QSettings().remove("print");
    }

    void notesDialog()
    {
        QTextDocument document;
        document.setHtml("<p>First <b>note</b></p><p>Second paragraph</p>");
        PrintDialog whole(&document, "notes.html", -1, -1);
        QVERIFY(!whole.isBible());
        QVERIFY(whole.findChild<QRadioButton *>("rangeDocument")->isChecked());
        QVERIFY(!whole.findChild<QRadioButton *>("rangeSelection")->isEnabled());
        QCOMPARE(whole.buildDocument()->toPlainText(), QString("First note\nSecond paragraph"));
        QVERIFY(whole.bibliography().isEmpty());
        whole.findChild<QCheckBox *>("optTitle")->setChecked(true);
        QVERIFY(whole.buildDocument()->toPlainText().startsWith("notes.html\nFirst"));
        whole.reject();

        const int start = document.toPlainText().indexOf("Second");
        PrintDialog selection(&document, "notes.html", start, start + 6);
        QVERIFY(selection.findChild<QRadioButton *>("rangeSelection")->isChecked());
        QCOMPARE(selection.buildDocument()->toPlainText(), QString("Second"));
        QVERIFY(selection.saveAs(out("note.docx")));
        selection.reject();
        QSettings().remove("print");
    }

    void printActionOpensDialogForActiveWindow()
    {
        ThemeManager theme;
        MainWindow main;
        main.show();
        QVERIFY(QTest::qWaitForWindowExposed(&main));
        BibleWindow *bible = main.openBible(res("bible:engt"));
        QVERIFY(bible);
        auto *mdi = main.findChild<QMdiArea *>();
        for(QMdiSubWindow *sub : mdi->subWindowList())
            if(sub->widget() == bible)
                mdi->setActiveSubWindow(sub);
        auto *action = main.findChild<QAction *>("actionPrint");
        QVERIFY(action);
        QVERIFY(!action->shortcut().isEmpty());
        action->trigger();
        auto *dialog = main.findChild<PrintDialog *>();
        QVERIFY(dialog);
        QVERIFY(dialog->isBible());
        dialog->reject();
        main.findChild<QMdiArea *>()->closeAllSubWindows();
    }
};

QTEST_MAIN(TestPrintExport)
#include "tst_printexport.moc"
