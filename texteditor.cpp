/*********************************
 *
 * texteditor.cpp
 *
 * (C) Benjamin Schnabel, 2016
 *
 * LGPL
 *
 * The Texteditor class.
 *
 **********************************/

#include "texteditor.h"
#include "pathmanager.h"
#include "documentio.h"
#include "documentexporter.h"
#include "zoomcontroller.h"
#include <QDir>
#include <QShortcut>
#include <QSignalBlocker>

#include <QString>
#include <QFile>
#include <QDebug>
#include <QTextStream>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QComboBox>
#include <QWidget>
#include <QSpacerItem>
#include <QTextEdit>
#include <QTextOption>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QObject>
#include <QMessageBox>
#include <QSaveFile>
#include <QAction>
#include <QFontDatabase>
#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QColorDialog>
#include <QComboBox>
#include <QFontComboBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QMenu>
#include <QMenuBar>
#include <QTextEdit>
#include <QStatusBar>
#include <QToolBar>
#include <QTextCursor>
#include <QTextDocumentWriter>
#include <QTextList>
#include <QtDebug>
#include <QCloseEvent>
#include <QMessageBox>
#include <QMimeData>
#include <QInputDialog>


TextEditor::TextEditor(QWidget *parent): QWidget(parent)
{
    //creates the GUI
    //TODO: add toolbar instead of a layout.

    //layouts
    vBoxLayout = new QVBoxLayout(this);
    hBoxLayoutActions = new QHBoxLayout(); //new HBoxLayout for Pushbuttons for Actions, frist row.
    hBoxLayoutFormat = new QHBoxLayout();  //new HBoxLayout for Pushbuttons for Formating, second row.
    hBoxLayoutFeatures = new QHBoxLayout();  //new HBoxLayout for Pushbuttons for Formating, third row. Otherwise the panel gets to long.


    //editor icons

    /* FIXME: declutter
    fonts << "Arial" << "Courier"<< "Times New Roman" << "Tahoma" << "Helvetica" << "Georgia";
    typedef void (QComboBox::*QComboStringSignal)(const QString &);
    comboFont = new QFontComboBox();
    comboFont->setEditable(true);
    comboFont->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    comboFont->setInsertPolicy(QComboBox::InsertAlphabetically);
    comboFont->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    comboFont->insertItems(0,fonts);

    typedef void (QComboBox::*QComboStringSignal)(const QString &);
    comboSize = new QComboBox();
    comboSize->setEditable(true);
    comboSize->setInsertPolicy(QComboBox::InsertAlphabetically);
    comboSize->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    comboSize->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);

    fontSizes << "8" << "9" << "10" << "11" << "12" << "14" << "16" << "18" << "20" << "22" << "24" << "26" << "28" << "36" << "48" << "72";
    comboSize->insertItems(0,fontSizes);
    */

    comboFont = new QFontComboBox();
    connect(comboFont, &QFontComboBox::textActivated,
            this, [this](const QString &family){ textFamily(family); });

    comboSize = new QComboBox();
    comboSize->setObjectName("comboSize");
    comboSize->setEditable(true);

    const QList<int> standardSizes = QFontDatabase::standardSizes();
    for(int size : standardSizes)
        comboSize->addItem(QString::number(size));
    {
        const QSignalBlocker blocker(comboSize);
        comboSize->setCurrentIndex(standardSizes.indexOf(QApplication::font().pointSize()));
    }

    connect(comboSize, &QComboBox::textActivated, this, &TextEditor::textSize);

    //Bold
    btnBold = new QPushButton();
    btnBold->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/format-text-bold.png"));
    btnBold->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    btnBold->setToolTip(tr("Bold"));
    btnBold->setCheckable(true);
    btnBold->setStatusTip(tr("bold text"));

    //Italic
    btnItalic = new QPushButton();
    btnItalic->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/format-text-italic.png"));
    btnItalic->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    btnItalic->setToolTip(tr("Italic"));
    btnItalic->setCheckable(true);

    //Underline
    btnUnderline = new QPushButton();
    btnUnderline->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/format-text-underline.png"));
    btnUnderline->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    btnUnderline->setToolTip(tr("Underline"));
    btnUnderline->setCheckable(true);

    //Strikethrough
    btnStrikethrough = new QPushButton();
    btnStrikethrough->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/format-text-strikethrough.png"));
    btnStrikethrough->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    btnStrikethrough->setToolTip(tr("Striketrough"));
    btnStrikethrough->setCheckable(true);

    //Align Left
    btnAlignLeft = new QPushButton();
    btnAlignLeft->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/format-justify-left.png"));
    btnAlignLeft->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    btnAlignLeft->setToolTip(tr("Align Left"));
    btnAlignLeft->setCheckable(true);

    //Align Center
    btnAlignCenter = new QPushButton();
    btnAlignCenter->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/format-justify-center.png"));
    btnAlignCenter->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    btnAlignCenter->setToolTip(tr("Align Center"));
    btnAlignCenter->setCheckable(true);

    //Align Fill
    btnAlignJustify = new QPushButton();
    btnAlignJustify->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/format-justify-fill.png"));
    btnAlignJustify->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    btnAlignJustify->setToolTip(tr("Align Fill"));
    btnAlignJustify->setCheckable(true);

    //Align Right
    btnAlignRight = new QPushButton();
    btnAlignRight->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/format-justify-right.png"));
    btnAlignRight->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    btnAlignRight->setToolTip(tr("Align Right"));
    btnAlignRight->setCheckable(true);

    //Direction LTR
    btnLTR = new QPushButton();
    btnLTR->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/format-text-direction-ltr.png"));
    btnLTR->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    btnLTR->setToolTip(tr("Direction LTR"));
    btnLTR->setCheckable(true);

    //Direction RTL
    btnRTL = new QPushButton();
    btnRTL->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/format-text-direction-rtl.png"));
    btnRTL->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    btnRTL->setToolTip(tr("Direction RTL"));
    btnRTL->setCheckable(true);

    //More intent
    btnIndentMore = new QPushButton();
    btnIndentMore->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/format-indent-more.png"));
    btnIndentMore->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);

    //Less intent
    btnIndentLess = new QPushButton();
    btnIndentLess->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/format-indent-less.png"));
    btnIndentLess->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);

    //Bullet List
    btnBulletList = new QPushButton();
    btnBulletList->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/view-list-compact.png"));
    btnBulletList->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    btnBulletList->setToolTip(tr("Bullet List"));
    btnBulletList->setCheckable(true);

    //Numbered List
    btnNumberedList = new QPushButton();
    btnNumberedList->setIcon(QIcon(":/icons/assets/icons/numbered-list.svg"));
    btnNumberedList->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    btnNumberedList->setToolTip(tr("Numbered List"));
    btnNumberedList->setCheckable(true);

    //Superscript
    btnSuperscript = new QPushButton(tr("X\u00B2"));
    btnSuperscript->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnSuperscript->setToolTip(tr("Superscript"));
    btnSuperscript->setCheckable(true);

    //Subscript
    btnSubscript = new QPushButton(tr("X\u2082"));
    btnSubscript->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnSubscript->setToolTip(tr("Subscript"));
    btnSubscript->setCheckable(true);

    //Small Caps
    btnSmallCaps = new QPushButton(tr("Aa"));
    btnSmallCaps->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnSmallCaps->setToolTip(tr("Small Caps"));
    btnSmallCaps->setCheckable(true);

    //Text Color
    btnTextColor = new QPushButton(tr("A"));
    btnTextColor->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnTextColor->setToolTip(tr("Text Color"));

    //Background Color
    btnBgColor = new QPushButton(tr("BG"));
    btnBgColor->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnBgColor->setToolTip(tr("Background Color"));

    //Clear Formatting
    btnClearFormat = new QPushButton();
    btnClearFormat->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/edit-clear.png"));
    btnClearFormat->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnClearFormat->setToolTip(tr("Remove Formatting"));

    //Add Link
    btnAddLink = new QPushButton();
    btnAddLink->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/insert-link.png"));
    btnAddLink->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnAddLink->setToolTip(tr("Add Link"));

    //Remove Link
    btnRemoveLink = new QPushButton();
    btnRemoveLink->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/remove.png"));
    btnRemoveLink->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnRemoveLink->setToolTip(tr("Remove Link"));

    //Heading combo
    comboHeading = new QComboBox();
    comboHeading->addItem(tr("Normal"));
    comboHeading->addItem(tr("Heading 1"));
    comboHeading->addItem(tr("Heading 2"));
    comboHeading->addItem(tr("Heading 3"));
    comboHeading->addItem(tr("Heading 4"));
    comboHeading->addItem(tr("Heading 5"));
    comboHeading->addItem(tr("Heading 6"));
    comboHeading->setToolTip(tr("Paragraph Style"));

    //Spellcheck
    btnSpellcheck = new QPushButton();
    btnSpellcheck->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/gtk-spell-check.png"));
    btnSpellcheck->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);

    //Button new file
    btnNewFile = new QPushButton();
    btnNewFile->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/document-new.png"));
    btnNewFile->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnNewFile->setToolTip(tr("New file"));

    //Button open file
    btnOpenFile = new QPushButton();
    btnOpenFile->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/document-open.png"));
    btnOpenFile->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnOpenFile->setToolTip(tr("Open file"));

    //Button save file
    btnSaveFile = new QPushButton();
    btnSaveFile->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/filesave.png"));
    btnSaveFile->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnSaveFile->setToolTip(tr("Save File"));

    //Button save as file
    btnSaveAsFile = new QPushButton();
    btnSaveAsFile->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/filesaveas.png"));
    btnSaveAsFile->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnSaveAsFile->setToolTip(tr("Save As"));

    //Button undo
    btnUndo = new QPushButton();
    btnUndo->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/edit-undo.png"));
    btnUndo->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnUndo->setToolTip(tr("Undo"));

    //Button redo
    btnRedo = new QPushButton();
    btnRedo->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/edit-redo.png"));
    btnRedo->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnRedo->setToolTip(tr("Redo"));

    //Button copy
    btnCopy = new QPushButton();
    btnCopy->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/edit-copy.png"));
    btnCopy->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnCopy->setToolTip(tr("Copy"));

    //Button cut
    btnCut = new QPushButton();
    btnCut->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/edit-cut.png"));
    btnCut->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnCut->setToolTip(tr("Cut"));

    //Button paste
    btnPaste = new QPushButton();
    btnPaste->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/edit-paste.png"));
    btnPaste->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    btnPaste->setToolTip(tr("Paste"));

    //Add first row
    hBoxLayoutActions->addWidget(btnNewFile);
    hBoxLayoutActions->addWidget(btnOpenFile);
    hBoxLayoutActions->addWidget(btnSaveFile);
    hBoxLayoutActions->addWidget(btnSaveAsFile);
    hBoxLayoutActions->addSpacing(10);
    hBoxLayoutActions->addWidget(btnUndo);
    hBoxLayoutActions->addWidget(btnRedo);
    hBoxLayoutActions->addSpacing(10);
    hBoxLayoutActions->addWidget(btnCopy);
    hBoxLayoutActions->addWidget(btnCut);
    hBoxLayoutActions->addWidget(btnPaste);
    hBoxLayoutActions->addStretch();

    //Add second row
    hBoxLayoutFormat->addWidget(comboFont);
    hBoxLayoutFormat->addWidget(comboSize);
    hBoxLayoutFormat->addWidget(comboHeading);
    hBoxLayoutFormat->addSpacing(6);
    hBoxLayoutFormat->addWidget(btnBold);
    hBoxLayoutFormat->addWidget(btnItalic);
    hBoxLayoutFormat->addWidget(btnUnderline);
    hBoxLayoutFormat->addWidget(btnStrikethrough);
    hBoxLayoutFormat->addWidget(btnSuperscript);
    hBoxLayoutFormat->addWidget(btnSubscript);
    hBoxLayoutFormat->addWidget(btnSmallCaps);
    hBoxLayoutFormat->addSpacing(6);
    hBoxLayoutFormat->addWidget(btnAlignLeft);
    hBoxLayoutFormat->addWidget(btnAlignCenter);
    hBoxLayoutFormat->addWidget(btnAlignJustify);
    hBoxLayoutFormat->addWidget(btnAlignRight);
    hBoxLayoutFormat->addWidget(btnLTR);
    hBoxLayoutFormat->addWidget(btnRTL);

    btnIndentMore->setToolTip(tr("Indent More"));
    btnIndentLess->setToolTip(tr("Indent Less"));
    btnSpellcheck->setEnabled(false);
    btnSpellcheck->setToolTip(tr("Spellcheck (not yet available)"));

    hBoxLayoutFeatures->addWidget(btnIndentMore);
    hBoxLayoutFeatures->addWidget(btnIndentLess);
    hBoxLayoutFeatures->addWidget(btnBulletList);
    hBoxLayoutFeatures->addWidget(btnNumberedList);
    hBoxLayoutFeatures->addSpacing(6);
    hBoxLayoutFeatures->addWidget(btnTextColor);
    hBoxLayoutFeatures->addWidget(btnBgColor);
    hBoxLayoutFeatures->addSpacing(6);
    hBoxLayoutFeatures->addWidget(btnClearFormat);
    hBoxLayoutFeatures->addSpacing(6);
    hBoxLayoutFeatures->addWidget(btnAddLink);
    hBoxLayoutFeatures->addWidget(btnRemoveLink);
    hBoxLayoutFeatures->addSpacing(6);
    hBoxLayoutFeatures->addWidget(btnSpellcheck);
    hBoxLayoutFeatures->addStretch();

    //add Textedit
    textEdit = new QTextEdit();
    textEdit->setAcceptRichText(true);
    textEdit->setAutoFillBackground(true);
    textEdit->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    textEdit->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    textEdit->setWordWrapMode(QTextOption::WordWrap);
    textEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    textEdit->setCursor(Qt::IBeamCursor);

    //set Font
    QFont textFont("Arial");
    textFont.setStyleHint(QFont::SansSerif);
    textEdit->setFont(textFont);
    fontChanged(textEdit->font());
    colorChanged(textEdit->textColor());
    alignmentChanged(textEdit->alignment());


    //TOD0: connect all slots

    //for TextEdit
    QObject::connect(textEdit, &QTextEdit::currentCharFormatChanged,
            this, &TextEditor::currentCharFormatChanged);
    QObject::connect(textEdit, &QTextEdit::cursorPositionChanged,
            this, &TextEditor::cursorPositionChanged);

    QObject::connect(textEdit->document(), &QTextDocument::modificationChanged,
            this, &QWidget::setWindowModified);


    //for the buttons
    QObject::connect(btnNewFile,    &QPushButton::clicked, this, &TextEditor::newFile);
    QObject::connect(btnOpenFile,   &QPushButton::clicked, this, &TextEditor::openFile);
    QObject::connect(btnSaveFile,   &QPushButton::clicked, this, &TextEditor::saveFile);
    QObject::connect(btnSaveAsFile, &QPushButton::clicked, this, &TextEditor::saveAs);
    QObject::connect(btnUndo,       &QPushButton::clicked, this, &TextEditor::undo);
    QObject::connect(btnRedo,       &QPushButton::clicked, this, &TextEditor::redo);
    QObject::connect(btnCopy,       &QPushButton::clicked, this, &TextEditor::copy);
    QObject::connect(btnCut,        &QPushButton::clicked, this, &TextEditor::cut);
    QObject::connect(btnPaste,      &QPushButton::clicked, this, &TextEditor::paste);
    QObject::connect(btnBold,       &QPushButton::clicked, this, &TextEditor::textBold);
    QObject::connect(btnItalic,     &QPushButton::clicked, this, &TextEditor::textItalic);
    QObject::connect(btnUnderline,  &QPushButton::clicked, this, &TextEditor::textUnderline);
    QObject::connect(btnStrikethrough, &QPushButton::clicked, this, &TextEditor::textStrikethrough);
    QObject::connect(btnAlignLeft,  &QPushButton::clicked, this, &TextEditor::textAlignLeft);
    QObject::connect(btnAlignCenter,&QPushButton::clicked, this, &TextEditor::textAlignCenter);
    QObject::connect(btnAlignJustify,&QPushButton::clicked, this, &TextEditor::textAlignFill);
    QObject::connect(btnAlignRight, &QPushButton::clicked, this, &TextEditor::textAlignRight);
    QObject::connect(btnLTR,        &QPushButton::clicked, this, &TextEditor::textLTR);
    QObject::connect(btnRTL,        &QPushButton::clicked, this, &TextEditor::textRTL);
    QObject::connect(btnSuperscript, &QPushButton::clicked, this, &TextEditor::textSuperscript);
    QObject::connect(btnSubscript,   &QPushButton::clicked, this, &TextEditor::textSubscript);
    QObject::connect(btnSmallCaps,   &QPushButton::clicked, this, &TextEditor::textSmallCaps);
    QObject::connect(btnTextColor,   &QPushButton::clicked, this, &TextEditor::textColor);
    QObject::connect(btnBgColor,     &QPushButton::clicked, this, &TextEditor::textBgColor);
    QObject::connect(btnClearFormat,  &QPushButton::clicked, this, &TextEditor::clearFormatting);
    QObject::connect(btnAddLink,     &QPushButton::clicked, this, &TextEditor::addLink);
    QObject::connect(btnRemoveLink,  &QPushButton::clicked, this, &TextEditor::removeLink);
    QObject::connect(btnIndentMore,  &QPushButton::clicked, this, &TextEditor::indentMore);
    QObject::connect(btnIndentLess,  &QPushButton::clicked, this, &TextEditor::indentLess);
    QObject::connect(btnBulletList,   &QPushButton::clicked, this, &TextEditor::toggleBulletList);
    QObject::connect(btnNumberedList, &QPushButton::clicked, this, &TextEditor::toggleNumberedList);
    connect(comboHeading, &QComboBox::activated, this, &TextEditor::headingChanged);

    //add all hBoxlayouts to the main layout
    vBoxLayout->addLayout(hBoxLayoutActions);
    vBoxLayout->addLayout(hBoxLayoutFormat);
    vBoxLayout->addLayout(hBoxLayoutFeatures);

    vBoxLayout->addWidget(textEdit);

    // Formatting shortcuts are local to this editor. Window wide button
    // shortcuts would become ambiguous as soon as two editors are open;
    // clipboard and undo keys are handled by QTextEdit itself.
    auto addShortcut = [this](QKeySequence::StandardKey key, QPushButton *button){
        auto *shortcut = new QShortcut(key, this);
        shortcut->setContext(Qt::WidgetWithChildrenShortcut);
        connect(shortcut, &QShortcut::activated, button, &QPushButton::click);
    };
    addShortcut(QKeySequence::Bold, btnBold);
    addShortcut(QKeySequence::Italic, btnItalic);
    addShortcut(QKeySequence::Underline, btnUnderline);

    m_baseFont = textEdit->font();
    m_zoom = new ZoomController(textEdit);

    textEdit->setFocus();
    setCurrentFileName(QString());
}


