/*********************************
 *
 * printsettings.cpp
 *
 **********************************/
#include "printsettings.h"

#include <QObject>
#include <QSettings>

namespace {

const char *const kGroup = "print";

} // namespace

QSizeF PrintSettings::paperSize() const
{
    QSizeF size = pageSize.size(QPageSize::Millimeter);
    if(orientation == QPageLayout::Landscape)
        size.transpose();
    return size;
}

QSizeF PrintSettings::contentSize() const
{
    const QSizeF paper = paperSize();
    double width = paper.width() - marginInner - marginOuter;
    double height = paper.height() - marginTop - marginBottom;
    if(gutterPosition == GutterPosition::Left)
        width -= gutter;
    else
        height -= gutter;
    return QSizeF(width, height);
}

QRectF PrintSettings::contentRect(int page) const
{
    const QSizeF size = contentSize();
    double left = marginInner;
    double top = marginTop;
    const bool rightHandPage = (page % 2) == 1;     // page 1 is a right-hand page
    if(mirrorMargins && !rightHandPage)
        left = marginOuter;                         // inner margin is on the right
    if(gutterPosition == GutterPosition::Left){
        if(!mirrorMargins || rightHandPage)
            left += gutter;                         // binding on the left side
        // left-hand pages: the gutter belongs to the right (inner) side
    } else {
        top += gutter;
    }
    return QRectF(QPointF(left, top), size);
}

bool PrintSettings::isValid() const
{
    const QSizeF size = contentSize();
    return size.width() >= 20.0 && size.height() >= 20.0
           && marginTop >= 0 && marginBottom >= 0 && marginInner >= 0 && marginOuter >= 0 && gutter >= 0;
}

bool PrintSettings::includesPage(int page) const
{
    if(fromPage <= 0 && toPage <= 0)
        return true;
    const int first = qMax(1, fromPage);
    const int last = toPage > 0 ? toPage : INT_MAX;
    return page >= first && page <= last;
}

QPageLayout PrintSettings::fullPageLayout() const
{
    return QPageLayout(pageSize, orientation, QMarginsF(0, 0, 0, 0), QPageLayout::Millimeter);
}

QString PrintSettings::colorModeName(ColorMode mode)
{
    switch(mode){
    case ColorMode::Color:      return QObject::tr("Colour");
    case ColorMode::Grayscale:  return QObject::tr("Greyscale");
    case ColorMode::BlackWhite: return QObject::tr("Black and white");
    }
    return QString();
}

QColor PrintSettings::mapColor(const QColor &color, ColorMode mode)
{
    switch(mode){
    case ColorMode::Color:
        return color;
    case ColorMode::Grayscale: {
        const int gray = qGray(color.rgb());
        return QColor(gray, gray, gray, color.alpha());
    }
    case ColorMode::BlackWhite:
        return QColor(0, 0, 0, color.alpha());
    }
    return color;
}

QString PrintSettings::duplexName(Duplex duplex)
{
    switch(duplex){
    case Duplex::None:      return QObject::tr("Off (one-sided)");
    case Duplex::LongEdge:  return QObject::tr("Long edge (book)");
    case Duplex::ShortEdge: return QObject::tr("Short edge (tablet)");
    }
    return QString();
}

PrintSettings PrintSettings::load()
{
    PrintSettings s;
    QSettings settings;
    settings.beginGroup(QLatin1String(kGroup));
    const int sizeId = settings.value(QStringLiteral("pageSize"), int(QPageSize::A4)).toInt();
    s.pageSize = QPageSize(QPageSize::PageSizeId(qBound(0, sizeId, int(QPageSize::LastPageSize))));
    if(!s.pageSize.isValid() || s.pageSize.id() == QPageSize::Custom)
        s.pageSize = QPageSize(QPageSize::A4);
    s.orientation = settings.value(QStringLiteral("landscape"), false).toBool() ? QPageLayout::Landscape
                                                                                : QPageLayout::Portrait;
    s.marginTop = settings.value(QStringLiteral("marginTop"), s.marginTop).toDouble();
    s.marginBottom = settings.value(QStringLiteral("marginBottom"), s.marginBottom).toDouble();
    s.marginInner = settings.value(QStringLiteral("marginInner"), s.marginInner).toDouble();
    s.marginOuter = settings.value(QStringLiteral("marginOuter"), s.marginOuter).toDouble();
    s.gutter = settings.value(QStringLiteral("gutter"), s.gutter).toDouble();
    s.gutterPosition = settings.value(QStringLiteral("gutterTop"), false).toBool() ? GutterPosition::Top
                                                                                  : GutterPosition::Left;
    s.mirrorMargins = settings.value(QStringLiteral("mirrorMargins"), false).toBool();
    s.scalePercent = qBound(50, settings.value(QStringLiteral("scale"), 100).toInt(), 200);
    s.header = settings.value(QStringLiteral("header"), true).toBool();
    s.pageNumbers = settings.value(QStringLiteral("pageNumbers"), true).toBool();
    s.printerName = settings.value(QStringLiteral("printer")).toString();
    s.duplex = Duplex(qBound(0, settings.value(QStringLiteral("duplex"), 0).toInt(), 2));
    s.collate = settings.value(QStringLiteral("collate"), true).toBool();
    if(settings.contains(QStringLiteral("colorMode"))){
        s.colorMode = ColorMode(qBound(0, settings.value(QStringLiteral("colorMode")).toInt(), 2));
    } else if(settings.value(QStringLiteral("grayscale"), false).toBool()){
        s.colorMode = ColorMode::Grayscale;     // setting of earlier versions
    }
    settings.endGroup();
    if(!s.isValid()){
        PrintSettings defaults;
        defaults.printerName = s.printerName;
        return defaults;
    }
    return s;
}

void PrintSettings::save() const
{
    // Copies and page range are per print job and not stored.
    QSettings settings;
    settings.beginGroup(QLatin1String(kGroup));
    settings.setValue(QStringLiteral("pageSize"), int(pageSize.id()));
    settings.setValue(QStringLiteral("landscape"), orientation == QPageLayout::Landscape);
    settings.setValue(QStringLiteral("marginTop"), marginTop);
    settings.setValue(QStringLiteral("marginBottom"), marginBottom);
    settings.setValue(QStringLiteral("marginInner"), marginInner);
    settings.setValue(QStringLiteral("marginOuter"), marginOuter);
    settings.setValue(QStringLiteral("gutter"), gutter);
    settings.setValue(QStringLiteral("gutterTop"), gutterPosition == GutterPosition::Top);
    settings.setValue(QStringLiteral("mirrorMargins"), mirrorMargins);
    settings.setValue(QStringLiteral("scale"), scalePercent);
    settings.setValue(QStringLiteral("header"), header);
    settings.setValue(QStringLiteral("pageNumbers"), pageNumbers);
    settings.setValue(QStringLiteral("printer"), printerName);
    settings.setValue(QStringLiteral("duplex"), int(duplex));
    settings.setValue(QStringLiteral("collate"), collate);
    settings.setValue(QStringLiteral("colorMode"), int(colorMode));
    settings.remove(QStringLiteral("grayscale"));
    settings.endGroup();
}
