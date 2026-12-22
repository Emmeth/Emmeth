/*********************************
 *
 * documentprinter.h
 *
 * Paginates a QTextDocument according to PrintSettings and paints it
 * on printers, PDF writers, the print preview or images: margins,
 * binding gutter, mirrored margins for facing pages, scaling, a header
 * with the title and a footer with the bibliography of the work and
 * the page number.
 *
 **********************************/
#ifndef DOCUMENTPRINTER_H
#define DOCUMENTPRINTER_H

#include "printsettings.h"

#include <QString>

#include <memory>

class QPagedPaintDevice;
class QPaintDevice;
class QPainter;
class QPrinter;
class QTextDocument;

class DocumentPrinter
{
public:
    DocumentPrinter(const QTextDocument *document, const PrintSettings &settings,
                    const QString &title = QString(), const QString &bibliography = QString());
    ~DocumentPrinter();

    /** Number of pages when laid out for the device. */
    int pageCount(QPaintDevice *device);

    /**
     * Prints all pages selected by the settings. QPrinter instances are
     * configured from the settings first (paper, duplex, copies, ...).
     */
    bool print(QPagedPaintDevice *device, QString *error = nullptr);

    /** Paints one page (1-based); painter coordinates = paper in device pixels. */
    void paintPage(QPainter *painter, QPaintDevice *device, int page);

    /** Applies paper, orientation, duplex, copies, colour mode and printer name. */
    static void configurePrinter(QPrinter *printer, const PrintSettings &settings);

    /**
     * Converts all explicit colours of the document (text, highlight,
     * paragraph background, underline) for greyscale or black-and-white
     * output. Colour mode leaves the document unchanged.
     */
    static void applyColorMode(QTextDocument *document, PrintSettings::ColorMode mode);

    /** Writes a PDF (same layout as printing). */
    static bool exportPdf(const QTextDocument *document, const PrintSettings &settings,
                          const QString &title, const QString &bibliography,
                          const QString &fileName, QString *error = nullptr);

private:
    void layout(QPaintDevice *device);
    double pixelsPerMm(QPaintDevice *device) const;

    const QTextDocument *m_source;
    PrintSettings m_settings;
    QString m_title;
    QString m_bibliography;
    std::unique_ptr<QTextDocument> m_document;
    QPaintDevice *m_layoutDevice = nullptr;
    double m_layoutDpi = 0;
};

#endif // DOCUMENTPRINTER_H