TextEditor::~TextEditor()
{
}

QTextEdit *TextEditor::editor() const
{
    return textEdit;
}

QString TextEditor::currentFile() const
{
    return fileName;
}

QFont TextEditor::baseFont() const
{
    return m_baseFont;
}

ZoomController *TextEditor::zoom() const
{
    return m_zoom;
}

QString TextEditor::read(QString fileName)
{
    QString content;
    DocumentIO::readText(fileName, &content);
    return content;
}

bool TextEditor::loadFile(const QString &path, QString *error)
{
    QString message;
    if(!DocumentIO::load(textEdit->document(), path, &message)){
        if(error)
            *error = message;
        return false;
    }
    textEdit->setDocumentTitle(QFileInfo(path).fileName());
    setCurrentFileName(path);
    m_zoom->reapply();
    return true;
}

bool TextEditor::write()
{
    return save();
}

void TextEditor::setCurrentFileName(const QString &fileName)
{
    this->fileName = fileName;
    textEdit->document()->setModified(false);

    QString shownName;
    if (fileName.isEmpty())
        shownName = tr("untitled");
    else
        shownName = QFileInfo(fileName).fileName();

    setWindowTitle(tr("%1[*]").arg(shownName));
    setWindowFilePath(fileName);
    setWindowModified(false);
}

