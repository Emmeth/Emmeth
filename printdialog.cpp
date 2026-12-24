/*********************************
 *
 * printdialog.cpp
 *
 **********************************/
#include "printdialog.h"
#include "biblewindow.h"
#include "documentprinter.h"
#include "iconmanager.h"
#include "pathmanager.h"

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMimeData>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSettings>
#include <QSpinBox>
#include <QSplitter>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>
#include <QtPrintSupport/QPrintDialog>
#include <QtPrintSupport/QPrintPreviewWidget>
#include <QtPrintSupport/QPrinter>
#include <QtPrintSupport/QPrinterInfo>

namespace {

const QList<QPageSize::PageSizeId> kPaperSizes = {
    QPageSize::A4, QPageSize::A5, QPageSize::A3, QPageSize::B5, QPageSize::A6,
    QPageSize::Letter, QPageSize::Legal, QPageSize::Executive, QPageSize::Tabloid,
};

QDoubleSpinBox *millimetreSpin(QWidget *parent, const QString &name, double maximum = 80.0)
{
    auto *spin = new QDoubleSpinBox(parent);
    spin->setObjectName(name);
    spin->setRange(0.0, maximum);
    spin->setDecimals(1);
    spin->setSingleStep(1.0);
    spin->setSuffix(QObject::tr(" mm"));
    return spin;
}

QString lastExportFormatKey()
{
    return QStringLiteral("print/lastExportFormat");
}

} // namespace

// =============================================================== setup

PrintDialog::PrintDialog(BibleWindow *bible, QWidget *parent)
    : QDialog(parent), m_bible(bible)
{
    m_resource = bible->resource();
    m_format = xmlReader::formatFromName(m_resource.format);
    m_books = bible->books();
    m_currentBookKey = bible->currentBookKey();
    const QTextCursor cursor = bible->textView()->textCursor();
    if(cursor.hasSelection()){
        m_selectionStart = cursor.selectionStart();
        m_selectionEnd = cursor.selectionEnd();
    }
    setWindowTitle(tr("Print %1").arg(m_resource.displayName()));
    buildUi();

    // Preselect the current passage.
    m_book->setCurrentIndex(qMax(0, m_book->findData(m_currentBookKey)));
    bookChanged();
    const int chapter = qMax(1, bible->currentChapter());
    m_chapterFrom->setCurrentIndex(chapter - 1);
    m_chapterTo->setCurrentIndex(chapter - 1);
    m_verseChapter->setCurrentIndex(chapter - 1);
    verseChapterChanged();
    m_verseFrom->setValue(qMax(1, bible->currentVerse()));
    m_verseTo->setValue(qMax(1, bible->currentVerse()));
    if(m_selectionStart >= 0)
        m_rangeSelection->setChecked(true);
    else
        m_rangeChapters->setChecked(true);
    rangeKindChanged();
    updatePreview();
}

PrintDialog::PrintDialog(const QTextDocument *document, const QString &title, int selectionStart,
                         int selectionEnd, QWidget *parent)
    : QDialog(parent), m_document(document), m_documentTitle(title)
{
    if(selectionStart >= 0 && selectionEnd > selectionStart){
        m_selectionStart = selectionStart;
        m_selectionEnd = selectionEnd;
    }
    setWindowTitle(tr("Print %1").arg(title));
    buildUi();
    if(m_selectionStart >= 0)
        m_rangeSelection->setChecked(true);
    else
        m_rangeDocument->setChecked(true);
    rangeKindChanged();
    updatePreview();
}

PrintDialog::~PrintDialog() = default;

bool PrintDialog::isBible() const
{
    return m_resource.isValid();
}

