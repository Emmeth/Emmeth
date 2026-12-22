/*********************************
 *
 * documentprinter.cpp
 *
 **********************************/
#include "documentprinter.h"

#include <QAbstractTextDocumentLayout>
#include <QObject>
#include <QPainter>
#include <QPdfWriter>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QtPrintSupport/QPrinter>

namespace {

const qreal kHeaderPointSize = 8.5;
const qreal kFooterPointSize = 7.5;
const QColor kMetaColor(0x55, 0x55, 0x55);

} // namespace

DocumentPrinter::DocumentPrinter(const QTextDocument *document, const PrintSettings &settings,
                                 const QString &title, const QString &bibliography)
    : m_source(document), m_settings(settings), m_title(title), m_bibliography(bibliography)
{
}

DocumentPrinter::~DocumentPrinter() = default;

double DocumentPrinter::pixelsPerMm(QPaintDevice *device) const
{
    return device->logicalDpiY() / 25.4;
}

void DocumentPrinter::layout(QPaintDevice *device)
{
    if(m_document && m_layoutDevice == device && m_layoutDpi == device->logicalDpiY())
        return;
    m_document.reset(m_source->clone());
    applyColorMode(m_document.get(), m_settings.colorMode);
    m_document->setDocumentMargin(0);
    m_document->documentLayout()->setPaintDevice(device);
    const double scale = m_settings.scalePercent / 100.0;
    const QSizeF content = m_settings.contentSize() * pixelsPerMm(device);
    m_document->setPageSize(QSizeF(content.width() / scale, content.height() / scale));
    m_layoutDevice = device;
    m_layoutDpi = device->logicalDpiY();
}

int DocumentPrinter::pageCount(QPaintDevice *device)
{
    layout(device);
    return qMax(1, m_document->pageCount());
}

void DocumentPrinter::paintPage(QPainter *painter, QPaintDevice *device, int page)
{
    layout(device);
    const double mm = pixelsPerMm(device);
    const double scale = m_settings.scalePercent / 100.0;
    const QRectF content(m_settings.contentRect(page).topLeft() * mm, m_settings.contentSize() * mm);
    const QSizeF pageSize = m_document->pageSize();
    const int pages = qMax(1, m_document->pageCount());

    // Body
    painter->save();
    painter->translate(content.topLeft());
    painter->scale(scale, scale);
    painter->translate(0, -(page - 1) * pageSize.height());
    QAbstractTextDocumentLayout::PaintContext context;
    context.clip = QRectF(0, (page - 1) * pageSize.height(), pageSize.width(), pageSize.height());
    painter->setClipRect(context.clip);
    // Printed text is black on white, independent of the UI theme.
    context.palette.setColor(QPalette::Text, Qt::black);
    context.palette.setColor(QPalette::WindowText, Qt::black);
    context.palette.setColor(QPalette::Link,
                             PrintSettings::mapColor(QColor(0, 0, 0xCC), m_settings.colorMode));
    m_document->documentLayout()->draw(painter, context);
    painter->restore();

    // Page side of header/footer items: outside edge on facing pages.
    const bool leftHandPage = m_settings.mirrorMargins && (page % 2) == 0;
    const Qt::Alignment outside = leftHandPage ? Qt::AlignLeft : Qt::AlignRight;

    painter->save();
    painter->setPen(PrintSettings::mapColor(kMetaColor, m_settings.colorMode));
    if(m_settings.header && !m_title.isEmpty()){
        QFont font = m_document->defaultFont();
        font.setPointSizeF(kHeaderPointSize);
        painter->setFont(font);
        const double height = QFontMetricsF(font, device).height();
        const QRectF headerRect(content.left(), content.top() - 4 * mm - height, content.width(), height);
        const QString text = QFontMetricsF(font, device).elidedText(m_title, Qt::ElideRight, headerRect.width());
        painter->drawText(headerRect, (leftHandPage ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignBottom, text);
        painter->drawLine(QPointF(content.left(), content.top() - 2.5 * mm),
                          QPointF(content.right(), content.top() - 2.5 * mm));
    }

    QFont footerFont = m_document->defaultFont();
    footerFont.setPointSizeF(kFooterPointSize);
    painter->setFont(footerFont);
    const QFontMetricsF metrics(footerFont, device);
    double top = content.bottom() + 4 * mm;
    if(m_settings.pageNumbers){
        const QString number = QObject::tr("%1 / %2").arg(page).arg(pages);
        const double numberWidth = metrics.horizontalAdvance(number) + 2 * mm;
        const QRectF numberRect(content.left(), top, content.width(), metrics.height());
        painter->drawText(numberRect, outside | Qt::AlignTop, number);
        if(!m_bibliography.isEmpty()){
            // Bibliography beside the page number, wrapped to at most three lines.
            QRectF textRect(content.left(), top, content.width() - numberWidth, metrics.height() * 3);
            if(leftHandPage)
                textRect.moveLeft(content.left() + numberWidth);
            painter->drawText(textRect, (leftHandPage ? Qt::AlignRight : Qt::AlignLeft) | Qt::TextWordWrap,
                              m_bibliography);
        }
    } else if(!m_bibliography.isEmpty()){
        painter->drawText(QRectF(content.left(), top, content.width(), metrics.height() * 3),
                          Qt::AlignHCenter | Qt::TextWordWrap, m_bibliography);
    }
    painter->restore();
}

void DocumentPrinter::configurePrinter(QPrinter *printer, const PrintSettings &settings)
{
    if(!settings.printerName.isEmpty() && printer->outputFormat() == QPrinter::NativeFormat)
        printer->setPrinterName(settings.printerName);
    printer->setFullPage(true);     // painter origin = paper corner; margins are drawn by us
    printer->setPageSize(settings.pageSize);
    printer->setPageOrientation(settings.orientation);
    switch(settings.duplex){
    case PrintSettings::Duplex::None:      printer->setDuplex(QPrinter::DuplexNone); break;
    case PrintSettings::Duplex::LongEdge:  printer->setDuplex(QPrinter::DuplexLongSide); break;
    case PrintSettings::Duplex::ShortEdge: printer->setDuplex(QPrinter::DuplexShortSide); break;
    }
    printer->setCopyCount(qMax(1, settings.copies));
    printer->setCollateCopies(settings.collate);
    printer->setColorMode(settings.colorMode == PrintSettings::ColorMode::Color ? QPrinter::Color
                                                                                : QPrinter::GrayScale);
}

bool DocumentPrinter::print(QPagedPaintDevice *device, QString *error)
{
    if(!m_settings.isValid()){
        if(error)
            *error = QObject::tr("The margins are larger than the paper.");
        return false;
    }
    if(auto *printer = dynamic_cast<QPrinter *>(device))
        configurePrinter(printer, m_settings);
    else
        device->setPageLayout(m_settings.fullPageLayout());

    const int pages = pageCount(device);
    QPainter painter;
    if(!painter.begin(device)){
        if(error)
            *error = QObject::tr("The printer could not be started.");
        return false;
    }
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);
    bool first = true;
    for(int page = 1; page <= pages; ++page){
        if(!m_settings.includesPage(page))
            continue;
        if(!first)
            device->newPage();
        paintPage(&painter, device, page);
        first = false;
    }
    painter.end();
    if(first){
        if(error)
            *error = QObject::tr("The selected page range contains no pages.");
        return false;
    }
    return true;
}