void TextEditor::openFile(){
    if(!maybeSave())
        return;

    QString name = QFileDialog::getOpenFileName(this,
        tr("Load file"),
        PathManager::lastDirectory(PathManager::Role::DocumentOpen),
        tr("Documents (*.html *.htm *.txt *.docx *.odt);;Word Documents (*.docx);;OpenDocument Text (*.odt);;HTML Files (*.html *.htm);;Text Files (*.txt)"));

    if(name.isEmpty())
        return;     // cancelled: no path change
    PathManager::rememberFile(PathManager::Role::DocumentOpen, name);

    QString error;
    if(!loadFile(name, &error)){
        QMessageBox::warning(this, tr("Error"),
            tr("Cannot open file %1:\n%2").arg(QDir::toNativeSeparators(name), error));
    }
}

bool TextEditor::saveFile(){
    return save();
}

bool TextEditor::save()
{
    if(fileName.isEmpty() || DocumentIO::isProtectedPath(fileName))
        return saveAs();
    return saveTo(fileName);
}

bool TextEditor::saveTo(const QString &path)
{
    if(DocumentIO::isProtectedPath(path)){
        QMessageBox::warning(this, tr("Protected Resource"),
            tr("%1 belongs to a library resource and cannot be overwritten.\n"
               "Please choose a different location.").arg(QDir::toNativeSeparators(path)));
        return false;
    }

    if(DocumentIO::formatForPath(path) == DocumentIO::Format::PlainText
       && DocumentIO::hasRichFormatting(textEdit->document())){
        const auto answer = QMessageBox::question(this, tr("Format Loss"),
            tr("Saving as plain text will lose the formatting.\n"
               "Do you want to save as HTML instead?"),
            QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);
        if(answer == QMessageBox::Cancel)
            return false;
        if(answer == QMessageBox::Yes)
            return saveAs();
    }

    DocumentExporter::Format exportFmt;
    if(DocumentExporter::formatForPath(path, &exportFmt)){
        const auto ioFmt = DocumentIO::formatForPath(path);
        if(ioFmt == DocumentIO::Format::Docx || ioFmt == DocumentIO::Format::Odt
           || exportFmt == DocumentExporter::Format::Rtf
           || exportFmt == DocumentExporter::Format::Pdf){
            DocumentExporter::Content content;
            content.document = textEdit->document();
            content.title = textEdit->documentTitle();
            QString error;
            if(!DocumentExporter::exportTo(content, path, exportFmt, &error)){
                QMessageBox::warning(this, tr("Error"),
                    tr("Cannot write file %1:\n%2").arg(QDir::toNativeSeparators(path), error));
                return false;
            }
            setCurrentFileName(path);
            emit saved(path);
            return true;
        }
    }

    QString error;
    if(!DocumentIO::save(textEdit->document(), path, &error, &m_baseFont)){
        QMessageBox::warning(this, tr("Error"),
            tr("Cannot write file %1:\n%2").arg(QDir::toNativeSeparators(path), error));
        return false;
    }
    setCurrentFileName(path);
    emit saved(path);
    return true;
}

