/*********************************
 *
 * documentimporter.cpp
 *
 * Imports DOCX and ODT files by reading the ZIP archive,
 * parsing the XML payload and converting it to HTML that
 * QTextDocument can render.
 *
 **********************************/
#include "documentimporter.h"

#include <QFile>
#include <QFileInfo>
#include <QObject>
#include <QTextDocument>
#include <QUrl>
#include <QXmlStreamReader>

#include <zlib.h>

namespace DocumentImporter {

namespace {

// -------------------------------------------------------- ZIP reader

quint16 get16(const QByteArray &data, qsizetype offset)
{
    if(offset + 2 > data.size())
        return 0;
    return quint16(quint8(data.at(offset)))
         | quint16(quint8(data.at(offset + 1))) << 8;
}

quint32 get32(const QByteArray &data, qsizetype offset)
{
    return quint32(get16(data, offset))
         | quint32(get16(data, offset + 2)) << 16;
}

QByteArray inflateData(const QByteArray &compressed, quint32 uncompressedSize)
{
    QByteArray result;
    result.resize(qsizetype(uncompressedSize));

    z_stream stream = {};
    stream.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(compressed.data()));
    stream.avail_in = uInt(compressed.size());
    stream.next_out = reinterpret_cast<Bytef *>(result.data());
    stream.avail_out = uInt(uncompressedSize);

    // -MAX_WBITS for raw deflate (no zlib/gzip header).
    if(inflateInit2(&stream, -MAX_WBITS) != Z_OK)
        return {};

    int ret = inflate(&stream, Z_FINISH);
    inflateEnd(&stream);

    if(ret != Z_STREAM_END)
        return {};

    result.resize(qsizetype(stream.total_out));
    return result;
}

} // namespace

QList<QPair<QString, QByteArray>> unzip(const QByteArray &data)
{
    QList<QPair<QString, QByteArray>> entries;

    // Find the end-of-central-directory record.
    qsizetype eocdPos = -1;
    for(qsizetype i = data.size() - 22; i >= 0 && i >= data.size() - 65557; --i){
        if(get32(data, i) == 0x06054b50){
            eocdPos = i;
            break;
        }
    }
    if(eocdPos < 0)
        return entries;

    const quint16 entryCount = get16(data, eocdPos + 10);
    const quint32 cdOffset = get32(data, eocdPos + 16);

    qsizetype pos = qsizetype(cdOffset);
    for(int i = 0; i < entryCount && pos + 46 <= data.size(); ++i){
        if(get32(data, pos) != 0x02014b50)
            break;

        const quint16 compression = get16(data, pos + 10);
        const quint32 compressedSize = get32(data, pos + 20);
        const quint32 uncompressedSize = get32(data, pos + 24);
        const quint16 nameLen = get16(data, pos + 28);
        const quint16 extraLen = get16(data, pos + 30);
        const quint16 commentLen = get16(data, pos + 32);
        const quint32 localHeaderOffset = get32(data, pos + 42);

        const QString name = QString::fromUtf8(data.mid(pos + 46, nameLen));
        pos += 46 + nameLen + extraLen + commentLen;

        // Read the data from the local file header.
        qsizetype localPos = qsizetype(localHeaderOffset);
        if(localPos + 30 > data.size())
            continue;
        const quint16 localNameLen = get16(data, localPos + 26);
        const quint16 localExtraLen = get16(data, localPos + 28);
        qsizetype dataStart = localPos + 30 + localNameLen + localExtraLen;
        if(dataStart + qsizetype(compressedSize) > data.size())
            continue;

        QByteArray entryData;
        if(compression == 0){
            entryData = data.mid(dataStart, qsizetype(uncompressedSize));
        } else if(compression == 8){
            entryData = inflateData(data.mid(dataStart, qsizetype(compressedSize)), uncompressedSize);
            if(entryData.isEmpty() && uncompressedSize > 0)
                continue;
        } else {
            continue;
        }

        entries.append({name, entryData});
    }

    return entries;
}

// -------------------------------------------------------- DOCX → HTML

