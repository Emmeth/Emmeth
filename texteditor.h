#ifndef TEXTEDITOR_H
#define TEXTEDITOR_H

#include <QString>
#include <QFile>
#include <QTextEdit>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>
#include <QWindow>
#include <QObject>
#include <QTextEdit>
#include <QMainWindow>
#include <QPushButton>
#include <QComboBox>
#include <QFontComboBox>
#include <QCloseEvent>

/**
 * @brief
 *
 */
class TextEditor : public QWidget
{
    Q_OBJECT
public:
    TextEditor(QWidget *parent = nullptr);
    /**
     * @brief
     *
     */
    ~TextEditor();
    /**
     * @brief
     *
     * @param fileName
     * @return QString
     */
    QString read(QString fileName);
    /**
     * @brief
     *
     * @return bool
     */
    bool write();

    /** Loads an HTML (setHtml) or plain text (setPlainText) document. */
    bool loadFile(const QString &path, QString *error = nullptr);
    /** Saves to the current file or asks for a name. */
    bool save();
    /** Asks for a file name and saves. */
    bool saveAs();
    /** Asks the user to save unsaved changes; false if cancelled. */
    bool maybeSave();

    QString currentFile() const;
    QTextEdit *editor() const;
    /** Unzoomed document font that is written to saved HTML. */
    QFont baseFont() const;
    /** Independent zoom state of this window. */
    class ZoomController *zoom() const;

signals:
    void saved(const QString &path);

protected:
    void closeEvent(QCloseEvent *event) override;
    void textAlignCenter();
private slots:
    void textBold();
    void textItalic();
    void textUnderline();
    void textStrikethrough();
    void textAlignLeft();
    void textAlignRight();
    void cut();
    void paste();
    void newFile();
    bool saveFile();
    void undo();
    void redo();
    void openFile();
    void closeFile();
    void copy();
    void textAlignFill();
    void textLTR();
    void textRTL();
    void currentCharFormatChanged(const QTextCharFormat &format);
    void cursorPositionChanged();
    void clipboardDataChanged();
    void textStyle(int styleIndex);
    void textSize(const QString &p);
    void textFamily(const QString &f);
    void textSuperscript();
    void textSubscript();
    void textSmallCaps();
    void textColor();
    void textBgColor();
    void clearFormatting();
    void addLink();
    void removeLink();
    void indentMore();
    void indentLess();
    void toggleBulletList();
    void toggleNumberedList();
    void headingChanged(int index);
private:
    QFile file; /**< TODO: describe */
    QString content; /**< TODO: describe */
    QTextEdit *textEdit; /**< TODO: describe */
    QGridLayout *gridLayout; /**< TODO: describe */
    QWidget *widget; /**< TODO: describe */
    QVBoxLayout* vBoxLayout;
    QHBoxLayout* hBoxLayoutActions;
    QHBoxLayout* hBoxLayoutFormat;
    QHBoxLayout* hBoxLayoutFeatures;
    QFontComboBox *comboFont;
    QStringList fonts;
    QComboBox *comboSize;
    QComboBox *comboStyle;
    QStringList fontSizes;
    QPushButton *btnBold;
    QPushButton *btnItalic;
    QPushButton *btnUnderline;
    QPushButton *btnStrikethrough;
    QPushButton *btnAlignLeft;
    QPushButton *btnAlignCenter;
    QPushButton *btnAlignJustify;
    QPushButton *btnAlignRight;
    QPushButton *btnLTR;
    QPushButton *btnRTL;
    QFont *textFont;
    QPushButton *btnIndentMore;
    QPushButton *btnIndentLess;
    QPushButton *btnBulletList;
    QPushButton *btnNumberedList;
    QPushButton *btnSpellcheck;
    QPushButton *btnNewFile;
    QPushButton *btnOpenFile;
    QPushButton *btnSaveFile;
    QPushButton *btnSaveAsFile;
    QPushButton *btnUndo;
    QPushButton *btnRedo;
    QPushButton *btnCopy;
    QPushButton *btnCut;
    QPushButton *btnPaste;
    QPushButton *btnSuperscript;
    QPushButton *btnSubscript;
    QPushButton *btnSmallCaps;
    QPushButton *btnTextColor;
    QPushButton *btnBgColor;
    QPushButton *btnClearFormat;
    QPushButton *btnAddLink;
    QPushButton *btnRemoveLink;
    QComboBox *comboHeading;

    void mergeFormatOnWordOrSelection(const QTextCharFormat &format);
    void fontChanged(const QFont &f);
    void colorChanged(const QColor &c);
    void alignmentChanged(Qt::Alignment a);
    void setCurrentFileName(const QString &fileName);
    bool saveTo(const QString &path);
    class ZoomController *m_zoom = nullptr;

    QString fileName;
    QFont m_baseFont;
};

#endif // TXTEDITOR_H
