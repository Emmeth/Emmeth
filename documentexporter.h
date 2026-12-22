/*********************************
 *
 * documentexporter.h
 *
 * Exports a QTextDocument as PDF, Word (DOCX), OpenDocument (ODT),
 * RTF, HTML or plain text, and provides clipboard data. RTF and DOCX
 * carry the page setup (paper, margins, gutter, mirrored margins) and
 * a footer with the bibliography and the page number; HTML, text, ODT
 * and the clipboard get the bibliography as last paragraph. The colour
 * mode of the settings (colour, greyscale, black and white) applies to
 * every format.
 *
 **********************************/
#ifndef DOCUMENTEXPORTER_H
#define DOCUMENTEXPORTER_H

#include "printsettings.h"

#include <QByteArray>
#include <QList>
#include <QString>

#include <memory>

class QMimeData;
class QTextDocument;

namespace DocumentExporter {

enum class Format { Pdf, Docx, Odt, Rtf, Html, PlainText };

struct Content
{
    const QTextDocument *document = nullptr;
    QString title;              ///< document title (header, metadata)
    QString bibliography;       ///< reference of the work (footer / last paragraph)
    PrintSettings settings;
};

QList<Format> formats();
QString suffix(Format format);
QString displayName(Format format);
/** File dialog filter, e.g. "Word Document (*.docx)". */
QString filter(Format format);
QString filters();
/** Format from a file name suffix; false if unknown. */
bool formatForPath(const QString &path, Format *format);
/** Format of a filter string returned by QFileDialog. */
bool formatForFilter(const QString &filter, Format *format);

/** Writes the content; refuses protected resource paths. */
bool exportTo(const Content &content, const QString &path, Format format, QString *error = nullptr);

QByteArray toRtf(const Content &content);
QByteArray toDocx(const Content &content);
QString toPlainText(const Content &content);
QString toHtml(const Content &content);

/** Copy of the document with the bibliography as last paragraph. */
std::unique_ptr<QTextDocument> withBibliography(const Content &content);

/** HTML + plain text (+ RTF where the platform does not derive it). */
QMimeData *mimeData(const Content &content);

/** Minimal ZIP writer (stored entries) used for DOCX. */
QByteArray zip(const QList<QPair<QString, QByteArray>> &entries);

} // namespace DocumentExporter

#endif // DOCUMENTEXPORTER_H