namespace {

struct DocxRunFmt {
    bool bold = false;
    bool italic = false;
    bool underline = false;
    bool strike = false;
    QString color;
    int fontSize = 0;
};

struct DocxParaFmt {
    int headingLevel = 0;
    QString alignment;
    bool listItem = false;
    DocxRunFmt runDefaults;
};

struct DocxStyleDef {
    DocxParaFmt para;
    DocxRunFmt run;
};

void readRunProps(QXmlStreamReader &xml, DocxRunFmt &fmt)
{
    int depth = 1;
    while(!xml.atEnd() && depth > 0){
        xml.readNext();
        if(xml.isStartElement()){
            ++depth;
            const auto n = xml.name();
            if(n == u"b" && xml.attributes().value(u"w:val") != u"0")
                fmt.bold = true;
            else if(n == u"i" && xml.attributes().value(u"w:val") != u"0")
                fmt.italic = true;
            else if(n == u"u" && xml.attributes().value(u"w:val") != u"none")
                fmt.underline = true;
            else if(n == u"strike" && xml.attributes().value(u"w:val") != u"0")
                fmt.strike = true;
            else if(n == u"color"){
                const QString val = xml.attributes().value(u"w:val").toString();
                if(val != u"auto" && !val.isEmpty())
                    fmt.color = val;
            }
            else if(n == u"sz"){
                bool ok = false;
                int s = xml.attributes().value(u"w:val").toInt(&ok);
                if(ok) fmt.fontSize = s;
            }
        }
        if(xml.isEndElement())
            --depth;
    }
}

QHash<QString, DocxStyleDef> parseDocxStyles(const QByteArray &stylesXml)
{
    QHash<QString, DocxStyleDef> styles;
    if(stylesXml.isEmpty())
        return styles;

    QXmlStreamReader xml(stylesXml);
    while(!xml.atEnd()){
        xml.readNext();
        if(!xml.isStartElement() || xml.name() != u"style")
            continue;

        const QString styleId = xml.attributes().value(u"w:styleId").toString();
        DocxStyleDef def;
        int depth = 1;
        while(!xml.atEnd() && depth > 0){
            xml.readNext();
            if(xml.isStartElement()){
                ++depth;
                const auto n = xml.name();
                if(n == u"pPr"){
                    int d2 = 1;
                    while(!xml.atEnd() && d2 > 0){
                        xml.readNext();
                        if(xml.isStartElement()){
                            ++d2;
                            if(xml.name() == u"jc")
                                def.para.alignment = xml.attributes().value(u"w:val").toString();
                            else if(xml.name() == u"outlineLvl"){
                                bool ok = false;
                                int lvl = xml.attributes().value(u"w:val").toInt(&ok);
                                if(ok) def.para.headingLevel = lvl + 1;
                            }
                            else if(xml.name() == u"numPr")
                                def.para.listItem = true;
                        }
                        if(xml.isEndElement()) --d2;
                    }
                    --depth;
                }
                else if(n == u"rPr"){
                    readRunProps(xml, def.run);
                    --depth;
                }
            }
            if(xml.isEndElement())
                --depth;
        }
        if(!styleId.isEmpty())
            styles.insert(styleId, def);
    }
    return styles;
}

void openRunTags(QString &html, const DocxRunFmt &fmt)
{
    if(fmt.bold) html += QLatin1String("<b>");
    if(fmt.italic) html += QLatin1String("<i>");
    if(fmt.underline) html += QLatin1String("<u>");
    if(fmt.strike) html += QLatin1String("<s>");
}

void closeRunTags(QString &html, const DocxRunFmt &fmt)
{
    if(fmt.strike) html += QLatin1String("</s>");
    if(fmt.underline) html += QLatin1String("</u>");
    if(fmt.italic) html += QLatin1String("</i>");
    if(fmt.bold) html += QLatin1String("</b>");
}

} // namespace

