/*********************************
 *
 * printdialog.h
 *
 * Print and export dialog for bible windows and notes/documents:
 * content range (bible: book, chapters, verses, selected verses;
 * documents: whole document or selection), page setup (paper,
 * orientation, margins, gutter, facing pages, scale, header/footer
 * with bibliography), printer (printer, properties, copies, duplex,
 * colour, pages), live preview, printing, saving (PDF, DOCX, ODT,
 * RTF, HTML, TXT), clipboard and "Send to Word".
 *
 **********************************/
#ifndef PRINTDIALOG_H
#define PRINTDIALOG_H

#include "biblepassage.h"
#include "documentexporter.h"
#include "printsettings.h"
#include "resourceregistry.h"
#include "xmlreader.h"
#include "wordbridge.h"

#include <QDialog>
#include <QHash>
#include <QPointer>

#include <memory>

class BibleWindow;
class QButtonGroup;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPrintPreviewWidget;
class QPrinter;
class QPushButton;
class QRadioButton;
class QSpinBox;
class QTextDocument;
class QTimer;

class PrintDialog : public QDialog
{
    Q_OBJECT

public:
    /** Bible passage: book and current chapter preselected (selected verses if text is selected). */
    explicit PrintDialog(BibleWindow *bible, QWidget *parent = nullptr);
    /** Notes and documents: whole document or selection. */
    PrintDialog(const QTextDocument *document, const QString &title, int selectionStart,
                int selectionEnd, QWidget *parent = nullptr);
    ~PrintDialog() override;

    bool isBible() const;

    /** Current settings from the widgets. */
    PrintSettings settings() const;
    void setSettings(const PrintSettings &settings);

    /** Document for the current choices (nullptr + error if the range is invalid). */
    std::unique_ptr<QTextDocument> buildDocument(QString *error = nullptr);
    QString title() const;
    /** Bibliography printed in the footer (empty if switched off). */
    QString bibliography() const;
    /** Default bibliography of the resource (from its metadata). */
    QString defaultBibliography() const;

    /** Number of pages of the preview. */
    int pageCount();
    QString statusText() const;

public slots:
    bool print();
    bool saveAs(const QString &fileName = QString());
    bool copyToClipboard();
    bool sendToWord();
    void updatePreview();

private slots:
    void schedulePreview();
    void bookChanged();
    void chapterRangeChanged();
    void verseChapterChanged();
    void rangeKindChanged();
    void duplexChanged();
    void showPrinterProperties();
    void wordFinished(WordBridge::Result result, const QString &message);
    void paintPreview(QPrinter *printer);

protected:
    void done(int result) override;

private:
    void buildUi();
    QWidget *createContentGroup();
    QWidget *createPageGroup();
    QWidget *createPrinterGroup();
    void populatePrinters();
    void loadSettings();
    void storeSettings();
    void setStatus(const QString &text, bool error = false);
    const QTextDocument *bookDocument(const QString &bookKey, QString *error = nullptr);
    BiblePassage::Source passageSource() const;
    BiblePassage::Range passageRange() const;
    DocumentExporter::Content content(const QTextDocument *document) const;
    QString bibliographyKey() const;

    // Source
    QPointer<BibleWindow> m_bible;
    BibleResource m_resource;
    xmlReader::Format m_format = xmlReader::Format::Unknown;
    QList<BibleBook> m_books;
    QString m_currentBookKey;
    const QTextDocument *m_document = nullptr;      // notes
    QString m_documentTitle;
    int m_selectionStart = -1;
    int m_selectionEnd = -1;
    struct CachedBook { std::unique_ptr<QTextDocument> document; RenderedBook rendered; };
    QHash<QString, std::shared_ptr<CachedBook>> m_bookCache;

    // Content widgets
    QComboBox *m_book = nullptr;
    QRadioButton *m_rangeBook = nullptr;
    QRadioButton *m_rangeChapters = nullptr;
    QRadioButton *m_rangeVerses = nullptr;
    QRadioButton *m_rangeSelection = nullptr;
    QRadioButton *m_rangeDocument = nullptr;
    QComboBox *m_chapterFrom = nullptr;
    QComboBox *m_chapterTo = nullptr;
    QComboBox *m_verseChapter = nullptr;
    QSpinBox *m_verseFrom = nullptr;
    QSpinBox *m_verseTo = nullptr;
    QCheckBox *m_verseNumbers = nullptr;
    QCheckBox *m_chapterHeadings = nullptr;
    QCheckBox *m_titleLine = nullptr;
    QCheckBox *m_printBibliography = nullptr;
    QLineEdit *m_bibliography = nullptr;

    // Page widgets
    QComboBox *m_paperSize = nullptr;
    QRadioButton *m_portrait = nullptr;
    QRadioButton *m_landscape = nullptr;
    QDoubleSpinBox *m_marginTop = nullptr;
    QDoubleSpinBox *m_marginBottom = nullptr;
    QDoubleSpinBox *m_marginInner = nullptr;
    QDoubleSpinBox *m_marginOuter = nullptr;
    QDoubleSpinBox *m_gutter = nullptr;
    QComboBox *m_gutterPosition = nullptr;
    QCheckBox *m_mirrorMargins = nullptr;
    QSpinBox *m_scale = nullptr;
    QCheckBox *m_header = nullptr;
    QCheckBox *m_pageNumbers = nullptr;

    // Printer widgets
    QComboBox *m_printer = nullptr;
    QPushButton *m_printerProperties = nullptr;
    QSpinBox *m_copies = nullptr;
    QCheckBox *m_collate = nullptr;
    QComboBox *m_duplex = nullptr;
    QComboBox *m_colorMode = nullptr;
    QRadioButton *m_pagesAll = nullptr;
    QRadioButton *m_pagesRange = nullptr;
    QSpinBox *m_pageFrom = nullptr;
    QSpinBox *m_pageTo = nullptr;

    // Preview and actions
    QPrintPreviewWidget *m_preview = nullptr;
    std::unique_ptr<QPrinter> m_previewPrinter;
    QLabel *m_pageCount = nullptr;
    QLabel *m_status = nullptr;
    QPushButton *m_printButton = nullptr;
    QPushButton *m_saveButton = nullptr;
    QPushButton *m_clipboardButton = nullptr;
    QPushButton *m_wordButton = nullptr;
    QTimer *m_previewTimer = nullptr;
    WordBridge *m_word = nullptr;
    std::unique_ptr<QTextDocument> m_previewDocument;
    QString m_previewError;
    int m_lastPageCount = 0;
};

#endif // PRINTDIALOG_H
