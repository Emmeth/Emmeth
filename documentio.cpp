/*********************************
 *
 * documentio.cpp
 *
 * Loading and saving of user documents (HTML and plain text).
 *
 **********************************/
#include "documentio.h"
#include "documentimporter.h"
#include "pathmanager.h"

#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QSaveFile>
#include <QScopedPointer>
#include <QStringConverter>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextFrame>
#include <QTextList>
#include <QTextTable>
#include <QUrl>

namespace {

QStringList &protectedPathList()
{
    static QStringList list;
    return list;
}

} // namespace

namespace DocumentIO {

Format formatForPath(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    if(suffix == QLatin1String("html") || suffix == QLatin1String("htm"))
        return Format::Html;
    if(suffix == QLatin1String("txt") || suffix == QLatin1String("text"))
        return Format::PlainText;
    if(suffix == QLatin1String("docx"))
        return Format::Docx;
    if(suffix == QLatin1String("odt"))
        return Format::Odt;
    return Format::Unsupported;
}

bool isEditableDocument(const QString &path)
{
    return formatForPath(path) != Format::Unsupported;
}

QString decode(const QByteArray &data, Format format, bool *usedFallback)
{
    if(usedFallback)
        *usedFallback = false;

    // A byte order mark always wins.
    std::optional<QStringConverter::Encoding> encoding = QStringConverter::encodingForData(data);
    bool declared = encoding.has_value();

    if(!encoding && format == Format::Html){
        // <meta charset="..."> or http-equiv content type
        encoding = QStringConverter::encodingForHtml(data);
        declared = encoding.has_value();
    }
    if(!encoding)
        encoding = QStringConverter::Utf8;

    QStringDecoder decoder(*encoding);
    QString text = decoder.decode(data);
    if(decoder.hasError() && !declared){
        // Undeclared legacy 8-bit file: keep every byte instead of
        // replacing characters with U+FFFD.
        if(usedFallback)
            *usedFallback = true;
        text = QString::fromLatin1(data);
    }
    // QStringDecoder already strips a BOM.
    return text;
}

bool readText(const QString &path, QString *text, QString *error)
{
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly)){
        if(error)
            *error = file.errorString();
        return false;
    }
    const QByteArray data = file.readAll();
    QString decoded = decode(data, formatForPath(path));
    decoded.replace(QLatin1String("\r\n"), QLatin1String("\n"));
    decoded.replace(QLatin1Char('\r'), QLatin1Char('\n'));
    if(text)
        *text = decoded;
    return true;
}

bool load(QTextDocument *document, const QString &path, QString *error)
{
    if(!document)
        return false;

    const Format format = formatForPath(path);
    if(format == Format::Unsupported){
        if(error)
            *error = QObject::tr("Unsupported document type: %1").arg(QFileInfo(path).suffix());
        return false;
    }

    if(format == Format::Docx || format == Format::Odt)
        return DocumentImporter::import(path, document, error);

    QString text;
    if(!readText(path, &text, error))
        return false;

    // Relative resources (images) are resolved against the file location.
    document->setBaseUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath() + QLatin1Char('/')));
    if(format == Format::Html)
        document->setHtml(text);
    else
        document->setPlainText(text);

    document->setMetaInformation(QTextDocument::DocumentUrl,
                                 QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath()).toString());
    document->setModified(false);
    return true;
}

QString serialize(const QTextDocument *document, Format format, const QFont *baseFont)
{
    if(!document)
        return QString();
    if(format == Format::PlainText)
        return document->toPlainText();

    if(baseFont && document->defaultFont() != *baseFont){
        // Write the unzoomed font: the view zoom must never end up in
        // the saved document.
        QScopedPointer<QTextDocument> copy(document->clone());
        copy->setDefaultFont(*baseFont);
        return copy->toHtml();
    }
    return document->toHtml();
}

bool save(const QTextDocument *document, const QString &path, QString *error, const QFont *baseFont)
{
    const Format format = formatForPath(path);
    if(format == Format::Unsupported || format == Format::Docx || format == Format::Odt){
        if(error)
            *error = QObject::tr("Unsupported document type: %1").arg(QFileInfo(path).suffix());
        return false;
    }
    if(isProtectedPath(path)){
        if(error)
            *error = QObject::tr("The file belongs to a library resource and cannot be overwritten.");
        return false;
    }

    QSaveFile file(path);
    if(!file.open(QIODevice::WriteOnly)){
        if(error)
            *error = file.errorString();
        return false;
    }
    const QByteArray data = serialize(document, format, baseFont).toUtf8();
    if(file.write(data) != data.size()){
        if(error)
            *error = file.errorString();
        file.cancelWriting();
        return false;
    }
    if(!file.commit()){
        if(error)
            *error = file.errorString();
        return false;
    }
    return true;
}

bool hasRichFormatting(const QTextDocument *document)
{
    if(!document)
        return false;

    const QTextCharFormat defaultFormat;
    for(QTextBlock block = document->begin(); block.isValid(); block = block.next()){
        if(block.textList())
            return true;
        const QTextBlockFormat bf = block.blockFormat();
        if(bf.hasProperty(QTextFormat::BlockAlignment)
           || bf.hasProperty(QTextFormat::LayoutDirection)
           || bf.hasProperty(QTextFormat::HeadingLevel)
           || bf.indent() > 0)
            return true;

        for(auto it = block.begin(); !it.atEnd(); ++it){
            const QTextCharFormat cf = it.fragment().charFormat();
            if(cf.isImageFormat() || cf.isAnchor())
                return true;
            if(cf.hasProperty(QTextFormat::FontWeight) && cf.fontWeight() != QFont::Normal)
                return true;
            if(cf.fontItalic() || cf.fontUnderline() || cf.fontStrikeOut())
                return true;
            if(cf.hasProperty(QTextFormat::ForegroundBrush)
               || cf.hasProperty(QTextFormat::BackgroundBrush)
               || cf.hasProperty(QTextFormat::FontPointSize)
               || cf.hasProperty(QTextFormat::FontFamilies))
                return true;
        }
    }

    // Tables live in child frames.
    const QList<QTextFrame *> frames = document->rootFrame()->childFrames();
    return !frames.isEmpty();
}

void setProtectedPaths(const QStringList &paths)
{
    protectedPathList() = paths;
}

QStringList protectedPaths()
{
    return protectedPathList();
}

bool isProtectedPath(const QString &path)
{
    if(path.isEmpty())
        return false;

    const QString suffix = QFileInfo(path).suffix().toLower();
    if(suffix == QLatin1String("xml") || suffix == QLatin1String("emt")
       || suffix == QLatin1String("osis"))
        return true;

    const QString libraryRoot = PathManager::libraryRoot();
    if(!libraryRoot.isEmpty() && PathManager::isInsideDirectory(path, libraryRoot))
        return true;

    for(const QString &protectedPath : std::as_const(protectedPathList())){
        if(PathManager::isInsideDirectory(path, protectedPath))
            return true;
    }
    return false;
}

} // namespace DocumentIO