QString docxToHtml(const QByteArray &documentXml, const QByteArray &stylesXml)
{
    if(documentXml.isEmpty())
        return {};

    const auto styles = parseDocxStyles(stylesXml);

    QString html = QLatin1String("<!DOCTYPE html><html><body>\n");
    bool inList = false;

    QXmlStreamReader xml(documentXml);

    while(!xml.atEnd()){
        xml.readNext();
        if(!xml.isStartElement() || xml.name() != u"p")
            continue;

        // --- Collect one paragraph ---
        DocxParaFmt para;
        QString paraContent;
        int pDepth = 1;

        while(!xml.atEnd() && pDepth > 0){
            xml.readNext();

            if(xml.isStartElement()){
                ++pDepth;
                const auto n = xml.name();

                if(n == u"pStyle"){
                    const QString id = xml.attributes().value(u"w:val").toString();
                    if(id.startsWith(u"Heading") || id.startsWith(u"heading")){
                        bool ok = false;
                        int lvl = id.mid(7).toInt(&ok);
                        if(ok && lvl >= 1 && lvl <= 6)
                            para.headingLevel = lvl;
                    }
                    if(id.contains(u"List", Qt::CaseInsensitive))
                        para.listItem = true;
                    if(styles.contains(id)){
                        const auto &s = styles[id];
                        if(s.para.headingLevel > 0 && s.para.headingLevel <= 6)
                            para.headingLevel = s.para.headingLevel;
                        if(!s.para.alignment.isEmpty())
                            para.alignment = s.para.alignment;
                        if(s.para.listItem)
                            para.listItem = true;
                        para.runDefaults = s.run;
                    }
                }
                else if(n == u"jc"){
                    para.alignment = xml.attributes().value(u"w:val").toString();
                }
                else if(n == u"numPr"){
                    para.listItem = true;
                }
                else if(n == u"r"){
                    // --- Collect one run ---
                    DocxRunFmt fmt = para.runDefaults;
                    bool inText = false;
                    int rDepth = 1;

                    while(!xml.atEnd() && rDepth > 0){
                        xml.readNext();
                        if(xml.isStartElement()){
                            ++rDepth;
                            const auto rn = xml.name();
                            if(rn == u"rPr"){
                                readRunProps(xml, fmt);
                                --rDepth;
                            }
                            else if(rn == u"t"){
                                inText = true;
                            }
                            else if(rn == u"br"){
                                paraContent += QLatin1String("<br>");
                            }
                            else if(rn == u"tab"){
                                paraContent += QLatin1String("&emsp;");
                            }
                        }
                        else if(xml.isEndElement()){
                            --rDepth;
                            if(xml.name() == u"t")
                                inText = false;
                        }
                        else if(xml.isCharacters() && inText){
                            openRunTags(paraContent, fmt);
                            paraContent += xml.text().toString().toHtmlEscaped();
                            closeRunTags(paraContent, fmt);
                        }
                    }
                    --pDepth;
                }
                else if(n == u"hyperlink"){
                    // Hyperlinks contain runs; treat as inline.
                }
                else if(n == u"tbl"){
                    // Flush the list if open.
                    if(inList){
                        html += QLatin1String("</ul>\n");
                        inList = false;
                    }
                    html += QLatin1String("<table border=\"1\" cellpadding=\"4\" cellspacing=\"0\">\n");
                }
                else if(n == u"tr"){
                    html += QLatin1String("<tr>");
                }
                else if(n == u"tc"){
                    html += QLatin1String("<td>");
                }
            }
            else if(xml.isEndElement()){
                --pDepth;
                const auto n = xml.name();
                if(n == u"tbl")
                    html += QLatin1String("</table>\n");
                else if(n == u"tr")
                    html += QLatin1String("</tr>\n");
                else if(n == u"tc")
                    html += QLatin1String("</td>");
            }
        }

        // --- Emit the paragraph ---
        if(para.listItem && !inList){
            html += QLatin1String("<ul>\n");
            inList = true;
        }
        if(!para.listItem && inList){
            html += QLatin1String("</ul>\n");
            inList = false;
        }

        QString tag = QLatin1String("p");
        if(para.headingLevel >= 1 && para.headingLevel <= 6)
            tag = QStringLiteral("h%1").arg(para.headingLevel);

        QString style;
        if(para.alignment == u"center")
            style = QLatin1String(" style=\"text-align:center\"");
        else if(para.alignment == u"right" || para.alignment == u"end")
            style = QLatin1String(" style=\"text-align:right\"");
        else if(para.alignment == u"both" || para.alignment == u"distribute")
            style = QLatin1String(" style=\"text-align:justify\"");

        if(para.listItem)
            html += QStringLiteral("<li%1>%2</li>\n").arg(style, paraContent);
        else
            html += QStringLiteral("<%1%2>%3</%1>\n").arg(tag, style, paraContent);
    }

    if(inList)
        html += QLatin1String("</ul>\n");
    html += QLatin1String("</body></html>\n");
    return html;
}