void DocumentPrinter::applyColorMode(QTextDocument *document, PrintSettings::ColorMode mode)
{
    if(mode == PrintSettings::ColorMode::Color)
        return;
    const bool blackWhite = mode == PrintSettings::ColorMode::BlackWhite;
    auto brush = [mode](const QBrush &brush){
        QBrush mapped = brush;
        mapped.setColor(PrintSettings::mapColor(brush.color(), mode));
        return mapped;
    };

    QTextCursor cursor(document);
    cursor.beginEditBlock();
    for(QTextBlock block = document->begin(); block.isValid(); block = block.next()){
        QTextBlockFormat blockFormat = block.blockFormat();
        if(blockFormat.hasProperty(QTextFormat::BackgroundBrush)){
            if(blackWhite)
                blockFormat.clearBackground();
            else
                blockFormat.setBackground(brush(blockFormat.background()));
            QTextCursor(block).setBlockFormat(blockFormat);
        }
        for(auto it = block.begin(); !it.atEnd(); ++it){
            const QTextFragment fragment = it.fragment();
            QTextCharFormat format = fragment.charFormat();
            bool changed = false;
            if(format.hasProperty(QTextFormat::ForegroundBrush)
               && format.foreground().style() != Qt::NoBrush){
                format.setForeground(brush(format.foreground()));
                changed = true;
            }
            if(format.hasProperty(QTextFormat::BackgroundBrush)){
                if(blackWhite)
                    format.clearBackground();
                else
                    format.setBackground(brush(format.background()));
                changed = true;
            }
            if(format.hasProperty(QTextFormat::TextUnderlineColor)){
                format.setUnderlineColor(PrintSettings::mapColor(format.underlineColor(), mode));
                changed = true;
            }
            if(!changed)
                continue;
            QTextCursor range(document);
            range.setPosition(fragment.position());
            range.setPosition(fragment.position() + fragment.length(), QTextCursor::KeepAnchor);
            range.setCharFormat(format);
        }
    }
    cursor.endEditBlock();
    document->setModified(false);
}

bool DocumentPrinter::exportPdf(const QTextDocument *document, const PrintSettings &settings,
                                const QString &title, const QString &bibliography,
                                const QString &fileName, QString *error)
{
    QPdfWriter writer(fileName);
    writer.setResolution(1200);     // same as QPrinter::HighResolution (preview)
    writer.setTitle(title);
    writer.setCreator(QStringLiteral("Emmeth"));
    writer.setPageLayout(settings.fullPageLayout());
    PrintSettings pdfSettings = settings;
    pdfSettings.fromPage = pdfSettings.toPage = 0;      // a file contains all pages
    DocumentPrinter printer(document, pdfSettings, title, bibliography);
    return printer.print(&writer, error);
}