bool TextEditor::saveAs(){
    QString start = fileName;
    if(start.isEmpty() || DocumentIO::isProtectedPath(start))
        start = PathManager::suggestedSavePath(PathManager::Role::DocumentSave,
                                               fileName.isEmpty() ? tr("untitled.html")
                                                                  : QFileInfo(fileName).completeBaseName() + ".html");

    QString selectedFilter;
    QString name = QFileDialog::getSaveFileName(this,
        tr("Save file as"),
        start,
        tr("HTML Files (*.html *.htm);;Word Document (*.docx);;OpenDocument Text (*.odt)"
           ";;Rich Text Format (*.rtf);;PDF Document (*.pdf);;Text Files (*.txt)"),
        &selectedFilter);

    if(name.isEmpty())
        return false;

    // Append suffix if the user didn't type one.
    DocumentExporter::Format ef;
    if(DocumentIO::formatForPath(name) == DocumentIO::Format::Unsupported
       && !DocumentExporter::formatForPath(name, &ef)){
        if(selectedFilter.contains("docx"))       name += ".docx";
        else if(selectedFilter.contains("odt"))   name += ".odt";
        else if(selectedFilter.contains("rtf"))   name += ".rtf";
        else if(selectedFilter.contains("pdf"))   name += ".pdf";
        else if(selectedFilter.contains("txt"))   name += ".txt";
        else                                      name += ".html";
    }

    if(!saveTo(name))
        return false;
    PathManager::rememberFile(PathManager::Role::DocumentSave, name);
    return true;
}

