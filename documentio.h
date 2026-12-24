/*********************************
 *
 * documentio.h
 *
 * Loading and saving of user documents (HTML and plain text).
 * Contains no GUI code so it can be tested in isolation.
 *
 **********************************/
#ifndef DOCUMENTIO_H
#define DOCUMENTIO_H

#include <QString>
#include <QStringList>

class QFont;
class QTextDocument;

namespace DocumentIO {

enum class Format {
    PlainText,
    Html,
    Docx,
    Odt,
    Unsupported
};

/** Format derived from the file suffix (.txt/.text, .html/.htm). */
Format formatForPath(const QString &path);

/** True for formats the editor can open and save. */
bool isEditableDocument(const QString &path);

/**
 * Decodes raw file content. HTML honours a <meta charset> declaration,
 * a BOM always wins, the default is UTF-8. Invalid UTF-8 without a
 * declaration falls back to Latin-1 so no byte is lost; usedFallback
 * reports this case.
 */
QString decode(const QByteArray &data, Format format, bool *usedFallback = nullptr);

/** Reads and decodes a file. Line endings are normalised to "\n". */
bool readText(const QString &path, QString *text, QString *error = nullptr);

/**
 * Loads the file into the document: HTML via setHtml(), plain text via
 * setPlainText(). The document is marked unmodified afterwards.
 */
bool load(QTextDocument *document, const QString &path, QString *error = nullptr);

/**
 * Serialises the document for the format of path: toHtml() or
 * toPlainText(). If baseFont is given, it is written as the document
 * default font instead of the (possibly zoomed) view font.
 */
QString serialize(const QTextDocument *document, Format format, const QFont *baseFont = nullptr);

/** Atomically writes the document as UTF-8 (QSaveFile). */
bool save(const QTextDocument *document, const QString &path,
          QString *error = nullptr, const QFont *baseFont = nullptr);

/** True if the document uses formatting that plain text cannot keep. */
bool hasRichFormatting(const QTextDocument *document);

/**
 * Resource locations the editor must never overwrite (the library root
 * and every registered resource). Maintained by the resource registry.
 */
void setProtectedPaths(const QStringList &paths);
QStringList protectedPaths();

/**
 * True if writing to path could overwrite a resource: the path lies in
 * the local library or a protected location, or it has a resource
 * suffix (.xml, .emt, .osis).
 */
bool isProtectedPath(const QString &path);

} // namespace DocumentIO

#endif // DOCUMENTIO_H