void PrintDialog::buildUi()
{
    setObjectName(QStringLiteral("printDialog"));
    setSizeGripEnabled(true);

    auto *settingsPanel = new QWidget;
    auto *settingsLayout = new QVBoxLayout(settingsPanel);
    settingsLayout->addWidget(createContentGroup());
    settingsLayout->addWidget(createPageGroup());
    settingsLayout->addWidget(createPrinterGroup());
    settingsLayout->addStretch();
    auto *scroll = new QScrollArea;
    scroll->setWidget(settingsPanel);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setMinimumWidth(settingsPanel->sizeHint().width() + 24);

    // Preview
    m_previewPrinter = std::make_unique<QPrinter>(QPrinter::HighResolution);
    m_previewPrinter->setOutputFormat(QPrinter::PdfFormat);     // never talks to a real printer
    m_preview = new QPrintPreviewWidget(m_previewPrinter.get(), this);
    m_preview->setObjectName(QStringLiteral("preview"));
    m_preview->setViewMode(QPrintPreviewWidget::SinglePageView);
    m_preview->setZoomMode(QPrintPreviewWidget::FitInView);
    connect(m_preview, &QPrintPreviewWidget::paintRequested, this, &PrintDialog::paintPreview);

    auto *previewBar = new QHBoxLayout;
    auto *previous = new QPushButton(IconManager::instance()->icon(QStringLiteral("chevron-left")), QString());
    previous->setToolTip(tr("Previous page"));
    auto *next = new QPushButton(IconManager::instance()->icon(QStringLiteral("chevron-right")), QString());
    next->setToolTip(tr("Next page"));
    auto *facing = new QCheckBox(tr("Facing pages"));
    facing->setObjectName(QStringLiteral("previewFacing"));
    m_pageCount = new QLabel;
    m_pageCount->setObjectName(QStringLiteral("pageCountLabel"));
    previewBar->addWidget(previous);
    previewBar->addWidget(next);
    previewBar->addWidget(m_pageCount);
    previewBar->addStretch();
    previewBar->addWidget(facing);
    connect(previous, &QPushButton::clicked, this, [this]{
        m_preview->setCurrentPage(m_preview->currentPage() - 1); });
    connect(next, &QPushButton::clicked, this, [this]{
        m_preview->setCurrentPage(m_preview->currentPage() + 1); });
    connect(facing, &QCheckBox::toggled, this, [this](bool on){
        m_preview->setViewMode(on ? QPrintPreviewWidget::FacingPagesView : QPrintPreviewWidget::SinglePageView);
        m_preview->setZoomMode(QPrintPreviewWidget::FitInView);
    });

    auto *previewPanel = new QWidget;
    auto *previewLayout = new QVBoxLayout(previewPanel);
    previewLayout->setContentsMargins(0, 0, 0, 0);
    previewLayout->addLayout(previewBar);
    previewLayout->addWidget(m_preview, 1);

    auto *splitter = new QSplitter;
    splitter->addWidget(scroll);
    splitter->addWidget(previewPanel);
    splitter->setStretchFactor(1, 1);

    // Actions
    m_status = new QLabel;
    m_status->setObjectName(QStringLiteral("statusLabel"));
    m_status->setWordWrap(true);
    m_clipboardButton = new QPushButton(IconManager::instance()->icon(QStringLiteral("copy")), tr("&Copy"));
    m_clipboardButton->setObjectName(QStringLiteral("clipboardButton"));
    m_clipboardButton->setToolTip(tr("Copy the formatted text to the clipboard"));
    m_saveButton = new QPushButton(IconManager::instance()->icon(QStringLiteral("save")), tr("&Save As\u2026"));
    m_saveButton->setObjectName(QStringLiteral("saveButton"));
    m_saveButton->setToolTip(tr("Save as PDF, Word, OpenDocument, RTF, HTML or text"));
    m_wordButton = new QPushButton(tr("Send to &Word"));
    m_wordButton->setObjectName(QStringLiteral("wordButton"));
    m_wordButton->setToolTip(WordBridge::isWordInstalled()
        ? tr("Insert at the cursor of the open Word document (or open a new one)")
        : tr("Microsoft Word is not installed: opens the document with the default application"));
    m_printButton = new QPushButton(IconManager::instance()->icon(QStringLiteral("printer")), tr("&Print"));
    m_printButton->setObjectName(QStringLiteral("printButton"));
    m_printButton->setDefault(true);
    auto *close = new QPushButton(tr("Close"));
    close->setObjectName(QStringLiteral("closeButton"));

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_clipboardButton);
    buttons->addWidget(m_saveButton);
    buttons->addWidget(m_wordButton);
    buttons->addWidget(m_status, 1);
    buttons->addWidget(close);
    buttons->addWidget(m_printButton);

    connect(m_clipboardButton, &QPushButton::clicked, this, &PrintDialog::copyToClipboard);
    connect(m_saveButton, &QPushButton::clicked, this, [this]{ saveAs(); });
    connect(m_wordButton, &QPushButton::clicked, this, &PrintDialog::sendToWord);
    connect(m_printButton, &QPushButton::clicked, this, &PrintDialog::print);
    connect(close, &QPushButton::clicked, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(splitter, 1);
    layout->addLayout(buttons);

    m_word = new WordBridge(this);
    connect(m_word, &WordBridge::finished, this, &PrintDialog::wordFinished);

    m_previewTimer = new QTimer(this);
    m_previewTimer->setSingleShot(true);
    m_previewTimer->setInterval(200);
    connect(m_previewTimer, &QTimer::timeout, this, &PrintDialog::updatePreview);

    loadSettings();

    // Any change refreshes the preview.
    for(QComboBox *combo : findChildren<QComboBox *>())
        if(combo != m_book && combo != m_verseChapter && combo != m_chapterFrom && combo != m_chapterTo)
            connect(combo, &QComboBox::currentIndexChanged, this, &PrintDialog::schedulePreview);
    for(QAbstractButton *button : settingsPanel->findChildren<QAbstractButton *>())
        if(button != m_printerProperties)
            connect(button, &QAbstractButton::toggled, this, &PrintDialog::schedulePreview);
    for(QDoubleSpinBox *spin : findChildren<QDoubleSpinBox *>())
        connect(spin, &QDoubleSpinBox::valueChanged, this, &PrintDialog::schedulePreview);
    for(QSpinBox *spin : findChildren<QSpinBox *>())
        connect(spin, &QSpinBox::valueChanged, this, &PrintDialog::schedulePreview);
    connect(m_bibliography, &QLineEdit::textChanged, this, &PrintDialog::schedulePreview);

    resize(1180, 780);
}