void TextEditor::newFile(){
    if (maybeSave()) {
            textEdit->clear();
            setCurrentFileName(QString());
        }
}

bool TextEditor::maybeSave()
{
    if (!textEdit->document()->isModified())
        return true;

    const QMessageBox::StandardButton ret =
        QMessageBox::warning(this, QCoreApplication::applicationName(),
                             tr("The document \"%1\" has been modified.\n"
                                "Do you want to save your changes?")
                                 .arg(fileName.isEmpty() ? tr("untitled") : QFileInfo(fileName).fileName()),
                             QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (ret == QMessageBox::Save)
        return save();
    else if (ret == QMessageBox::Cancel)
        return false;
    return true;
}

void TextEditor::closeEvent(QCloseEvent *event)
{
    if(maybeSave())
        event->accept();
    else
        event->ignore();
}


void TextEditor::cut(){
    textEdit->cut();
}

void TextEditor::paste(){
    textEdit->paste();
}

void TextEditor::copy(){
    textEdit->copy();
}


void TextEditor::undo(){
    textEdit->undo();
}

void TextEditor::redo(){
    textEdit->redo();
}

void TextEditor::closeFile(){
    if(maybeSave()){
        textEdit->clear();
        setCurrentFileName(QString());
    }
}

void TextEditor::textBold(){
    //apply bold text
    QTextCharFormat fmt;
    fmt.setFontWeight(btnBold->isChecked() ? QFont::Bold : QFont::Normal);
    mergeFormatOnWordOrSelection(fmt);
}

void TextEditor::textItalic(){
    QTextCharFormat fmt;
    fmt.setFontItalic(btnItalic->isChecked());
    mergeFormatOnWordOrSelection(fmt);
}

void TextEditor::textUnderline(){
    QTextCharFormat fmt;
    fmt.setFontUnderline(btnUnderline->isChecked());
    mergeFormatOnWordOrSelection(fmt);
}

void TextEditor::textStrikethrough(){
    QTextCharFormat fmt;
    fmt.setFontStrikeOut(btnStrikethrough->isChecked());
    mergeFormatOnWordOrSelection(fmt);
}

void TextEditor::textAlignLeft(){
    textEdit->setAlignment(Qt::AlignLeft);
    alignmentChanged(Qt::AlignLeft);
}

void TextEditor::textAlignRight(){
    textEdit->setAlignment(Qt::AlignRight);
    alignmentChanged(Qt::AlignRight);
}

void TextEditor::textAlignCenter(){
    textEdit->setAlignment(Qt::AlignCenter);
    alignmentChanged(Qt::AlignCenter);
}

void TextEditor::textAlignFill(){
    textEdit->setAlignment(Qt::AlignJustify);
    alignmentChanged(Qt::AlignJustify);
}

void TextEditor::textLTR(){
    QTextBlockFormat fmt;
    fmt.setLayoutDirection(Qt::LeftToRight);
    QTextCursor cursor = textEdit->textCursor();
    cursor.mergeBlockFormat(fmt);
}

void TextEditor::textRTL(){
    QTextBlockFormat fmt;
    fmt.setLayoutDirection(Qt::RightToLeft);
    QTextCursor cursor = textEdit->textCursor();
    cursor.mergeBlockFormat(fmt);
}

void TextEditor::textFamily(const QString &f)
{
    QTextCharFormat fmt;
    fmt.setFontFamilies({f});
    mergeFormatOnWordOrSelection(fmt);
}

void TextEditor::textSize(const QString &p)
{
    qreal pointSize = p.toFloat();
    if (p.toFloat() > 0) {
        QTextCharFormat fmt;
        fmt.setFontPointSize(pointSize);
        mergeFormatOnWordOrSelection(fmt);
    }
}

void TextEditor::textStyle(int styleIndex)
{
    QTextCursor cursor = textEdit->textCursor();

    if (styleIndex != 0) {
        QTextListFormat::Style style = QTextListFormat::ListDisc;

        switch (styleIndex) {
        default:
        case 1:
            style = QTextListFormat::ListDisc;
            break;
        case 2:
            style = QTextListFormat::ListCircle;
            break;
        case 3:
            style = QTextListFormat::ListSquare;
            break;
        case 4:
            style = QTextListFormat::ListDecimal;
            break;
        case 5:
            style = QTextListFormat::ListLowerAlpha;
            break;
        case 6:
            style = QTextListFormat::ListUpperAlpha;
            break;
        case 7:
            style = QTextListFormat::ListLowerRoman;
            break;
        case 8:
            style = QTextListFormat::ListUpperRoman;
            break;
        }

        cursor.beginEditBlock();

        QTextBlockFormat blockFmt = cursor.blockFormat();

        QTextListFormat listFmt;

        if (cursor.currentList()) {
            listFmt = cursor.currentList()->format();
        } else {
            listFmt.setIndent(blockFmt.indent() + 1);
            blockFmt.setIndent(0);
            cursor.setBlockFormat(blockFmt);
        }

        listFmt.setStyle(style);

        cursor.createList(listFmt);

        cursor.endEditBlock();
    } else {
        // ####
        QTextBlockFormat bfmt;
        bfmt.setObjectIndex(-1);
        cursor.mergeBlockFormat(bfmt);
    }
}
void TextEditor::textSuperscript()
{
    QTextCharFormat fmt;
    if (btnSuperscript->isChecked()) {
        btnSubscript->setChecked(false);
        fmt.setVerticalAlignment(QTextCharFormat::AlignSuperScript);
    } else {
        fmt.setVerticalAlignment(QTextCharFormat::AlignNormal);
    }
    mergeFormatOnWordOrSelection(fmt);
}

void TextEditor::textSubscript()
{
    QTextCharFormat fmt;
    if (btnSubscript->isChecked()) {
        btnSuperscript->setChecked(false);
        fmt.setVerticalAlignment(QTextCharFormat::AlignSubScript);
    } else {
        fmt.setVerticalAlignment(QTextCharFormat::AlignNormal);
    }
    mergeFormatOnWordOrSelection(fmt);
}

void TextEditor::textSmallCaps()
{
    QTextCharFormat fmt;
    fmt.setFontCapitalization(btnSmallCaps->isChecked()
                              ? QFont::SmallCaps : QFont::MixedCase);
    mergeFormatOnWordOrSelection(fmt);
}

void TextEditor::textColor()
{
    QColor col = QColorDialog::getColor(textEdit->textColor(), this, tr("Text Color"));
    if (!col.isValid())
        return;
    QTextCharFormat fmt;
    fmt.setForeground(col);
    mergeFormatOnWordOrSelection(fmt);
    colorChanged(col);
}

void TextEditor::textBgColor()
{
    QColor col = QColorDialog::getColor(
        textEdit->textBackgroundColor(), this, tr("Background Color"));
    if (!col.isValid())
        return;
    QTextCharFormat fmt;
    fmt.setBackground(col);
    mergeFormatOnWordOrSelection(fmt);
}

void TextEditor::clearFormatting()
{
    QTextCharFormat fmt;
    fmt.setFontWeight(QFont::Normal);
    fmt.setFontItalic(false);
    fmt.setFontUnderline(false);
    fmt.setFontStrikeOut(false);
    fmt.setVerticalAlignment(QTextCharFormat::AlignNormal);
    fmt.setFontCapitalization(QFont::MixedCase);
    fmt.setForeground(palette().windowText());
    fmt.setBackground(Qt::transparent);
    fmt.setAnchor(false);
    fmt.setAnchorHref(QString());
    fmt.setFontFamilies({m_baseFont.family()});
    fmt.setFontPointSize(m_baseFont.pointSizeF());
    mergeFormatOnWordOrSelection(fmt);
}

void TextEditor::addLink()
{
    QTextCursor cursor = textEdit->textCursor();
    QString url = cursor.charFormat().anchorHref();
    bool ok;
    url = QInputDialog::getText(this, tr("Add Link"),
                                tr("URL:"), QLineEdit::Normal, url, &ok);
    if (!ok || url.isEmpty())
        return;
    QTextCharFormat fmt;
    fmt.setAnchor(true);
    fmt.setAnchorHref(url);
    fmt.setForeground(palette().link());
    fmt.setFontUnderline(true);
    if (!cursor.hasSelection())
        cursor.select(QTextCursor::WordUnderCursor);
    cursor.mergeCharFormat(fmt);
}

void TextEditor::removeLink()
{
    QTextCursor cursor = textEdit->textCursor();
    if (!cursor.hasSelection())
        cursor.select(QTextCursor::WordUnderCursor);
    QTextCharFormat fmt;
    fmt.setAnchor(false);
    fmt.setAnchorHref(QString());
    fmt.setForeground(palette().windowText());
    fmt.setFontUnderline(false);
    cursor.mergeCharFormat(fmt);
}

void TextEditor::indentMore()
{
    QTextCursor cursor = textEdit->textCursor();
    if (cursor.currentList()) {
        QTextListFormat listFmt = cursor.currentList()->format();
        listFmt.setIndent(listFmt.indent() + 1);
        cursor.currentList()->setFormat(listFmt);
    } else {
        QTextBlockFormat bfmt = cursor.blockFormat();
        bfmt.setIndent(bfmt.indent() + 1);
        cursor.setBlockFormat(bfmt);
    }
}

void TextEditor::indentLess()
{
    QTextCursor cursor = textEdit->textCursor();
    if (cursor.currentList()) {
        QTextListFormat listFmt = cursor.currentList()->format();
        if (listFmt.indent() > 1) {
            listFmt.setIndent(listFmt.indent() - 1);
            cursor.currentList()->setFormat(listFmt);
        } else {
            cursor.beginEditBlock();
            QTextBlockFormat bfmt;
            bfmt.setObjectIndex(-1);
            cursor.setBlockFormat(bfmt);
            cursor.endEditBlock();
        }
    } else {
        QTextBlockFormat bfmt = cursor.blockFormat();
        if (bfmt.indent() > 0) {
            bfmt.setIndent(bfmt.indent() - 1);
            cursor.setBlockFormat(bfmt);
        }
    }
}

void TextEditor::toggleBulletList()
{
    QTextCursor cursor = textEdit->textCursor();
    if (cursor.currentList() &&
        cursor.currentList()->format().style() == QTextListFormat::ListDisc) {
        cursor.beginEditBlock();
        QTextBlockFormat bfmt;
        bfmt.setObjectIndex(-1);
        cursor.setBlockFormat(bfmt);
        cursor.endEditBlock();
    } else {
        textStyle(1);
    }
    cursorPositionChanged();
}

void TextEditor::toggleNumberedList()
{
    QTextCursor cursor = textEdit->textCursor();
    if (cursor.currentList() &&
        cursor.currentList()->format().style() == QTextListFormat::ListDecimal) {
        cursor.beginEditBlock();
        QTextBlockFormat bfmt;
        bfmt.setObjectIndex(-1);
        cursor.setBlockFormat(bfmt);
        cursor.endEditBlock();
    } else {
        textStyle(4);
    }
    cursorPositionChanged();
}

void TextEditor::headingChanged(int index)
{
    QTextCursor cursor = textEdit->textCursor();
    cursor.beginEditBlock();

    QTextBlockFormat bfmt = cursor.blockFormat();
    QTextCharFormat cfmt;

    if (index == 0) {
        bfmt.setHeadingLevel(0);
        cfmt.setFontPointSize(m_baseFont.pointSizeF());
        cfmt.setFontWeight(QFont::Normal);
    } else {
        bfmt.setHeadingLevel(index);
        const qreal sizes[] = {24, 20, 16, 14, 12, 10};
        cfmt.setFontPointSize(sizes[index - 1]);
        cfmt.setFontWeight(QFont::Bold);
    }

    cursor.setBlockFormat(bfmt);
    cursor.select(QTextCursor::BlockUnderCursor);
    cursor.mergeCharFormat(cfmt);
    cursor.endEditBlock();

    textEdit->setTextCursor(cursor);
}

void TextEditor::mergeFormatOnWordOrSelection(const QTextCharFormat & format){
    QTextCursor cursor = textEdit->textCursor();
    if (!cursor.hasSelection())
        cursor.select(QTextCursor::WordUnderCursor);
    cursor.mergeCharFormat(format);
    textEdit->mergeCurrentCharFormat(format);
}

void TextEditor::fontChanged(const QFont &f)
{
    // Only reflect the format in the controls. Without blocking, the
    // combo box signals would apply the font to the text again and
    // modify the document on every cursor movement.
    const QSignalBlocker blockFont(comboFont);
    const QSignalBlocker blockSize(comboSize);
    comboFont->setCurrentIndex(comboFont->findText(QFontInfo(f).family()));
    comboSize->setCurrentIndex(comboSize->findText(QString::number(f.pointSize())));
    btnBold->setChecked(f.bold());
    btnItalic->setChecked(f.italic());
    btnUnderline->setChecked(f.underline());
}

void TextEditor::colorChanged(const QColor &c)
{
    QPixmap pix(16, 16);
    pix.fill(c);
    //actionTextColor->setIcon(pix);
}

void TextEditor::alignmentChanged(Qt::Alignment a)
{
    if (a & Qt::AlignLeft)
        btnAlignLeft->setChecked(true);
    else if (a & Qt::AlignCenter)
        btnAlignCenter->setChecked(true);
    else if (a & Qt::AlignRight)
        btnAlignRight->setChecked(true);
    else if (a & Qt::AlignJustify)
        btnAlignJustify->setChecked(true);
}

void TextEditor::currentCharFormatChanged(const QTextCharFormat &format)
{
    fontChanged(format.font());
    colorChanged(format.foreground().color());

    btnSuperscript->setChecked(
        format.verticalAlignment() == QTextCharFormat::AlignSuperScript);
    btnSubscript->setChecked(
        format.verticalAlignment() == QTextCharFormat::AlignSubScript);
    btnSmallCaps->setChecked(
        format.fontCapitalization() == QFont::SmallCaps);
    btnStrikethrough->setChecked(format.fontStrikeOut());
}

void TextEditor::cursorPositionChanged()
{
    alignmentChanged(textEdit->alignment());

    QTextCursor cursor = textEdit->textCursor();
    int heading = cursor.blockFormat().headingLevel();
    const QSignalBlocker blocker(comboHeading);
    comboHeading->setCurrentIndex(heading);

    QTextList *list = cursor.currentList();
    btnBulletList->setChecked(list && list->format().style() == QTextListFormat::ListDisc);
    btnNumberedList->setChecked(list && list->format().style() == QTextListFormat::ListDecimal);
}

void TextEditor::clipboardDataChanged()
{
#ifndef QT_NO_CLIPBOARD
    //if (const QMimeData *md = QApplication::clipboard()->mimeData())
    //actionPaste->setEnabled(md->hasText());
#endif
}