// -------------------------------------------------------- ODT → HTML

QString odtToHtml(const QByteArray &contentXml, const QByteArray & /*stylesXml*/)
{
    if(contentXml.isEmpty())
        return {};

    QString html = QLatin1String("<!DOCTYPE html><html><body>\n");

    // Parse automatic styles for formatting info.
    struct OdtStyle { bool bold = false; bool italic = false; bool underline = false; };
    QHash<QString, OdtStyle> autoStyles;

    QXmlStreamReader prepass(contentXml);
    while(!prepass.atEnd()){
        prepass.readNext();
        if(prepass.isStartElement() && prepass.name() == u"automatic-styles"){
            int depth = 1;
            while(!prepass.atEnd() && depth > 0){
                prepass.readNext();
                if(prepass.isStartElement()){
                    ++depth;
                    if(prepass.name() == u"style"){
                        const QString styleName = prepass.attributes().value(u"style:name").toString();
                        OdtStyle st;
                        int sd = 1;
                        while(!prepass.atEnd() && sd > 0){
                            prepass.readNext();
                            if(prepass.isStartElement()){
                                ++sd;
                                if(prepass.name() == u"text-properties"){
                                    const auto weight = prepass.attributes().value(u"fo:font-weight");
                                    if(weight == u"bold") st.bold = true;
                                    const auto fontStyle = prepass.attributes().value(u"fo:font-style");
                                    if(fontStyle == u"italic") st.italic = true;
                                    const auto textDecor = prepass.attributes().value(u"style:text-underline-style");
                                    if(!textDecor.isEmpty() && textDecor != u"none") st.underline = true;
                                }
                            }
                            if(prepass.isEndElement()) --sd;
                        }
                        --depth;
                        if(!styleName.isEmpty())
                            autoStyles.insert(styleName, st);
                    }
                }
                if(prepass.isEndElement()) --depth;
            }
            break;
        }
    }

    QXmlStreamReader xml(contentXml);
    bool inBody = false;
    int currentHeadingLevel = 0;
    QList<OdtStyle> spanStack;

    while(!xml.atEnd()){
        xml.readNext();

        if(xml.isStartElement()){
            const auto name = xml.name();

            if(name == u"body"){
                inBody = true;
                continue;
            }
            if(!inBody)
                continue;

            if(name == u"p"){
                html += QLatin1String("<p>");
            }
            else if(name == u"h"){
                bool ok = false;
                int lvl = xml.attributes().value(u"text:outline-level").toInt(&ok);
                if(!ok || lvl < 1 || lvl > 6) lvl = 1;
                currentHeadingLevel = lvl;
                html += QStringLiteral("<h%1>").arg(lvl);
            }
            else if(name == u"span"){
                const QString styleName = xml.attributes().value(u"text:style-name").toString();
                OdtStyle st;
                if(autoStyles.contains(styleName))
                    st = autoStyles[styleName];
                spanStack.append(st);
                if(st.bold) html += QLatin1String("<b>");
                if(st.italic) html += QLatin1String("<i>");
                if(st.underline) html += QLatin1String("<u>");
            }
            else if(name == u"line-break"){
                html += QLatin1String("<br>");
            }
            else if(name == u"tab"){
                html += QLatin1String("&emsp;");
            }
            else if(name == u"s"){
                int count = 1;
                const auto countAttr = xml.attributes().value(u"text:c");
                if(!countAttr.isEmpty()){
                    bool ok = false;
                    int c = countAttr.toInt(&ok);
                    if(ok && c > 0) count = c;
                }
                for(int i = 0; i < count; ++i)
                    html += QLatin1String("&nbsp;");
            }
            else if(name == u"list"){
                html += QLatin1String("<ul>\n");
            }
            else if(name == u"list-item"){
                html += QLatin1String("<li>");
            }
            else if(name == u"table"){
                html += QLatin1String("<table border=\"1\" cellpadding=\"4\" cellspacing=\"0\">\n");
            }
            else if(name == u"table-row"){
                html += QLatin1String("<tr>");
            }
            else if(name == u"table-cell"){
                html += QLatin1String("<td>");
            }
            else if(name == u"a"){
                const QString href = xml.attributes().value(u"xlink:href").toString();
                html += QStringLiteral("<a href=\"%1\">").arg(href.toHtmlEscaped());
            }
        }
        else if(xml.isEndElement()){
            const auto name = xml.name();

            if(name == u"p") html += QLatin1String("</p>\n");
            else if(name == u"h"){
                html += QStringLiteral("</h%1>\n").arg(currentHeadingLevel);
                currentHeadingLevel = 0;
            }
            else if(name == u"span" && !spanStack.isEmpty()){
                const OdtStyle st = spanStack.takeLast();
                if(st.underline) html += QLatin1String("</u>");
                if(st.italic) html += QLatin1String("</i>");
                if(st.bold) html += QLatin1String("</b>");
            }
            else if(name == u"list") html += QLatin1String("</ul>\n");
            else if(name == u"list-item") html += QLatin1String("</li>\n");
            else if(name == u"table") html += QLatin1String("</table>\n");
            else if(name == u"table-row") html += QLatin1String("</tr>\n");
            else if(name == u"table-cell") html += QLatin1String("</td>");
            else if(name == u"a") html += QLatin1String("</a>");
            else if(name == u"body") inBody = false;
        }
        else if(xml.isCharacters() && inBody){
            html += xml.text().toString().toHtmlEscaped();
        }
    }

    html += QLatin1String("</body></html>\n");
    return html;
}