QWidget *PrintDialog::createContentGroup()
{
    auto *group = new QGroupBox(tr("Content"));
    auto *layout = new QGridLayout(group);
    int row = 0;
    auto *rangeGroup = new QButtonGroup(group);

    if(isBible()){
        auto *resource = new QLabel(m_resource.displayName());
        resource->setWordWrap(true);
        layout->addWidget(new QLabel(tr("Bible:")), row, 0);
        layout->addWidget(resource, row++, 1, 1, 4);

        m_book = new QComboBox;
        m_book->setObjectName(QStringLiteral("bookCombo"));
        for(const BibleBook &book : std::as_const(m_books))
            m_book->addItem(book.name, book.key);
        layout->addWidget(new QLabel(tr("Book:")), row, 0);
        layout->addWidget(m_book, row++, 1, 1, 4);

        m_rangeBook = new QRadioButton(tr("Whole book"));
        m_rangeBook->setObjectName(QStringLiteral("rangeBook"));
        layout->addWidget(m_rangeBook, row++, 0, 1, 5);

        m_rangeChapters = new QRadioButton(tr("Chapters"));
        m_rangeChapters->setObjectName(QStringLiteral("rangeChapters"));
        m_chapterFrom = new QComboBox;
        m_chapterFrom->setObjectName(QStringLiteral("chapterFrom"));
        m_chapterTo = new QComboBox;
        m_chapterTo->setObjectName(QStringLiteral("chapterTo"));
        layout->addWidget(m_rangeChapters, row, 0);
        layout->addWidget(m_chapterFrom, row, 1);
        layout->addWidget(new QLabel(tr("to")), row, 2);
        layout->addWidget(m_chapterTo, row++, 3);

        m_rangeVerses = new QRadioButton(tr("Verses"));
        m_rangeVerses->setObjectName(QStringLiteral("rangeVerses"));
        m_verseChapter = new QComboBox;
        m_verseChapter->setObjectName(QStringLiteral("verseChapter"));
        m_verseChapter->setToolTip(tr("Chapter"));
        m_verseFrom = new QSpinBox;
        m_verseFrom->setObjectName(QStringLiteral("verseFrom"));
        m_verseTo = new QSpinBox;
        m_verseTo->setObjectName(QStringLiteral("verseTo"));
        auto *verses = new QHBoxLayout;
        verses->addWidget(m_verseFrom);
        verses->addWidget(new QLabel(tr("to")));
        verses->addWidget(m_verseTo);
        layout->addWidget(m_rangeVerses, row, 0);
        layout->addWidget(m_verseChapter, row, 1);
        layout->addWidget(new QLabel(QStringLiteral(":")), row, 2);
        layout->addLayout(verses, row++, 3, 1, 2);

        m_rangeSelection = new QRadioButton(tr("Selected verses"));
        m_rangeSelection->setObjectName(QStringLiteral("rangeSelection"));
        m_rangeSelection->setEnabled(m_selectionStart >= 0);
        m_rangeSelection->setToolTip(m_selectionStart >= 0
            ? tr("The verses touched by the selection in the bible window")
            : tr("Select text in the bible window first"));
        layout->addWidget(m_rangeSelection, row++, 0, 1, 5);

        for(QRadioButton *radio : {m_rangeBook, m_rangeChapters, m_rangeVerses, m_rangeSelection})
            rangeGroup->addButton(radio);

        m_verseNumbers = new QCheckBox(tr("Verse numbers"));
        m_verseNumbers->setObjectName(QStringLiteral("optVerseNumbers"));
        m_verseNumbers->setChecked(true);
        m_chapterHeadings = new QCheckBox(tr("Chapter headings"));
        m_chapterHeadings->setObjectName(QStringLiteral("optChapterHeadings"));
        m_chapterHeadings->setChecked(true);
        layout->addWidget(m_verseNumbers, row, 0, 1, 2);
        layout->addWidget(m_chapterHeadings, row++, 2, 1, 3);

        connect(m_book, &QComboBox::currentIndexChanged, this, &PrintDialog::bookChanged);
        connect(m_chapterFrom, &QComboBox::currentIndexChanged, this, &PrintDialog::chapterRangeChanged);
        connect(m_chapterTo, &QComboBox::currentIndexChanged, this, &PrintDialog::chapterRangeChanged);
        connect(m_verseChapter, &QComboBox::currentIndexChanged, this, &PrintDialog::verseChapterChanged);
        connect(m_verseFrom, &QSpinBox::valueChanged, this, [this](int value){
            if(m_verseTo->value() < value) m_verseTo->setValue(value); });
        connect(m_verseTo, &QSpinBox::valueChanged, this, [this](int value){
            if(m_verseFrom->value() > value) m_verseFrom->setValue(value); });
    } else {
        m_rangeDocument = new QRadioButton(tr("Whole document"));
        m_rangeDocument->setObjectName(QStringLiteral("rangeDocument"));
        m_rangeSelection = new QRadioButton(tr("Selection"));
        m_rangeSelection->setObjectName(QStringLiteral("rangeSelection"));
        m_rangeSelection->setEnabled(m_selectionStart >= 0);
        rangeGroup->addButton(m_rangeDocument);
        rangeGroup->addButton(m_rangeSelection);
        layout->addWidget(m_rangeDocument, row++, 0, 1, 5);
        layout->addWidget(m_rangeSelection, row++, 0, 1, 5);
    }
    connect(rangeGroup, &QButtonGroup::buttonToggled, this, [this](QAbstractButton *, bool checked){
        if(checked) rangeKindChanged(); });

    m_titleLine = new QCheckBox(isBible() ? tr("Reference as title") : tr("Title as first line"));
    m_titleLine->setObjectName(QStringLiteral("optTitle"));
    m_titleLine->setChecked(isBible());
    layout->addWidget(m_titleLine, row++, 0, 1, 5);

    m_printBibliography = new QCheckBox(tr("Bibliography of the work in the footer"));
    m_printBibliography->setObjectName(QStringLiteral("optBibliography"));
    m_bibliography = new QLineEdit;
    m_bibliography->setObjectName(QStringLiteral("bibliographyEdit"));
    m_bibliography->setPlaceholderText(isBible() ? tr("Bibliographic reference")
                                                 : tr("Optional source or reference"));
    m_bibliography->setClearButtonEnabled(true);
    const QString stored = QSettings().value(bibliographyKey()).toString();
    m_bibliography->setText(stored.isEmpty() ? defaultBibliography() : stored);
    m_bibliography->setCursorPosition(0);
    m_bibliography->setToolTip(m_bibliography->text());
    m_printBibliography->setChecked(isBible() || !m_bibliography->text().isEmpty());
    auto *reset = new QPushButton(tr("Default"));
    reset->setObjectName(QStringLiteral("bibliographyDefault"));
    reset->setEnabled(isBible());
    connect(reset, &QPushButton::clicked, this, [this]{ m_bibliography->setText(defaultBibliography()); });
    connect(m_printBibliography, &QCheckBox::toggled, m_bibliography, &QWidget::setEnabled);
    m_bibliography->setEnabled(m_printBibliography->isChecked());
    layout->addWidget(m_printBibliography, row++, 0, 1, 5);
    layout->addWidget(m_bibliography, row, 0, 1, 4);
    layout->addWidget(reset, row++, 4);
    layout->setColumnStretch(1, 1);
    layout->setColumnStretch(3, 1);
    return group;
}

