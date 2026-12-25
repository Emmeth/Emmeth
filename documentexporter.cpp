/*********************************
 *
 * documentexporter.cpp
 *
 **********************************/
#include "documentexporter.h"
#include "documentio.h"
#include "documentprinter.h"

#include <QBuffer>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QMimeData>
#include <QObject>
#include <QSaveFile>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentWriter>
#include <QTextList>

namespace DocumentExporter {

namespace {

// ------------------------------------------------------------- helpers

int twips(double mm)
{
    return qRound(mm * 1440.0 / 25.4);
}

/** HTML margins are pixels at 96 dpi: 1 px = 15 twips. */
int pixelTwips(qreal px)
{
    return qRound(px * 15.0);
}

bool isRightToLeftChar(char32_t c)
{
    return (c >= 0x0590 && c <= 0x08FF) || (c >= 0xFB1D && c <= 0xFDFF) || (c >= 0xFE70 && c <= 0xFEFF);
}

bool containsRightToLeft(const QString &text)
{
    for(const char32_t c : text.toUcs4())
        if(isRightToLeftChar(c))
            return true;
    return false;
}

/** Effective font of a fragment (explicit format on top of the default font). */
QFont effectiveFont(const QTextCharFormat &format, const QTextDocument *document)
{
    return format.font().resolve(document->defaultFont());
}

qreal pointSize(const QFont &font)
{
    if(font.pointSizeF() > 0)
        return font.pointSizeF();
    if(font.pixelSize() > 0)
        return font.pixelSize() * 0.75;
    return 12.0;
}

QString fontFamily(const QFont &font)
{
    QStringList families = font.families();
    families << font.family();
    // Names starting with "." are private system fonts (macOS
    // ".AppleSystemUIFont") that word processors do not know.
    for(const QString &family : families)
        if(!family.isEmpty() && !family.startsWith(QLatin1Char('.')))
            return family;
    return QStringLiteral("Arial");     // available in Word everywhere, covers Hebrew and Greek
}

bool hasColor(const QTextCharFormat &format)
{
    return format.hasProperty(QTextFormat::ForegroundBrush)
           && format.foreground().style() != Qt::NoBrush;
}

// ---------------------------------------------------------------- CRC32

quint32 crc32(const QByteArray &data)
{
    static quint32 table[256];
    static bool initialised = false;
    if(!initialised){
        for(quint32 i = 0; i < 256; ++i){
            quint32 c = i;
            for(int k = 0; k < 8; ++k)
                c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
        initialised = true;
    }
    quint32 crc = 0xFFFFFFFFu;
    for(const char byte : data)
        crc = table[(crc ^ quint8(byte)) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

void put16(QByteArray &out, quint16 value)
{
    out.append(char(value & 0xFF));
    out.append(char((value >> 8) & 0xFF));
}

void put32(QByteArray &out, quint32 value)
{
    put16(out, quint16(value & 0xFFFF));
    put16(out, quint16(value >> 16));
}

// ------------------------------------------------------------------ RTF

QByteArray rtfEscape(const QString &text)
{
    QByteArray out;
    for(int i = 0; i < text.size(); ++i){
        const QChar c = text.at(i);
        const ushort u = c.unicode();
        if(u == '\\' || u == '{' || u == '}'){
            out += '\\';
            out += char(u);
        } else if(u == '\t'){
            out += "\\tab ";
        } else if(u == 0x2028 || u == '\n'){
            out += "\\line ";
        } else if(u == 0x00A0){
            out += "\\~";
        } else if(u >= 0x20 && u < 0x80){
            out += char(u);
        } else if(u < 0x20){
            continue;
        } else {
            // \uN with a '?' fallback; UTF-16 surrogates are written separately.
            out += "\\u" + QByteArray::number(qint16(u)) + '?';
        }
    }
    return out;
}

class RtfTables
{
public:
    int font(const QString &family)
    {
        int index = m_fonts.indexOf(family);
        if(index < 0){
            m_fonts << family;
            index = m_fonts.size() - 1;
        }
        return index;
    }
    int color(const QColor &color)
    {
        const QRgb rgb = color.rgb() & 0xFFFFFF;
        int index = m_colors.indexOf(rgb);
        if(index < 0){
            m_colors << rgb;
            index = m_colors.size() - 1;
        }
        return index + 1;   // 0 = automatic colour
    }
    QByteArray header() const
    {
        QByteArray out = "{\\fonttbl";
        for(int i = 0; i < m_fonts.size(); ++i)
            out += "{\\f" + QByteArray::number(i) + "\\fnil\\fcharset0 " + rtfEscape(m_fonts.at(i)) + ";}";
        out += "}\n{\\colortbl;";
        for(const QRgb rgb : m_colors)
            out += "\\red" + QByteArray::number(qRed(rgb)) + "\\green" + QByteArray::number(qGreen(rgb))
                   + "\\blue" + QByteArray::number(qBlue(rgb)) + ';';
        out += "}\n";
        return out;
    }
private:
    QStringList m_fonts;
    QList<QRgb> m_colors;
};

QByteArray rtfParagraphStart(const QTextBlockFormat &format, bool rightToLeft)
{
    QByteArray out = "\\pard\\plain";
    out += rightToLeft ? "\\rtlpar" : "\\ltrpar";
    const Qt::Alignment alignment = format.alignment();
    if(alignment & Qt::AlignHCenter)
        out += "\\qc";
    else if(alignment & Qt::AlignJustify)
        out += "\\qj";
    else if(rightToLeft)
        out += (alignment & Qt::AlignLeft) && (alignment & Qt::AlignAbsolute) ? "\\ql" : "\\qr";
    else
        out += (alignment & Qt::AlignRight) ? "\\qr" : "\\ql";
    if(format.topMargin() > 0)
        out += "\\sb" + QByteArray::number(pixelTwips(format.topMargin()));
    if(format.bottomMargin() > 0)
        out += "\\sa" + QByteArray::number(pixelTwips(format.bottomMargin()));
    if(format.leftMargin() > 0)
        out += "\\li" + QByteArray::number(pixelTwips(format.leftMargin()));
    if(format.textIndent() != 0)
        out += "\\fi" + QByteArray::number(pixelTwips(format.textIndent()));
    return out + ' ';
}

QByteArray rtfRun(const QString &text, const QTextCharFormat &format, const QTextDocument *document,
                  RtfTables &tables)
{
    const QFont font = effectiveFont(format, document);
    const int f = tables.font(fontFamily(font));
    const int size = qRound(pointSize(font) * 2);
    const bool rtl = containsRightToLeft(text);
    QByteArray out = "{";
    if(rtl)
        out += "\\rtlch\\af" + QByteArray::number(f) + "\\afs" + QByteArray::number(size);
    else
        out += "\\ltrch";
    out += "\\f" + QByteArray::number(f) + "\\fs" + QByteArray::number(size);
    if(font.bold())
        out += rtl ? "\\ab\\b" : "\\b";
    if(font.italic())
        out += rtl ? "\\ai\\i" : "\\i";
    if(font.underline())
        out += "\\ul";
    if(font.strikeOut())
        out += "\\strike";
    if(hasColor(format))
        out += "\\cf" + QByteArray::number(tables.color(format.foreground().color()));
    out += ' ' + rtfEscape(text) + '}';
    return out;
}

// ----------------------------------------------------------------- DOCX

QString xmlEscape(const QString &text)
{
    QString out;
    out.reserve(text.size());
    for(const QChar c : text){
        const ushort u = c.unicode();
        if(u == '&') out += QLatin1String("&amp;");
        else if(u == '<') out += QLatin1String("&lt;");
        else if(u == '>') out += QLatin1String("&gt;");
        else if(u == '"') out += QLatin1String("&quot;");
        else if(u < 0x20 && u != '\t' && u != '\n') continue;     // not allowed in XML
        else out += c;
    }
    return out;
}

QString docxRunProperties(const QTextCharFormat &format, const QTextDocument *document, bool rtl,
                          qreal sizeOverride = 0)
{
    const QFont font = effectiveFont(format, document);
    const QString family = xmlEscape(fontFamily(font));
    const int size = qRound((sizeOverride > 0 ? sizeOverride : pointSize(font)) * 2);
    QString props = QStringLiteral("<w:rPr><w:rFonts w:ascii=\"%1\" w:hAnsi=\"%1\" w:cs=\"%1\"/>").arg(family);
    if(font.bold())
        props += QLatin1String("<w:b/><w:bCs/>");
    if(font.italic())
        props += QLatin1String("<w:i/><w:iCs/>");
    if(font.strikeOut())
        props += QLatin1String("<w:strike/>");
    if(hasColor(format))
        props += QStringLiteral("<w:color w:val=\"%1\"/>")
                     .arg(format.foreground().color().name().mid(1).toUpper());
    props += QStringLiteral("<w:sz w:val=\"%1\"/><w:szCs w:val=\"%1\"/>").arg(size);
    if(font.underline())
        props += QLatin1String("<w:u w:val=\"single\"/>");
    if(rtl)
        props += QLatin1String("<w:rtl/>");
    return props + QLatin1String("</w:rPr>");
}

QString docxRun(const QString &text, const QString &properties)
{
    QString out;
    QString pending;
    auto flush = [&]{
        if(!pending.isEmpty()){
            out += QStringLiteral("<w:r>%1<w:t xml:space=\"preserve\">%2</w:t></w:r>")
                       .arg(properties, xmlEscape(pending));
            pending.clear();
        }
    };
    for(const QChar c : text){
        if(c == QLatin1Char('\t')){
            flush();
            out += QStringLiteral("<w:r>%1<w:tab/></w:r>").arg(properties);
        } else if(c.unicode() == 0x2028 || c == QLatin1Char('\n')){
            flush();
            out += QStringLiteral("<w:r>%1<w:br/></w:r>").arg(properties);
        } else {
            pending += c;
        }
    }
    flush();
    return out;
}

QString docxParagraphProperties(const QTextBlockFormat &format, bool rightToLeft)
{
    QString props = QStringLiteral("<w:pPr>");
    if(rightToLeft)
        props += QLatin1String("<w:bidi/>");
    props += QStringLiteral("<w:spacing w:before=\"%1\" w:after=\"%2\"/>")
                 .arg(pixelTwips(qMax<qreal>(0, format.topMargin())))
                 .arg(pixelTwips(qMax<qreal>(0, format.bottomMargin())));
    if(format.leftMargin() > 0 || format.textIndent() != 0){
        // Transitional OOXML: "left" (Word reads it as the leading side in bidi paragraphs)
        props += QStringLiteral("<w:ind w:left=\"%1\" w:firstLine=\"%2\"/>")
                     .arg(pixelTwips(qMax<qreal>(0, format.leftMargin())))
                     .arg(pixelTwips(qMax<qreal>(0, format.textIndent())));
    }
    // In bidi paragraphs Word interprets "start"/"left" as the leading
    // (right) side: write the logical alignment.
    const Qt::Alignment alignment = format.alignment();
    if(alignment & Qt::AlignHCenter)
        props += QLatin1String("<w:jc w:val=\"center\"/>");
    else if(alignment & Qt::AlignJustify)
        props += QLatin1String("<w:jc w:val=\"both\"/>");
    else if(!rightToLeft && (alignment & Qt::AlignRight))
        props += QLatin1String("<w:jc w:val=\"right\"/>");
    return props + QLatin1String("</w:pPr>");
}

QString docxSimpleParagraph(const QString &content, const QString &alignment)
{
    return QStringLiteral("<w:p><w:pPr><w:jc w:val=\"%1\"/></w:pPr>%2</w:p>").arg(alignment, content);
}

const char *const kWordNamespaces =
    "xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\" "
    "xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\"";

bool blockIsRightToLeft(const QTextBlock &block)
{
    const Qt::LayoutDirection direction = block.blockFormat().layoutDirection();
    if(direction == Qt::RightToLeft)
        return true;
    if(direction == Qt::LeftToRight)
        return false;
    return block.textDirection() == Qt::RightToLeft;
}

} // namespace

// ============================================================ formats

QList<Format> formats()
{
    return {Format::Pdf, Format::Docx, Format::Odt, Format::Rtf, Format::Html, Format::PlainText};
}

QString suffix(Format format)
{
    switch(format){
    case Format::Pdf:       return QStringLiteral("pdf");
    case Format::Docx:      return QStringLiteral("docx");
    case Format::Odt:       return QStringLiteral("odt");
    case Format::Rtf:       return QStringLiteral("rtf");
    case Format::Html:      return QStringLiteral("html");
    case Format::PlainText: return QStringLiteral("txt");
    }
    return QString();
}

QString displayName(Format format)
{
    switch(format){
    case Format::Pdf:       return QObject::tr("PDF Document");
    case Format::Docx:      return QObject::tr("Word Document");
    case Format::Odt:       return QObject::tr("OpenDocument Text");
    case Format::Rtf:       return QObject::tr("Rich Text Format");
    case Format::Html:      return QObject::tr("HTML Document");
    case Format::PlainText: return QObject::tr("Plain Text (UTF-8)");
    }
    return QString();
}

QString filter(Format format)
{
    QString patterns = QStringLiteral("*.") + suffix(format);
    if(format == Format::Html)
        patterns += QLatin1String(" *.htm");
    return QStringLiteral("%1 (%2)").arg(displayName(format), patterns);
}

QString filters()
{
    QStringList list;
    for(Format format : formats())
        list << filter(format);
    return list.join(QStringLiteral(";;"));
}

bool formatForPath(const QString &path, Format *format)
{
    QString ext = QFileInfo(path).suffix().toLower();
    if(ext == QLatin1String("htm"))
        ext = QStringLiteral("html");
    if(ext == QLatin1String("text"))
        ext = QStringLiteral("txt");
    for(Format candidate : formats()){
        if(suffix(candidate) == ext){
            *format = candidate;
            return true;
        }
    }
    return false;
}

bool formatForFilter(const QString &filterText, Format *format)
{
    for(Format candidate : formats()){
        if(filter(candidate) == filterText){
            *format = candidate;
            return true;
        }
    }
    return false;
}

// ============================================================ content

std::unique_ptr<QTextDocument> withBibliography(const Content &content)
{
    std::unique_ptr<QTextDocument> document(content.document->clone());
    if(content.bibliography.isEmpty())
        return document;
    QTextCursor cursor(document.get());
    cursor.movePosition(QTextCursor::End);
    QTextBlockFormat block;
    block.setTopMargin(12);
    block.setLayoutDirection(Qt::LeftToRight);
    block.setAlignment(Qt::AlignLeft | Qt::AlignAbsolute);
    QTextCharFormat format;
    const qreal base = pointSize(document->defaultFont());
    format.setFontPointSize(qMax(7.0, base * 0.65));
    format.setFontItalic(false);
    format.setFontWeight(QFont::Normal);
    format.setForeground(PrintSettings::mapColor(QColor(0x55, 0x55, 0x55), content.settings.colorMode));
    cursor.insertBlock(block, format);
    cursor.insertText(content.bibliography, format);
    return document;
}

QString toPlainText(const Content &content)
{
    QString text = content.document->toPlainText();
    text.replace(QChar(0x2028), QLatin1Char('\n'));
    text.replace(QChar(QChar::Nbsp), QLatin1Char(' '));
    if(!content.bibliography.isEmpty())
        text += QStringLiteral("\n\n") + content.bibliography;
    return text + QLatin1Char('\n');
}

QString toHtml(const Content &content)
{
    std::unique_ptr<QTextDocument> document = withBibliography(content);
    if(!content.title.isEmpty())
        document->setMetaInformation(QTextDocument::DocumentTitle, content.title);
    return document->toHtml();
}

QByteArray toRtf(const Content &content)
{
    const QTextDocument *document = content.document;
    const PrintSettings &s = content.settings;
    RtfTables tables;
    QByteArray body;

    for(QTextBlock block = document->begin(); block.isValid(); block = block.next()){
        const bool rtl = blockIsRightToLeft(block);
        body += rtfParagraphStart(block.blockFormat(), rtl);
        for(auto it = block.begin(); !it.atEnd(); ++it){
            const QTextFragment fragment = it.fragment();
            if(fragment.charFormat().isImageFormat())
                continue;
            body += rtfRun(fragment.text(), fragment.charFormat(), document, tables);
        }
        body += "\\par\n";
    }

    // Footer: bibliography and page number
    QByteArray footer;
    const int footerFont = tables.font(fontFamily(document->defaultFont()));
    const int footerColor = tables.color(PrintSettings::mapColor(QColor(0x55, 0x55, 0x55), s.colorMode));
    footer += "{\\footer\\pard\\plain\\ltrpar\\qc\\f" + QByteArray::number(footerFont) + "\\fs15\\cf"
              + QByteArray::number(footerColor) + ' ';
    if(!content.bibliography.isEmpty())
        footer += rtfEscape(content.bibliography);
    if(s.pageNumbers){
        if(!content.bibliography.isEmpty())
            footer += "\\par\\qc ";
        footer += "{\\field{\\*\\fldinst PAGE}{\\fldrslt 1}}";
    }
    footer += "\\par}\n";
    QByteArray header;
    if(s.header && !content.title.isEmpty()){
        header += "{\\header\\pard\\plain\\ltrpar\\ql\\f" + QByteArray::number(footerFont) + "\\fs17\\cf"
                  + QByteArray::number(footerColor) + ' ' + rtfEscape(content.title) + "\\par}\n";
    }

    const QSizeF paper = s.paperSize();
    QByteArray out = "{\\rtf1\\ansi\\ansicpg1252\\deff0\\uc1\n";
    out += tables.header();
    if(!content.title.isEmpty())
        out += "{\\info{\\title " + rtfEscape(content.title) + "}}\n";
    out += "\\paperw" + QByteArray::number(twips(paper.width()))
           + "\\paperh" + QByteArray::number(twips(paper.height()))
           + "\\margl" + QByteArray::number(twips(s.marginInner))
           + "\\margr" + QByteArray::number(twips(s.marginOuter))
           + "\\margt" + QByteArray::number(twips(s.marginTop))
           + "\\margb" + QByteArray::number(twips(s.marginBottom))
           + "\\gutter" + QByteArray::number(twips(s.gutter));
    if(s.gutterPosition == PrintSettings::GutterPosition::Top)
        out += "\\gutterprl";
    if(s.mirrorMargins)
        out += "\\margmirror";
    if(s.orientation == QPageLayout::Landscape)
        out += "\\landscape";
    out += "\\viewkind1\n\\sectd\\footery" + QByteArray::number(twips(qMax(4.0, s.marginBottom / 2.5)))
           + "\\headery" + QByteArray::number(twips(qMax(4.0, s.marginTop / 2.5)));
    if(s.orientation == QPageLayout::Landscape)
        out += "\\lndscpsxn";
    out += '\n' + header + footer + body + "}\n";
    return out;
}

QByteArray toDocx(const Content &content)
{
    const QTextDocument *document = content.document;
    const PrintSettings &s = content.settings;

    QString body;
    for(QTextBlock block = document->begin(); block.isValid(); block = block.next()){
        const bool rtlParagraph = blockIsRightToLeft(block);
        body += QStringLiteral("<w:p>") + docxParagraphProperties(block.blockFormat(), rtlParagraph);
        for(auto it = block.begin(); !it.atEnd(); ++it){
            const QTextFragment fragment = it.fragment();
            if(fragment.charFormat().isImageFormat())
                continue;
            const bool rtl = containsRightToLeft(fragment.text());
            body += docxRun(fragment.text(), docxRunProperties(fragment.charFormat(), document, rtl));
        }
        body += QLatin1String("</w:p>");
    }

    const QSizeF paper = s.paperSize();
    QString section = QStringLiteral("<w:sectPr>");
    if(s.header && !content.title.isEmpty())
        section += QLatin1String("<w:headerReference w:type=\"default\" r:id=\"rIdHeader\"/>");
    section += QLatin1String("<w:footerReference w:type=\"default\" r:id=\"rIdFooter\"/>");
    section += QStringLiteral("<w:pgSz w:w=\"%1\" w:h=\"%2\"%3/>")
                   .arg(twips(paper.width())).arg(twips(paper.height()))
                   .arg(s.orientation == QPageLayout::Landscape ? QStringLiteral(" w:orient=\"landscape\"")
                                                                : QString());
    section += QStringLiteral("<w:pgMar w:top=\"%1\" w:right=\"%2\" w:bottom=\"%3\" w:left=\"%4\" "
                              "w:header=\"%5\" w:footer=\"%6\" w:gutter=\"%7\"/>")
                   .arg(twips(s.marginTop)).arg(twips(s.marginOuter)).arg(twips(s.marginBottom))
                   .arg(twips(s.marginInner)).arg(twips(qMax(4.0, s.marginTop / 2.5)))
                   .arg(twips(qMax(4.0, s.marginBottom / 2.5))).arg(twips(s.gutter));
    section += QLatin1String("</w:sectPr>");

    const QString xmlHeader = QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n");
    const QString documentXml = xmlHeader + QStringLiteral("<w:document %1><w:body>%2%3</w:body></w:document>")
                                                .arg(QLatin1String(kWordNamespaces), body, section);

    // Footer: bibliography + page number
    QTextCharFormat metaFormat;
    metaFormat.setForeground(PrintSettings::mapColor(QColor(0x55, 0x55, 0x55), s.colorMode));
    const QString footerProps = docxRunProperties(metaFormat, document, false, 7.5);
    QString footerContent;
    if(!content.bibliography.isEmpty())
        footerContent += docxSimpleParagraph(docxRun(content.bibliography, footerProps), QStringLiteral("center"));
    if(s.pageNumbers){
        footerContent += docxSimpleParagraph(
            QStringLiteral("<w:fldSimple w:instr=\" PAGE \"><w:r>%1<w:t>1</w:t></w:r></w:fldSimple>").arg(footerProps),
            QStringLiteral("center"));
    }
    if(footerContent.isEmpty())
        footerContent = QStringLiteral("<w:p/>");
    const QString footerXml = xmlHeader + QStringLiteral("<w:ftr %1>%2</w:ftr>")
                                              .arg(QLatin1String(kWordNamespaces), footerContent);
    const QString headerXml = xmlHeader + QStringLiteral("<w:hdr %1>%2</w:hdr>")
        .arg(QLatin1String(kWordNamespaces),
             docxSimpleParagraph(docxRun(content.title, docxRunProperties(metaFormat, document, false, 8.5)),
                                 QStringLiteral("left")));

    QString settingsXml = xmlHeader + QStringLiteral("<w:settings %1>").arg(QLatin1String(kWordNamespaces));
    if(s.mirrorMargins)
        settingsXml += QLatin1String("<w:mirrorMargins/>");
    if(s.gutterPosition == PrintSettings::GutterPosition::Top)
        settingsXml += QLatin1String("<w:gutterAtTop/>");
    settingsXml += QLatin1String("<w:compat><w:compatSetting w:name=\"compatibilityMode\" "
                                 "w:uri=\"http://schemas.microsoft.com/office/word\" w:val=\"15\"/></w:compat>"
                                 "</w:settings>");

    const QString contentTypes = xmlHeader + QStringLiteral(
        "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
        "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
        "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
        "<Override PartName=\"/word/document.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml\"/>"
        "<Override PartName=\"/word/settings.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.settings+xml\"/>"
        "<Override PartName=\"/word/footer1.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.footer+xml\"/>"
        "<Override PartName=\"/word/header1.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.header+xml\"/>"
        "<Override PartName=\"/docProps/core.xml\" ContentType=\"application/vnd.openxmlformats-package.core-properties+xml\"/>"
        "</Types>");
    const QString packageRels = xmlHeader + QStringLiteral(
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"word/document.xml\"/>"
        "<Relationship Id=\"rId2\" Type=\"http://schemas.openxmlformats.org/package/2006/relationships/metadata/core-properties\" Target=\"docProps/core.xml\"/>"
        "</Relationships>");
    const QString documentRels = xmlHeader + QStringLiteral(
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rIdSettings\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/settings\" Target=\"settings.xml\"/>"
        "<Relationship Id=\"rIdFooter\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/footer\" Target=\"footer1.xml\"/>"
        "<Relationship Id=\"rIdHeader\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/header\" Target=\"header1.xml\"/>"
        "</Relationships>");
    const QString core = xmlHeader + QStringLiteral(
        "<cp:coreProperties xmlns:cp=\"http://schemas.openxmlformats.org/package/2006/metadata/core-properties\" "
        "xmlns:dc=\"http://purl.org/dc/elements/1.1/\" xmlns:dcterms=\"http://purl.org/dc/terms/\" "
        "xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">"
        // Only the elements of the OPC core properties schema are allowed;
        // Word reports the whole file as damaged otherwise (e.g. dc:source).
        "<dc:title>%1</dc:title><dc:description>%2</dc:description>"
        "<dcterms:created xsi:type=\"dcterms:W3CDTF\">%3</dcterms:created>"
        "<dcterms:modified xsi:type=\"dcterms:W3CDTF\">%3</dcterms:modified>"
        "</cp:coreProperties>")
        .arg(xmlEscape(content.title), xmlEscape(content.bibliography),
             QDateTime::currentDateTimeUtc().toString(Qt::ISODate));

    return zip({
        {QStringLiteral("[Content_Types].xml"), contentTypes.toUtf8()},
        {QStringLiteral("_rels/.rels"), packageRels.toUtf8()},
        {QStringLiteral("word/document.xml"), documentXml.toUtf8()},
        {QStringLiteral("word/_rels/document.xml.rels"), documentRels.toUtf8()},
        {QStringLiteral("word/settings.xml"), settingsXml.toUtf8()},
        {QStringLiteral("word/footer1.xml"), footerXml.toUtf8()},
        {QStringLiteral("word/header1.xml"), headerXml.toUtf8()},
        {QStringLiteral("docProps/core.xml"), core.toUtf8()},
    });
}

QByteArray zip(const QList<QPair<QString, QByteArray>> &entries)
{
    QByteArray out;
    QByteArray directory;
    const QDateTime now = QDateTime::currentDateTime();
    const quint16 dosTime = quint16((now.time().hour() << 11) | (now.time().minute() << 5)
                                    | (now.time().second() / 2));
    const quint16 dosDate = quint16(((qMax(1980, now.date().year()) - 1980) << 9)
                                    | (now.date().month() << 5) | now.date().day());

    for(const auto &entry : entries){
        const QByteArray name = entry.first.toUtf8();
        const QByteArray &data = entry.second;
        const quint32 crc = crc32(data);
        const quint32 offset = quint32(out.size());

        put32(out, 0x04034b50);         // local file header
        put16(out, 20);                 // version needed
        put16(out, 0x0800);             // UTF-8 names
        put16(out, 0);                  // stored
        put16(out, dosTime);
        put16(out, dosDate);
        put32(out, crc);
        put32(out, quint32(data.size()));
        put32(out, quint32(data.size()));
        put16(out, quint16(name.size()));
        put16(out, 0);
        out += name;
        out += data;

        put32(directory, 0x02014b50);   // central directory header
        put16(directory, 20);           // version made by
        put16(directory, 20);
        put16(directory, 0x0800);
        put16(directory, 0);
        put16(directory, dosTime);
        put16(directory, dosDate);
        put32(directory, crc);
        put32(directory, quint32(data.size()));
        put32(directory, quint32(data.size()));
        put16(directory, quint16(name.size()));
        put16(directory, 0);            // extra
        put16(directory, 0);            // comment
        put16(directory, 0);            // disk
        put16(directory, 0);            // internal attributes
        put32(directory, 0);            // external attributes
        put32(directory, offset);
        directory += name;
    }

    const quint32 directoryOffset = quint32(out.size());
    out += directory;
    put32(out, 0x06054b50);             // end of central directory
    put16(out, 0);
    put16(out, 0);
    put16(out, quint16(entries.size()));
    put16(out, quint16(entries.size()));
    put32(out, quint32(directory.size()));
    put32(out, directoryOffset);
    put16(out, 0);
    return out;
}

// ============================================================== write

bool exportTo(const Content &original, const QString &path, Format format, QString *error)
{
    // Greyscale / black-and-white output: convert a copy (PDF converts while printing).
    std::unique_ptr<QTextDocument> converted;
    Content content = original;
    if(content.document && content.settings.colorMode != PrintSettings::ColorMode::Color
       && format != Format::Pdf){
        converted.reset(content.document->clone());
        DocumentPrinter::applyColorMode(converted.get(), content.settings.colorMode);
        content.document = converted.get();
    }

    if(!content.document){
        if(error)
            *error = QObject::tr("Nothing to export.");
        return false;
    }
    if(DocumentIO::isProtectedPath(path)){
        if(error)
            *error = QObject::tr("%1 belongs to a library resource and is not overwritten.")
                         .arg(QDir::toNativeSeparators(path));
        return false;
    }

    if(format == Format::Pdf)
        return DocumentPrinter::exportPdf(content.document, content.settings, content.title,
                                          content.bibliography, path, error);

    QByteArray data;
    switch(format){
    case Format::Docx:      data = toDocx(content); break;
    case Format::Rtf:       data = toRtf(content); break;
    case Format::Html:      data = toHtml(content).toUtf8(); break;
    case Format::PlainText: data = toPlainText(content).toUtf8(); break;
    case Format::Odt: {
        // QTextDocumentWriter closes its device, which QSaveFile does not
        // allow: write to memory first.
        std::unique_ptr<QTextDocument> document = withBibliography(content);
        QBuffer buffer;
        buffer.open(QIODevice::WriteOnly);
        QTextDocumentWriter writer(&buffer, "odf");
        if(!writer.write(document.get())){
            if(error)
                *error = QObject::tr("The OpenDocument file could not be written.");
            return false;
        }
        data = buffer.data();
        break;
    }
    case Format::Pdf:
        break;
    }

    QSaveFile file(path);
    if(!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()){
        if(error)
            *error = file.errorString();
        return false;
    }
    return true;
}

QMimeData *mimeData(const Content &content)
{
    auto *mime = new QMimeData;
    std::unique_ptr<QTextDocument> document = withBibliography(content);
    DocumentPrinter::applyColorMode(document.get(), content.settings.colorMode);
    mime->setHtml(document->toHtml());
    mime->setText(toPlainText(content));
    const QByteArray rtf = toRtf(Content{document.get(), content.title, QString(), content.settings});
#if defined(Q_OS_WIN)
    mime->setData(QStringLiteral("application/x-qt-windows-mime;value=\"Rich Text Format\""), rtf);
#elif !defined(Q_OS_MACOS)
    mime->setData(QStringLiteral("text/rtf"), rtf);
    mime->setData(QStringLiteral("application/rtf"), rtf);
#else
    Q_UNUSED(rtf)       // macOS derives public.rtf from the HTML flavour
#endif
    return mime;
}

} // namespace DocumentExporter
