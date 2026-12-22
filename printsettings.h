/*********************************
 *
 * printsettings.h
 *
 * Page and printer settings used by printing, the print preview,
 * PDF export and the page setup of RTF/DOCX exports. All lengths are
 * millimetres. Stored in QSettings under "print/".
 *
 **********************************/
#ifndef PRINTSETTINGS_H
#define PRINTSETTINGS_H

#include <QColor>
#include <QMarginsF>
#include <QPageLayout>
#include <QPageSize>
#include <QRectF>
#include <QString>

struct PrintSettings
{
    enum class GutterPosition { Left, Top };
    enum class Duplex { None, LongEdge, ShortEdge };
    /** Colour of printed and exported output. */
    enum class ColorMode { Color, Grayscale, BlackWhite };

    QPageSize pageSize = QPageSize(QPageSize::A4);
    QPageLayout::Orientation orientation = QPageLayout::Portrait;

    double marginTop = 20.0;
    double marginBottom = 20.0;
    double marginInner = 20.0;      ///< left margin (inside margin with mirrored margins)
    double marginOuter = 20.0;      ///< right margin (outside margin with mirrored margins)
    double gutter = 0.0;            ///< binding margin ("Bund")
    GutterPosition gutterPosition = GutterPosition::Left;
    bool mirrorMargins = false;     ///< facing pages: inner margin alternates

    int scalePercent = 100;         ///< content scale, 50-200
    bool header = true;             ///< title in the top margin
    bool pageNumbers = true;        ///< "n / N" in the bottom margin

    // Printer
    QString printerName;            ///< empty = default printer
    Duplex duplex = Duplex::None;
    int copies = 1;
    bool collate = true;
    ColorMode colorMode = ColorMode::Color;
    int fromPage = 0;               ///< 0 = all pages
    int toPage = 0;

    /** Paper size in mm, oriented. */
    QSizeF paperSize() const;
    /** Size of the text area in mm (identical on all pages). */
    QSizeF contentSize() const;
    /** Text area of a page (1-based) in mm, paper coordinates. */
    QRectF contentRect(int page) const;
    /** true if the content does not fit on the paper. */
    bool isValid() const;

    /** Pages selected by fromPage/toPage (1-based, inclusive). */
    bool includesPage(int page) const;

    /** Page layout without margins (the renderer draws the margins). */
    QPageLayout fullPageLayout() const;

    static PrintSettings load();
    void save() const;

    static QString duplexName(Duplex duplex);
    static QString colorModeName(ColorMode mode);
    /** Colour as it appears in the given mode (grey of equal luminance / black). */
    static QColor mapColor(const QColor &color, ColorMode mode);
};

#endif // PRINTSETTINGS_H