QWidget *PrintDialog::createPageGroup()
{
    auto *group = new QGroupBox(tr("Page"));
    auto *form = new QFormLayout(group);

    m_paperSize = new QComboBox;
    m_paperSize->setObjectName(QStringLiteral("paperSize"));
    for(QPageSize::PageSizeId id : kPaperSizes){
        const QPageSize size(id);
        const QSizeF mm = size.size(QPageSize::Millimeter);
        m_paperSize->addItem(QStringLiteral("%1 (%2 \u00d7 %3 mm)").arg(size.name())
                                 .arg(qRound(mm.width())).arg(qRound(mm.height())), int(id));
    }
    form->addRow(tr("Paper size:"), m_paperSize);

    m_portrait = new QRadioButton(tr("Portrait"));
    m_portrait->setObjectName(QStringLiteral("portrait"));
    m_landscape = new QRadioButton(tr("Landscape"));
    m_landscape->setObjectName(QStringLiteral("landscape"));
    auto *orientation = new QHBoxLayout;
    orientation->addWidget(m_portrait);
    orientation->addWidget(m_landscape);
    orientation->addStretch();
    form->addRow(tr("Orientation:"), orientation);

    m_marginTop = millimetreSpin(this, QStringLiteral("marginTop"));
    m_marginBottom = millimetreSpin(this, QStringLiteral("marginBottom"));
    m_marginInner = millimetreSpin(this, QStringLiteral("marginInner"));
    m_marginOuter = millimetreSpin(this, QStringLiteral("marginOuter"));
    auto *margins = new QGridLayout;
    margins->addWidget(new QLabel(tr("Top")), 0, 0);
    margins->addWidget(m_marginTop, 0, 1);
    margins->addWidget(new QLabel(tr("Bottom")), 0, 2);
    margins->addWidget(m_marginBottom, 0, 3);
    auto *innerLabel = new QLabel(tr("Left"));
    innerLabel->setObjectName(QStringLiteral("marginInnerLabel"));
    auto *outerLabel = new QLabel(tr("Right"));
    outerLabel->setObjectName(QStringLiteral("marginOuterLabel"));
    margins->addWidget(innerLabel, 1, 0);
    margins->addWidget(m_marginInner, 1, 1);
    margins->addWidget(outerLabel, 1, 2);
    margins->addWidget(m_marginOuter, 1, 3);
    form->addRow(tr("Margins:"), margins);

    m_gutter = millimetreSpin(this, QStringLiteral("gutter"), 50.0);
    m_gutter->setToolTip(tr("Additional binding margin"));
    m_gutterPosition = new QComboBox;
    m_gutterPosition->setObjectName(QStringLiteral("gutterPosition"));
    m_gutterPosition->addItem(tr("Left / inside"), int(PrintSettings::GutterPosition::Left));
    m_gutterPosition->addItem(tr("Top"), int(PrintSettings::GutterPosition::Top));
    auto *gutter = new QHBoxLayout;
    gutter->addWidget(m_gutter);
    gutter->addWidget(m_gutterPosition);
    form->addRow(tr("Gutter:"), gutter);

    m_mirrorMargins = new QCheckBox(tr("Facing pages (mirror inside/outside margins)"));
    m_mirrorMargins->setObjectName(QStringLiteral("mirrorMargins"));
    connect(m_mirrorMargins, &QCheckBox::toggled, this, [innerLabel, outerLabel](bool mirror){
        innerLabel->setText(mirror ? tr("Inside") : tr("Left"));
        outerLabel->setText(mirror ? tr("Outside") : tr("Right"));
    });
    form->addRow(QString(), m_mirrorMargins);

    m_scale = new QSpinBox;
    m_scale->setObjectName(QStringLiteral("scale"));
    m_scale->setRange(50, 200);
    m_scale->setSingleStep(5);
    m_scale->setSuffix(QStringLiteral(" %"));
    form->addRow(tr("Text size:"), m_scale);

    m_header = new QCheckBox(tr("Title in the header"));
    m_header->setObjectName(QStringLiteral("optHeader"));
    m_pageNumbers = new QCheckBox(tr("Page numbers"));
    m_pageNumbers->setObjectName(QStringLiteral("optPageNumbers"));
    auto *headerFooter = new QHBoxLayout;
    headerFooter->addWidget(m_header);
    headerFooter->addWidget(m_pageNumbers);
    headerFooter->addStretch();
    form->addRow(tr("Header/footer:"), headerFooter);

    // Applies to printing, preview, PDF and all exports.
    m_colorMode = new QComboBox;
    m_colorMode->setObjectName(QStringLiteral("colorMode"));
    for(auto mode : {PrintSettings::ColorMode::Color, PrintSettings::ColorMode::Grayscale,
                     PrintSettings::ColorMode::BlackWhite})
        m_colorMode->addItem(PrintSettings::colorModeName(mode), int(mode));
    m_colorMode->setToolTip(tr("Applies to printing, the preview, PDF and all exports"));
    form->addRow(tr("Colour:"), m_colorMode);
    return group;
}