// -------------------------------------------------------- public API

bool isImportable(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    return suffix == u"docx" || suffix == u"odt";
}

bool importDocx(const QString &path, QTextDocument *document, QString *error)
{
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly)){
        if(error) *error = file.errorString();
        return false;
    }
    const QByteArray data = file.readAll();
    const auto entries = unzip(data);
    if(entries.isEmpty()){
        if(error) *error = QObject::tr("Not a valid DOCX file.");
        return false;
    }

    QByteArray documentXml, stylesXml;
    for(const auto &entry : entries){
        if(entry.first == u"word/document.xml")
            documentXml = entry.second;
        else if(entry.first == u"word/styles.xml")
            stylesXml = entry.second;
    }
    if(documentXml.isEmpty()){
        if(error) *error = QObject::tr("DOCX file does not contain word/document.xml.");
        return false;
    }

    const QString html = docxToHtml(documentXml, stylesXml);
    document->setBaseUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath() + QLatin1Char('/')));
    document->setHtml(html);
    document->setMetaInformation(QTextDocument::DocumentUrl,
                                 QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath()).toString());
    document->setModified(false);
    return true;
}

bool importOdt(const QString &path, QTextDocument *document, QString *error)
{
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly)){
        if(error) *error = file.errorString();
        return false;
    }
    const QByteArray data = file.readAll();
    const auto entries = unzip(data);
    if(entries.isEmpty()){
        if(error) *error = QObject::tr("Not a valid ODT file.");
        return false;
    }

    QByteArray contentXml, stylesXml;
    for(const auto &entry : entries){
        if(entry.first == u"content.xml")
            contentXml = entry.second;
        else if(entry.first == u"styles.xml")
            stylesXml = entry.second;
    }
    if(contentXml.isEmpty()){
        if(error) *error = QObject::tr("ODT file does not contain content.xml.");
        return false;
    }

    const QString html = odtToHtml(contentXml, stylesXml);
    document->setBaseUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath() + QLatin1Char('/')));
    document->setHtml(html);
    document->setMetaInformation(QTextDocument::DocumentUrl,
                                 QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath()).toString());
    document->setModified(false);
    return true;
}

bool import(const QString &path, QTextDocument *document, QString *error)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    if(suffix == u"docx")
        return importDocx(path, document, error);
    if(suffix == u"odt")
        return importOdt(path, document, error);

    if(error)
        *error = QObject::tr("Unsupported import format: %1").arg(suffix);
    return false;
}

} // namespace DocumentImporter
