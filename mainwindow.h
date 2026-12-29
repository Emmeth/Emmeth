#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QFile>
#include <QImage>
#include <QScrollArea>
#include <QString>
#include <QTextEdit>
#include <QMdiArea>
#include <QGridLayout>
#include <QComboBox>
#include <QStandardPaths>
#include <QWidget>
#include <QMdiSubWindow>
#include <QToolButton>
#include <QPointer>
#include <QDockWidget>
#include "defaultbiblesettings.h"

class TextEditor;
class BibleWindow;
class ZoomController;
class QLabel;

namespace Ui {
class MainWindow;
}

/**
 * @brief
 *
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    /** Opens a resource in a new bible MDI window. */
    BibleWindow *openBible(const BibleResource &resource, const QString &bookKey = QString());
    /** Opens a bible XML file (registered or not) in a new window. */
    BibleWindow *openBibleFile(const QString &fileName);

    /**
     * @brief
     *
     * @param parent
     */
    explicit MainWindow(QWidget *parent = nullptr);
    /**
     * @brief
     *
     */
    ~MainWindow();
    /**
     * @brief
     *
     */
    /**
     * @brief
     *
     * @param fileName
     */
    void loadFile(QString fileName, bool newFile = false);

   QMdiSubWindow *mdiSubWindow; /** Subwindow for the Multiwindows */
private slots:
    /**
     * @brief
     *
     */
    void on_actionOpen_triggered();
    void on_actionSave_triggered();
    void on_actionSave_As_triggered();
    /**
     * @brief
     *
     */
    void about();
    /**
     * @brief
     *
     */
    void openFile();
    /**
     * @brief
     *
     */
    void settings();
    /**
     * @brief
     *
     */
    void on_actionQuit_triggered();
    /**
     * @brief
     *
     */
    void on_actionAbout_triggered();
    /**
     * @brief
     *
     */
    void on_actionNew_triggered();
    /**
     * @brief
     *
     */
    void on_actionPrint_triggered();
    /**
     * @brief
     *
     */
    void on_action_Settings_triggered();
    /**
     * @brief
     *
     */
    void on_actionLogin_triggered();
    void on_action_Bookshop_triggered();
    /**
     * @brief
     *
     */
    void on_actionAbout_Book_triggered();
    /**
     * @brief
     *
     */
    void on_action_Fullscreen_triggered();
    /**
     * @brief
     *
     */
    void on_action_Cascade_triggered();
    void on_action_Tile_triggered();
    void on_action_TabbedView_triggered(bool checked);
    void on_action_NextWindow_triggered();
    void on_action_PreviousWindow_triggered();
    void on_action_CloseWindow_triggered();
    /**
     * @brief
     *
     */
    void on_actionZoomIn_triggered();
    /**
     * @brief
     *
     */
    void on_actionZoomOut_triggered();
    /**
     * @brief
     *
     */
    void on_actionZoomOriginal_triggered();
    /**
     * @brief
     *
     */
    void on_actionScripts_triggered();
    /**
     * @brief
     *
     */
    void on_actionWLC_triggered();
    /**
     * @brief
     *
     */
    void on_action_New_triggered();

    void cut();
    void copy();
    void paste();
private:
    Ui::MainWindow *ui; /**< TODO: describe */
    //QImage pdfImage;
    QString fileSaveName; /** The name of the file to be saved. */
    QMdiArea *mdiArea; /**< TODO: describe */
    QMenu *menuBibles = nullptr; /**< Library > Bibles, built from the registry */
    QMenu *menuDefaultBibles = nullptr; /**< Configured default bibles */
    QAction *actionOpenDefaultBible = nullptr;
    QToolButton *bibleToolButton = nullptr;
    QLabel *zoomLabel = nullptr;
    QPointer<ZoomController> zoomSource;
    QPointer<QDockWidget> scriptingDock;   /**< Scripting panel, created on demand */
    QString book; /**< TODO: describe */
    QString library; /**< TODO: describe */
    QString libraryDirectory; /**< TODO: describe */
    QString chapter; /**< TODO: describe */
    QString verse; /**< TODO: describe */
    QFile file; /**< TODO: describe */
    QString fileName; /** The name of the file to be loaded. */

    /**
     * @brief
     *
     */
    /**
     * @brief
     *
     * @param type
     */
    void fileNew();
    /**
     * @brief
     *
     * @param fileName
     * @return bool
     */
    bool save(QString fileName);
    /**
     * @brief
     *
     * @return bool
     */
    bool saveAs();
    /**
     * @brief
     *
     */
    void printFile();
    /**
     * @brief
     *
     */
    void printPreview();
    /**
     * @brief
     *
     */
    void filePrintPdf();
    /**
     * @brief
     *
     * @param content
     */

    /**
     * @brief
     *
     */
    void filePrintPreview();
    /**
     * @brief
     *
     * @param event
     */
    void closeEvent(QCloseEvent *event);
    /**
     * @brief
     *
     */
    void loginDialogShow();
    /**
     * @brief
     *
     */
    void bookInfo();
    /**
     * @brief
     *
     */

    /**
     * @brief
     *
     */

    /**
     * @brief
     *
     */
    void createScriptingBox();
    /**
     * @brief
     *
     */

    /**
     * @brief
     *
     */
    void openBookMenu();
    /**
     * @brief
     *
     */

    /**
     * @brief
     *
     */
    void addBooksToMenuBar();
    /**
     * @brief
     *
     * @param fileName
     */
    /**
     * @brief
     *
     * @return QString
     */
    QString openFileDialog();
    /**
     * @brief
     *
     * @return QStringList
     */
    QStringList openFilesDialog();

    /** Shows the resource selection and opens the chosen bible. */
    BibleWindow *chooseAndOpenBible(bool offerDefault = false);
    /** Opens the default bible of a role or offers the selection. */
    BibleWindow *openDefaultBible(DefaultBibleSettings::Role role);
    BibleWindow *activeBibleWindow() const;
    void openStartupBible();
    void rebuildBibleMenu();
    void showBibleSettings();
    /** Toolbar button (MenuButtonPopup) and menu entries for bibles. */
    void createBibleActions();
    void rebuildDefaultBiblesMenu();
    /** Zoom of the active MDI window (nullptr if it has none). */
    ZoomController *activeZoom() const;
    void activeWindowChanged();
    void updateZoomIndicator();
    void updateWindowMenu();

    /** Editor of the active MDI window, or nullptr. */
    TextEditor *activeTextEditor() const;
    /** Text view of the active window (editor or bible view). */
    QTextEdit *activeTextView() const;
    TextEditor *createEditorWindow();
    /** Opens an HTML or TXT document in a new (or the existing) editor window. */
    TextEditor *openDocument(const QString &fileName);
};

#endif // MAINWINDOW_H