QWidget *PrintDialog::createPrinterGroup()
{
    auto *group = new QGroupBox(tr("Printer"));
    auto *form = new QFormLayout(group);

    m_printer = new QComboBox;
    m_printer->setObjectName(QStringLiteral("printerCombo"));
    m_printerProperties = new QPushButton(tr("Properties\u2026"));
    m_printerProperties->setObjectName(QStringLiteral("printerProperties"));
    m_printerProperties->setToolTip(tr("System print dialog with all driver options"));
    connect(m_printerProperties, &QPushButton::clicked, this, &PrintDialog::showPrinterProperties);
    auto *printerRow = new QHBoxLayout;
    printerRow->addWidget(m_printer, 1);
    printerRow->addWidget(m_printerProperties);
    form->addRow(tr("Printer:"), printerRow);

    m_copies = new QSpinBox;
    m_copies->setObjectName(QStringLiteral("copies"));
    m_copies->setRange(1, 999);
    m_collate = new QCheckBox(tr("Collate"));
    m_collate->setObjectName(QStringLiteral("collate"));
    auto *copies = new QHBoxLayout;
    copies->addWidget(m_copies);
    copies->addWidget(m_collate);
    copies->addStretch();
    form->addRow(tr("Copies:"), copies);

    m_duplex = new QComboBox;
    m_duplex->setObjectName(QStringLiteral("duplex"));
    for(auto duplex : {PrintSettings::Duplex::None, PrintSettings::Duplex::LongEdge,
                       PrintSettings::Duplex::ShortEdge})
        m_duplex->addItem(PrintSettings::duplexName(duplex), int(duplex));
    connect(m_duplex, &QComboBox::currentIndexChanged, this, &PrintDialog::duplexChanged);
    form->addRow(tr("Two-sided:"), m_duplex);


    m_pagesAll = new QRadioButton(tr("All"));
    m_pagesAll->setObjectName(QStringLiteral("pagesAll"));
    m_pagesAll->setChecked(true);
    m_pagesRange = new QRadioButton(tr("Pages"));
    m_pagesRange->setObjectName(QStringLiteral("pagesRange"));
    m_pageFrom = new QSpinBox;
    m_pageFrom->setObjectName(QStringLiteral("pageFrom"));
    m_pageFrom->setRange(1, 9999);
    m_pageTo = new QSpinBox;
    m_pageTo->setObjectName(QStringLiteral("pageTo"));
    m_pageTo->setRange(1, 9999);
    auto *pages = new QHBoxLayout;
    pages->addWidget(m_pagesAll);
    pages->addWidget(m_pagesRange);
    pages->addWidget(m_pageFrom);
    pages->addWidget(new QLabel(tr("to")));
    pages->addWidget(m_pageTo);
    pages->addStretch();
    form->addRow(tr("Print:"), pages);
    connect(m_pagesRange, &QRadioButton::toggled, m_pageFrom, &QWidget::setEnabled);
    connect(m_pagesRange, &QRadioButton::toggled, m_pageTo, &QWidget::setEnabled);
    m_pageFrom->setEnabled(false);
    m_pageTo->setEnabled(false);

    populatePrinters();
    return group;
}

void PrintDialog::populatePrinters()
{
    const QSignalBlocker blocker(m_printer);
    m_printer->clear();
    const QString defaultName = QPrinterInfo::defaultPrinterName();
    for(const QString &name : QPrinterInfo::availablePrinterNames()){
        const QPrinterInfo info = QPrinterInfo::printerInfo(name);
        QString label = info.description().isEmpty() ? name : info.description();
        if(name == defaultName)
            label += tr(" (default)");
        m_printer->addItem(label, name);
    }
    const bool hasPrinter = m_printer->count() > 0;
    if(!hasPrinter)
        m_printer->addItem(tr("No printer installed"), QString());
    m_printer->setEnabled(hasPrinter);
    m_printerProperties->setEnabled(hasPrinter);
    const int index = m_printer->findData(defaultName);
    m_printer->setCurrentIndex(qMax(0, index));
}

// ============================================================ settings

void PrintDialog::loadSettings()
{
    setSettings(PrintSettings::load());
    if(m_printButton)
        m_printButton->setEnabled(!m_printer->currentData().toString().isEmpty());
}

void PrintDialog::setSettings(const PrintSettings &s)
{
    m_paperSize->setCurrentIndex(qMax(0, m_paperSize->findData(int(s.pageSize.id()))));
    (s.orientation == QPageLayout::Landscape ? m_landscape : m_portrait)->setChecked(true);
    m_marginTop->setValue(s.marginTop);
    m_marginBottom->setValue(s.marginBottom);
    m_marginInner->setValue(s.marginInner);
    m_marginOuter->setValue(s.marginOuter);
    m_gutter->setValue(s.gutter);
    m_gutterPosition->setCurrentIndex(m_gutterPosition->findData(int(s.gutterPosition)));
    m_mirrorMargins->setChecked(s.mirrorMargins);
    m_scale->setValue(s.scalePercent);
    m_header->setChecked(s.header);
    m_pageNumbers->setChecked(s.pageNumbers);
    if(!s.printerName.isEmpty() && m_printer->findData(s.printerName) >= 0)
        m_printer->setCurrentIndex(m_printer->findData(s.printerName));
    {
        const QSignalBlocker blocker(m_duplex);     // no automatic facing pages while loading
        m_duplex->setCurrentIndex(m_duplex->findData(int(s.duplex)));
    }
    m_copies->setValue(s.copies);
    m_collate->setChecked(s.collate);
    m_colorMode->setCurrentIndex(qMax(0, m_colorMode->findData(int(s.colorMode))));
    if(s.fromPage > 0 || s.toPage > 0){
        m_pagesRange->setChecked(true);
        m_pageFrom->setValue(qMax(1, s.fromPage));
        m_pageTo->setValue(qMax(1, s.toPage > 0 ? s.toPage : s.fromPage));
    } else {
        m_pagesAll->setChecked(true);
    }
}

PrintSettings PrintDialog::settings() const
{
    PrintSettings s;
    s.pageSize = QPageSize(QPageSize::PageSizeId(m_paperSize->currentData().toInt()));
    s.orientation = m_landscape->isChecked() ? QPageLayout::Landscape : QPageLayout::Portrait;
    s.marginTop = m_marginTop->value();
    s.marginBottom = m_marginBottom->value();
    s.marginInner = m_marginInner->value();
    s.marginOuter = m_marginOuter->value();
    s.gutter = m_gutter->value();
    s.gutterPosition = PrintSettings::GutterPosition(m_gutterPosition->currentData().toInt());
    s.mirrorMargins = m_mirrorMargins->isChecked();
    s.scalePercent = m_scale->value();
    s.header = m_header->isChecked();
    s.pageNumbers = m_pageNumbers->isChecked();
    s.printerName = m_printer->currentData().toString();
    s.duplex = PrintSettings::Duplex(m_duplex->currentData().toInt());
    s.copies = m_copies->value();
    s.collate = m_collate->isChecked();
    s.colorMode = PrintSettings::ColorMode(m_colorMode->currentData().toInt());
    if(m_pagesRange->isChecked()){
        s.fromPage = qMin(m_pageFrom->value(), m_pageTo->value());
        s.toPage = qMax(m_pageFrom->value(), m_pageTo->value());
    }
    return s;
}

void PrintDialog::storeSettings()
{
    settings().save();
    QSettings stored;
    const QString text = m_bibliography->text().trimmed();
    if(text.isEmpty() || text == defaultBibliography())
        stored.remove(bibliographyKey());
    else
        stored.setValue(bibliographyKey(), text);
}

QString PrintDialog::bibliographyKey() const
{
    return isBible() ? QStringLiteral("print/bibliography/") + QString(m_resource.id).replace(QLatin1Char('/'), QLatin1Char('_'))
                     : QStringLiteral("print/bibliography/_documents");
}

QString PrintDialog::defaultBibliography() const
{
    if(!isBible())
        return QString();
    const QString text = xmlReader::bibliography(m_resource.path, m_format);
    return text.isEmpty() ? m_resource.title + QLatin1Char('.') : text;
}

QString PrintDialog::bibliography() const
{
    return m_printBibliography->isChecked() ? m_bibliography->text().trimmed() : QString();
}

void PrintDialog::done(int result)
{
    storeSettings();
    QDialog::done(result);
}

// ============================================================= content

const QTextDocument *PrintDialog::bookDocument(const QString &bookKey, QString *error)
{
    auto it = m_bookCache.find(bookKey);
    if(it != m_bookCache.end())
        return it.value()->document.get();

    auto cached = std::make_shared<CachedBook>();
    if(m_bible && bookKey == m_bible->currentBookKey()){
        // The open window: same text and positions as the selection.
        cached->document.reset(m_bible->textView()->document()->clone());
        cached->rendered.chapters.clear();
        for(int i = 0; i < m_bible->chapterCombo()->count(); ++i)
            cached->rendered.chapters << m_bible->chapterCombo()->itemText(i);
        for(int chapter = 1; chapter <= m_bible->chapterCount(); ++chapter)
            cached->rendered.verseCounts << m_bible->verseCount(chapter);
        cached->rendered.rightToLeft = m_bible->textView()->layoutDirection() == Qt::RightToLeft;
    } else {
        cached->rendered = xmlReader::renderBook(m_resource.path, m_format, bookKey);
        if(!cached->rendered.isValid()){
            if(error)
                *error = cached->rendered.error;
            return nullptr;
        }
        cached->document = std::make_unique<QTextDocument>();
        if(m_bible)
            cached->document->setDefaultFont(m_bible->textView()->document()->defaultFont());
        cached->document->setHtml(cached->rendered.html);
    }
    const QTextDocument *document = cached->document.get();
    m_bookCache.insert(bookKey, cached);
    return document;
}

BiblePassage::Source PrintDialog::passageSource() const
{
    BiblePassage::Source source;
    source.resourceName = m_resource.abbreviation.isEmpty() ? m_resource.title : m_resource.abbreviation;
    source.bookName = m_book->currentText();
    const auto cached = m_bookCache.value(m_book->currentData().toString());
    if(cached){
        source.chapterLabels = cached->rendered.chapters;
        source.rightToLeft = cached->rendered.rightToLeft;
    }
    return source;
}

BiblePassage::Range PrintDialog::passageRange() const
{
    BiblePassage::Range range;
    if(m_rangeBook->isChecked()){
        range.kind = BiblePassage::Range::Kind::Book;
    } else if(m_rangeVerses->isChecked()){
        range.kind = BiblePassage::Range::Kind::Verses;
        range.chapter = m_verseChapter->currentIndex() + 1;
        range.verseFrom = m_verseFrom->value();
        range.verseTo = m_verseTo->value();
    } else if(m_rangeSelection->isChecked()){
        range.kind = BiblePassage::Range::Kind::Selection;
        range.selectionStart = m_selectionStart;
        range.selectionEnd = m_selectionEnd;
    } else {
        range.kind = BiblePassage::Range::Kind::Chapters;
        range.chapterFrom = m_chapterFrom->currentIndex() + 1;
        range.chapterTo = m_chapterTo->currentIndex() + 1;
    }
    return range;
}

std::unique_ptr<QTextDocument> PrintDialog::buildDocument(QString *error)
{
    if(isBible()){
        const QString key = m_book->currentData().toString();
        const QTextDocument *book = bookDocument(key, error);
        if(!book)
            return nullptr;
        BiblePassage::Options options;
        options.verseNumbers = m_verseNumbers->isChecked();
        options.chapterHeadings = m_chapterHeadings->isChecked();
        options.title = m_titleLine->isChecked();
        return BiblePassage::extract(book, passageSource(), passageRange(), options, error);
    }

    if(!m_document){
        if(error)
            *error = tr("The document is no longer available.");
        return nullptr;
    }
    std::unique_ptr<QTextDocument> document;
    if(m_rangeSelection->isChecked() && m_selectionStart >= 0){
        QTextCursor cursor(const_cast<QTextDocument *>(m_document));
        cursor.setPosition(qMin(m_selectionStart, m_document->characterCount() - 1));
        cursor.setPosition(qMin(m_selectionEnd, m_document->characterCount() - 1), QTextCursor::KeepAnchor);
        document = std::make_unique<QTextDocument>();
        document->setDefaultFont(m_document->defaultFont());
        QTextCursor(document.get()).insertFragment(cursor.selection());
    } else {
        document.reset(m_document->clone());
    }
    if(m_titleLine->isChecked() && !m_documentTitle.isEmpty()){
        QTextCursor cursor(document.get());
        cursor.movePosition(QTextCursor::Start);
        QTextBlockFormat block;
        block.setBottomMargin(8);
        QTextCharFormat format;
        format.setFontWeight(QFont::Bold);
        format.setFontPointSize(14);
        cursor.insertBlock(block, format);
        cursor.movePosition(QTextCursor::Start);
        cursor.insertText(m_documentTitle, format);
    }
    return document;
}

QString PrintDialog::title() const
{
    if(!isBible())
        return m_documentTitle;
    const auto cached = m_bookCache.value(m_book->currentData().toString());
    if(!cached)
        return m_resource.displayName();
    const QString reference = BiblePassage::reference(cached->document.get(), passageSource(), passageRange());
    const QString name = m_resource.abbreviation.isEmpty() ? m_resource.title : m_resource.abbreviation;
    return QStringLiteral("%1 (%2)").arg(reference, name);
}

DocumentExporter::Content PrintDialog::content(const QTextDocument *document) const
{
    DocumentExporter::Content content;
    content.document = document;
    content.title = title();
    content.bibliography = bibliography();
    content.settings = settings();
    return content;
}

// ========================================================== reactions

void PrintDialog::bookChanged()
{
    QString error;
    const QString key = m_book->currentData().toString();
    const QTextDocument *document = bookDocument(key, &error);
    const auto cached = m_bookCache.value(key);
    QStringList chapters = cached ? cached->rendered.chapters : QStringList();
    for(QComboBox *combo : {m_chapterFrom, m_chapterTo, m_verseChapter}){
        const QSignalBlocker blocker(combo);
        combo->clear();
        combo->addItems(chapters);
        combo->setCurrentIndex(chapters.isEmpty() ? -1 : 0);
    }
    if(m_chapterTo->count() > 0 && m_rangeBook && !m_rangeBook->isChecked()){
        // keep a single chapter preselected
        m_chapterTo->setCurrentIndex(0);
    }
    // A selection only refers to the book shown in the window.
    m_rangeSelection->setEnabled(m_selectionStart >= 0 && key == m_currentBookKey);
    if(m_rangeSelection->isChecked() && !m_rangeSelection->isEnabled())
        m_rangeChapters->setChecked(true);
    if(!document)
        setStatus(error, true);
    verseChapterChanged();
}

void PrintDialog::chapterRangeChanged()
{
    if(m_chapterTo->currentIndex() < m_chapterFrom->currentIndex()){
        if(sender() == m_chapterFrom)
            m_chapterTo->setCurrentIndex(m_chapterFrom->currentIndex());
        else
            m_chapterFrom->setCurrentIndex(m_chapterTo->currentIndex());
    }
    if(!m_rangeChapters->isChecked() && sender())
        m_rangeChapters->setChecked(true);
    schedulePreview();
}

void PrintDialog::verseChapterChanged()
{
    const auto cached = m_bookCache.value(m_book->currentData().toString());
    const int count = cached ? cached->rendered.verseCounts.value(m_verseChapter->currentIndex(), 1) : 1;
    for(QSpinBox *spin : {m_verseFrom, m_verseTo}){
        const QSignalBlocker blocker(spin);
        spin->setRange(1, qMax(1, count));
    }
    if(sender() == m_verseChapter && !m_rangeVerses->isChecked())
        m_rangeVerses->setChecked(true);
    schedulePreview();
}

void PrintDialog::rangeKindChanged()
{
    if(isBible()){
        m_chapterFrom->setEnabled(true);
        m_chapterTo->setEnabled(true);
    }
    schedulePreview();
}

void PrintDialog::duplexChanged()
{
    // Two-sided long-edge printing usually means a bound document.
    if(m_duplex->currentData().toInt() == int(PrintSettings::Duplex::LongEdge))
        m_mirrorMargins->setChecked(true);
}

void PrintDialog::schedulePreview()
{
    if(m_previewTimer)
        m_previewTimer->start();
}

void PrintDialog::setStatus(const QString &text, bool error)
{
    QPalette palette = m_status->palette();
    palette.setColor(QPalette::WindowText, error ? QColor(0xC0, 0x39, 0x2B)
                                                 : QWidget::palette().color(QPalette::WindowText));
    m_status->setPalette(palette);
    m_status->setProperty("error", error);
    m_status->setText(text);
}

QString PrintDialog::statusText() const
{
    return m_status->text();
}

void PrintDialog::updatePreview()
{
    if(m_previewTimer)
        m_previewTimer->stop();
    m_previewError.clear();
    m_previewDocument = buildDocument(&m_previewError);
    const PrintSettings s = settings();
    if(!m_previewDocument){
        setStatus(m_previewError, true);
    } else if(!s.isValid()){
        setStatus(tr("The margins are larger than the paper."), true);
    } else if(m_status->property("error").toBool()){
        setStatus(QString());
    }
    const bool ok = m_previewDocument && s.isValid();
    for(QPushButton *button : {m_saveButton, m_clipboardButton, m_wordButton})
        button->setEnabled(ok);
    m_printButton->setEnabled(ok && !m_printer->currentData().toString().isEmpty());
    m_preview->updatePreview();
}

void PrintDialog::paintPreview(QPrinter *printer)
{
    if(!m_previewDocument){
        m_lastPageCount = 0;
        m_pageCount->setText(m_previewError);
        return;
    }
    PrintSettings s = settings();
    if(!s.isValid())
        return;
    s.fromPage = s.toPage = 0;      // the preview shows every page
    s.copies = 1;
    DocumentPrinter documentPrinter(m_previewDocument.get(), s, title(), bibliography());
    documentPrinter.print(printer);
    m_lastPageCount = documentPrinter.pageCount(printer);
    m_pageCount->setText(tr("%n page(s)", nullptr, m_lastPageCount));
    m_pageFrom->setMaximum(qMax(1, m_lastPageCount));
    m_pageTo->setMaximum(qMax(1, m_lastPageCount));
}

int PrintDialog::pageCount()
{
    updatePreview();
    return m_lastPageCount;
}

void PrintDialog::showPrinterProperties()
{
    QPrinter printer(QPrinter::HighResolution);
    DocumentPrinter::configurePrinter(&printer, settings());
    QPrintDialog dialog(&printer, this);
    dialog.setOption(QAbstractPrintDialog::PrintToFile, false);
    dialog.setWindowTitle(tr("Printer Properties"));
    if(dialog.exec() != QDialog::Accepted)
        return;
    // Take over what the system dialog changed.
    PrintSettings s = settings();
    s.printerName = printer.printerName();
    s.copies = printer.copyCount();
    s.collate = printer.collateCopies();
    if(printer.colorMode() == QPrinter::Color)
        s.colorMode = PrintSettings::ColorMode::Color;
    else if(s.colorMode == PrintSettings::ColorMode::Color)
        s.colorMode = PrintSettings::ColorMode::Grayscale;     // keep black and white
    switch(printer.duplex()){
    case QPrinter::DuplexLongSide:  s.duplex = PrintSettings::Duplex::LongEdge; break;
    case QPrinter::DuplexShortSide: s.duplex = PrintSettings::Duplex::ShortEdge; break;
    default:                        s.duplex = PrintSettings::Duplex::None; break;
    }
    const QPageLayout layout = printer.pageLayout();
    if(m_paperSize->findData(int(layout.pageSize().id())) >= 0)
        s.pageSize = layout.pageSize();
    s.orientation = layout.orientation();
    s.fromPage = printer.fromPage();
    s.toPage = printer.toPage();
    setSettings(s);
    if(m_printer->findData(s.printerName) < 0){
        m_printer->addItem(s.printerName, s.printerName);
        m_printer->setCurrentIndex(m_printer->count() - 1);
    }
    schedulePreview();
}

// ============================================================= actions

bool PrintDialog::print()
{
    QString error;
    std::unique_ptr<QTextDocument> document = buildDocument(&error);
    if(!document){
        setStatus(error, true);
        return false;
    }
    const PrintSettings s = settings();
    if(s.printerName.isEmpty()){
        setStatus(tr("No printer is installed. Use \u201cSave As\u2026\u201d to create a PDF."), true);
        return false;
    }
    QPrinter printer(QPrinter::HighResolution);
    printer.setDocName(title());
    DocumentPrinter documentPrinter(document.get(), s, title(), bibliography());
    if(!documentPrinter.print(&printer, &error)){
        setStatus(error, true);
        return false;
    }
    storeSettings();
    setStatus(tr("Sent to %1.").arg(m_printer->currentText()));
    accept();
    return true;
}

bool PrintDialog::saveAs(const QString &requestedFile)
{
    QString error;
    std::unique_ptr<QTextDocument> document = buildDocument(&error);
    if(!document){
        setStatus(error, true);
        return false;
    }

    QString fileName = requestedFile;
    DocumentExporter::Format format = DocumentExporter::Format::Pdf;
    if(fileName.isEmpty()){
        QSettings stored;
        QString selectedFilter = stored.value(lastExportFormatKey()).toString();
        if(!DocumentExporter::formatForFilter(selectedFilter, &format))
            selectedFilter = DocumentExporter::filter(format);
        QString name = title();
        name.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|]")), QStringLiteral(" "));
        const QString suggestion = QDir(PathManager::lastDirectory(PathManager::Role::Export))
                                       .filePath(name.simplified() + QLatin1Char('.') + DocumentExporter::suffix(format));
        fileName = QFileDialog::getSaveFileName(this, tr("Save As"), suggestion, DocumentExporter::filters(),
                                                &selectedFilter);
        if(fileName.isEmpty())
            return false;       // cancelled: nothing changes
        DocumentExporter::formatForFilter(selectedFilter, &format);
        if(QFileInfo(fileName).suffix().isEmpty())
            fileName += QLatin1Char('.') + DocumentExporter::suffix(format);
        stored.setValue(lastExportFormatKey(), selectedFilter);
    }
    DocumentExporter::Format byName;
    if(DocumentExporter::formatForPath(fileName, &byName))
        format = byName;
    else if(!requestedFile.isEmpty()){
        setStatus(tr("Unknown file type: %1").arg(QFileInfo(fileName).suffix()), true);
        return false;
    }

    if(!DocumentExporter::exportTo(content(document.get()), fileName, format, &error)){
        setStatus(tr("Saving failed: %1").arg(error), true);
        return false;
    }
    PathManager::rememberFile(PathManager::Role::Export, fileName);
    storeSettings();
    setStatus(tr("Saved as %1.").arg(QDir::toNativeSeparators(fileName)));
    return true;
}

bool PrintDialog::copyToClipboard()
{
    QString error;
    std::unique_ptr<QTextDocument> document = buildDocument(&error);
    if(!document){
        setStatus(error, true);
        return false;
    }
    QApplication::clipboard()->setMimeData(DocumentExporter::mimeData(content(document.get())));
    setStatus(tr("Copied to the clipboard."));
    return true;
}

bool PrintDialog::sendToWord()
{
    QString error;
    std::unique_ptr<QTextDocument> document = buildDocument(&error);
    if(!document){
        setStatus(error, true);
        return false;
    }
    if(!m_word->send(content(document.get()), &error)){
        setStatus(error, true);
        return false;
    }
    m_wordButton->setEnabled(false);
    setStatus(tr("Sending to Word\u2026"));
    storeSettings();
    return true;
}

void PrintDialog::wordFinished(WordBridge::Result result, const QString &message)
{
    m_wordButton->setEnabled(true);
    setStatus(message, result == WordBridge::Result::Failed);
}
