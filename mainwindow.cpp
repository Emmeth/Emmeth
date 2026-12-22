/*********************************
 *
 * mainwindow.cpp
 *
 * (C) Benjamin Schnabel, 2016
 *
 * LGPL
 *
 * the main window class
 *
 **********************************/

#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "xmlreader.h"
#include "aboutDialog.h"
#include "texteditor.h"
// #include "pdfreader.h"

#include <QMessageBox>
#include <QtCore>
#include <QString>
#include <QFileDialog>
#include <QDebug>
#include <QFileInfo>
#include <QImage>
#include <QScrollArea>
#include <QPalette>
#include <QLabel>
#include <QFile>
#include <QFile>
#include <QString>
#include <QTextEdit>
#include <QtGui>
#include <QtCore>
#include <QSpacerItem>
#include <QPushButton>
#include <QComboBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QMdiArea>
#include <QMdiSubWindow>
#include "jsonparser.h"
#include <QtPrintSupport/QPrinter>
#include <QtPrintSupport/QPrintDialog>
#include <QtPrintSupport/QPageSetupDialog>
#include <QtPrintSupport/QPrintPreviewDialog>
#include <QtPrintSupport/QtPrintSupport>
#include <QTextStream>
#include <QSplashScreen>
#include <QTimer>
#include "settingsdialog.h"
#include "logindialog.h"
#include <QDir>
#include <QAction>
#include <QActionGroup>
#include <QSaveFile>
#include <QSettings>
#include <QStringConverter>
#include <QTextEdit>
#include "thememanager.h"
#include "pathmanager.h"
#include "documentio.h"
#include "biblewindow.h"
#include "printdialog.h"
#include "biblechooserdialog.h"
#include "defaultbiblesettings.h"
#include "resourceregistry.h"
#include "iconmanager.h"
#include "zoomcontroller.h"

/**
 * @desc construtor
 * @brief MainWindow::MainWindow
 * @param parent
 */


MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    //constructor for the main window.
    //set a new mdiArea as central widget for the whole application.
    ui->setupUi(this);
    mdiArea = new QMdiArea(this);

    setCentralWidget(mdiArea);
    mdiArea->show();

    QMenu *menuTheme = new QMenu(tr("&Theme"), this);
    menuBar()->addMenu(menuTheme);
    auto *themeGroup = new QActionGroup(this);
    QAction *lightAction = menuTheme->addAction(tr("&Light"));
    QAction *darkAction = menuTheme->addAction(tr("&Dark"));
    QAction *systemAction = menuTheme->addAction(tr("&System"));
    lightAction->setCheckable(true);
    darkAction->setCheckable(true);
    systemAction->setCheckable(true);
    themeGroup->addAction(lightAction);
    themeGroup->addAction(darkAction);
    themeGroup->addAction(systemAction);
    auto *tm = ThemeManager::instance();
    if(tm){
        auto updateChecked = [=](ThemeManager::Theme t){
            lightAction->setChecked(t == ThemeManager::Light);
            darkAction->setChecked(t == ThemeManager::Dark);
            systemAction->setChecked(t == ThemeManager::System);
        };
        updateChecked(tm->currentTheme());
        connect(lightAction, &QAction::triggered, [=]{ tm->setTheme(ThemeManager::Light); tm->saveToSettings(); });
        connect(darkAction, &QAction::triggered, [=]{ tm->setTheme(ThemeManager::Dark); tm->saveToSettings(); });
        connect(systemAction, &QAction::triggered, [=]{ tm->setTheme(ThemeManager::System); tm->saveToSettings(); });
        connect(tm, &ThemeManager::themeChanged, updateChecked);
    }

    // Lucide SVG icons, tinted with the active palette. They are
    // refreshed whenever the theme or the system color scheme changes.
    IconManager *icons = IconManager::instance();
    const QList<QPair<QAction *, const char *>> iconBindings = {
        {ui->actionOpen, "folder-open"}, {ui->actionNew, "file-plus"},
        {ui->action_New, "file-plus"}, {ui->actionSave, "save"},
        {ui->actionPrint, "printer"}, {ui->actionCopy, "copy"},
        {ui->actionCut, "scissors"}, {ui->actionPaste, "clipboard-paste"},
        {ui->actionUndo, "undo-2"}, {ui->actionRedo, "redo-2"},
        {ui->actionZoomIn, "zoom-in"}, {ui->actionZoomOut, "zoom-out"},
        {ui->actionZoomOriginal, "search"}, {ui->action_Settings, "settings"}
    };
    for(const auto &binding : iconBindings)
        icons->bind(binding.first, QString::fromLatin1(binding.second));
    ui->actionPrint->setText(tr("&Print / Export\u2026"));
    ui->actionPrint->setToolTip(tr("Print, save as PDF/Word/RTF/HTML/text, copy or send to Word"));
    if(ui->actionPrint->shortcut().isEmpty())
        ui->actionPrint->setShortcut(QKeySequence::Print);
    ui->toolBar->setIconSize(QSize(IconManager::toolbarIconSize(), IconManager::toolbarIconSize()));
    if(auto *tm = ThemeManager::instance())
        connect(tm, &ThemeManager::colorSchemeApplied, icons, &IconManager::refresh);

    // Bibles are managed by the resource registry.
    connect(ResourceRegistry::instance(), &ResourceRegistry::resourcesChanged,
            this, &MainWindow::rebuildBibleMenu);
    createBibleActions();
    addBooksToMenuBar();

    // Edit actions always act on the active MDI window.
    connect(ui->actionCut, &QAction::triggered, this, &MainWindow::cut);
    connect(ui->actionCopy, &QAction::triggered, this, &MainWindow::copy);
    connect(ui->actionPaste, &QAction::triggered, this, &MainWindow::paste);
    connect(ui->actionUndo, &QAction::triggered, this, [this]{
        if(QTextEdit *view = activeTextView()) view->undo();
    });
    connect(ui->actionRedo, &QAction::triggered, this, [this]{
        if(QTextEdit *view = activeTextView()) view->redo();
    });

    // Zoom: per window state, actions act on the active MDI window.
    ui->actionZoomIn->setShortcuts({QKeySequence::ZoomIn, QKeySequence(Qt::CTRL | Qt::Key_Equal)});
    ui->actionZoomOut->setShortcuts(QKeySequence::ZoomOut);
    ui->actionZoomOriginal->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_0));
    ui->actionZoomIn->setText(tr("Zoom &In"));
    ui->actionZoomOut->setText(tr("Zoom &Out"));
    ui->actionZoomOriginal->setText(tr("&Reset Zoom"));
    ui->actionZoomOriginal->setToolTip(tr("Reset zoom to 100%"));
    zoomLabel = new QLabel(this);
    zoomLabel->setObjectName("zoomLabel");
    statusBar()->addPermanentWidget(zoomLabel);
    connect(mdiArea, &QMdiArea::subWindowActivated, this, &MainWindow::activeWindowChanged);
    activeWindowChanged();

    QSettings settings;
    restoreGeometry(settings.value("window/geometry").toByteArray());
    restoreState(settings.value("window/state").toByteArray());

    // Optional: default bible / last passage after the window is shown.
    QTimer::singleShot(0, this, &MainWindow::openStartupBible);
}

/**
 * @desc destructor
 * @brief MainWindow::~MainWindow
 */


MainWindow::~MainWindow()
{
    //destroy the user interface.
    delete ui;
}

void MainWindow::on_actionSave_triggered()
{
    save(QString());
}

void MainWindow::on_actionSave_As_triggered()
{
    saveAs();
}

/**
 * @desc opens a file. First it loads the file dialog,
 * then it test the file for reading and finally opens it.
 *
 * @brief MainWindow::openFile
 */


void MainWindow::openFile()
{
    //opens a file
    QString fileName = openFileDialog();        //select the first file from the file dialog

    if(!fileName.isEmpty()){
        QFile file(fileName);
        if (!file.open(QIODevice::ReadOnly)) {
            QMessageBox::critical(this,
                                  tr("Error"),
                                  tr("Could not open file"));
            return;
        }
        qDebug() << "Open:"  + fileName;
        loadFile(file.fileName(), 1);              //loads the file
        file.close();
    }
}

/**
 * @desc Opens a file Dialog to open just one single file.
 *
 * @brief MainWindow::openFileDialog
 * @return QString fileName
 */


QString MainWindow::openFileDialog(){
    QString fileName = QFileDialog::getOpenFileName(this,
        tr("Load file"),
        PathManager::lastDirectory(PathManager::Role::DocumentOpen),
        tr("Emmeth Files (*.emt);; XML Files (*.xml);;PDF Files (*.pdf);;TXT Files (*.txt);;HTML Files (*.htm *.html)"));
    PathManager::rememberFile(PathManager::Role::DocumentOpen, fileName);
    return fileName;
}

/**
 * @desc Opens a file Dialog to open many files.
 *
 * @brief MainWindow::openFilesDialog
 * @return QStringList fileNames
 */

QStringList MainWindow::openFilesDialog(){
    //creates a file open dialog for many files
    QFileDialog dialog(this);
    QStringList fileNames = dialog.getOpenFileNames(this,
                                                    tr("Load files"),
                                                    PathManager::lastDirectory(PathManager::Role::DocumentOpen),
                                                    tr("Emmeth Files (*.emt);; XML Files (*.xml);; PDF Files (*.pdf);; TXT Files (*.txt);; HTML Files (*.html *.htm"));

    if(!fileNames.isEmpty()){
        PathManager::rememberFile(PathManager::Role::DocumentOpen, fileNames.first());
        return fileNames;
        //TODO: iterate through the filenames and open multiple mdiAreas

    }else{
        //TODO: throw an execption and continue without drawing a new mdiArea
        return QStringList("");
    }
}

/**
 * @desc saves a file
 * throws error on fail.
 *
 * @brief MainWindow::save
 * @param fileName
 * @return bool
 */

bool MainWindow::save(QString fileName)
{
    Q_UNUSED(fileName);
    TextEditor *editor = activeTextEditor();
    if(!editor){
        statusBar()->showMessage(tr("The active window is not an editable document."), 3000);
        return false;
    }
    if(!editor->save())
        return false;
    statusBar()->showMessage(tr("File saved"), 3000);
    return true;
}

/**
 * @desc Save the active document under a new name.
 *
 * @brief MainWindow::saveAs
 * @return
 */

bool MainWindow::saveAs() {
    TextEditor *editor = activeTextEditor();
    if(!editor){
        statusBar()->showMessage(tr("The active window is not an editable document."), 3000);
        return false;
    }
    if(!editor->saveAs())
        return false;
    statusBar()->showMessage(tr("File saved"), 3000);
    return true;
}

TextEditor *MainWindow::activeTextEditor() const
{
    QMdiSubWindow *window = mdiArea ? mdiArea->currentSubWindow() : nullptr;
    return window ? qobject_cast<TextEditor *>(window->widget()) : nullptr;
}

QTextEdit *MainWindow::activeTextView() const
{
    if(TextEditor *editor = activeTextEditor())
        return editor->editor();
    if(BibleWindow *bible = activeBibleWindow())
        return bible->textView();
    return nullptr;
}

BibleWindow *MainWindow::activeBibleWindow() const
{
    QMdiSubWindow *window = mdiArea ? mdiArea->currentSubWindow() : nullptr;
    return window ? qobject_cast<BibleWindow *>(window->widget()) : nullptr;
}

TextEditor *MainWindow::createEditorWindow()
{
    auto *editor = new TextEditor;
    auto *window = mdiArea->addSubWindow(editor);
    window->setWindowIcon(QIcon(":/faenza/mimetypes/24/assets/icons/faenza/mimetypes/24/application-text.png"));
    window->setAttribute(Qt::WA_DeleteOnClose);
    window->setMinimumSize(300, 300);
    window->show();
    return editor;
}

TextEditor *MainWindow::openDocument(const QString &fileName)
{
    const QString absolute = QFileInfo(fileName).absoluteFilePath();

    // Activate an already open window instead of loading twice.
    const QList<QMdiSubWindow *> windows = mdiArea->subWindowList();
    for(QMdiSubWindow *window : windows){
        auto *editor = qobject_cast<TextEditor *>(window->widget());
        if(editor && !editor->currentFile().isEmpty()
           && QFileInfo(editor->currentFile()) == QFileInfo(absolute)){
            mdiArea->setActiveSubWindow(window);
            return editor;
        }
    }

    TextEditor *editor = createEditorWindow();
    QString error;
    if(!editor->loadFile(absolute, &error)){
        if(auto *window = qobject_cast<QMdiSubWindow *>(editor->parentWidget()))
            window->close();
        QMessageBox::warning(this, tr("Error"),
            tr("Cannot open file %1:\n%2").arg(QDir::toNativeSeparators(absolute), error));
        return nullptr;
    }
    statusBar()->showMessage(tr("Opened %1").arg(QFileInfo(absolute).fileName()), 3000);
    return editor;
}
/**
 * @desc opens the about window
 *
 * @brief MainWindow::about
 */

void MainWindow::about()
{
    //open the about dialog
    AboutDialog *aboutDialog = new AboutDialog(this);
      //XXX aboutDialog::open();
}


/**
 * @desc slot for the button to open a file
 *
 * @brief MainWindow::on_actionOpen_triggered
 */

void MainWindow::on_actionOpen_triggered()
{
    MainWindow::openFile();
}

/**
 * @desc loads a file
 * @brief MainWindow::loadFile
 * @param fileName
 */

void MainWindow::loadFile(QString fileName, bool newFile)
{
    //TODO @10/19/2017: load into temporary memory. Then display the current

    //get File ending info
    QFileInfo fi(fileName);
    QString base = fi.completeBaseName();       //file name without memory address
    QString ending = fi.suffix().toLower();     //only the last suffix, e.g. "html"
    //qDebug() << fi(fileName);
    qDebug() << "base: " + base;
    qDebug() << "ending: " + ending;

    // open according to the ending
    // TODO change to switch
    if(ending == "pdf"){
        QMessageBox::information(this, tr("PDF"),
            tr("PDF documents are not supported in this build."));
        return;
    }

    /***************************************************
     * if the file is of type xml => load the xml parser
     *
     */

    if(ending == "xml"){
        openBibleFile(fileName);
    }

    // HTML is rendered with setHtml(), plain text with setPlainText().
    if(DocumentIO::isEditableDocument(fileName)){
        openDocument(fileName);
    }
}

/**
 * @desc  If the quit button is pressed
 * @brief MainWindow::on_actionQuit_triggered
 */

void MainWindow::on_actionQuit_triggered()
{
    //Todo: Check in the settings if the Dialog needs to be reopened.

    //add close Dialog
    QMessageBox *closeDialog = new QMessageBox(this);
    closeDialog->setIcon(QMessageBox::Question);
    closeDialog->setText(tr("Are you sure you want to close the application?"));
    QCheckBox *checkBox = new QCheckBox(tr("Remind me again."), this);
    checkBox->setCheckState(Qt::Checked);

    closeDialog->setCheckBox(checkBox);
    closeDialog->setStandardButtons(QMessageBox::Ok | QMessageBox::Abort);
    closeDialog->setDefaultButton(QMessageBox::Abort);
    int ret = closeDialog->exec();

    //Todo: check the checkbox.
    if (ret == QMessageBox::Ok){
        QApplication::closeAllWindows();
    }
}

/**
 * @desc  Closes all child dialogs
 * @brief MainWindow::closeEvent
 * @param event
 */

void MainWindow::closeEvent(QCloseEvent *event){
    // Every editor asks for its own unsaved changes (TextEditor::closeEvent).
    mdiArea->closeAllSubWindows();
    if(!mdiArea->subWindowList().isEmpty()){
        event->ignore();
        return;
    }
    QSettings settings;
    settings.setValue("window/geometry", saveGeometry());
    settings.setValue("window/state", saveState());

    QList<QDialog *> allDialogs = findChildren<QDialog *>();
    for(int i = 0; i < allDialogs.size(); ++i) {
        allDialogs.at(i)->close();
    }
    event->accept();
}

/**
 * @desc  Display pdf Files in a scroll Area.
 * @brief MainWindow::imageLabel
 */

void MainWindow::imageLabel()
{   //uses imageLabel
    QLabel *imageLabel = new QLabel(this);
    imageLabel->setBackgroundRole(QPalette::Base);
    imageLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    imageLabel->setScaledContents(true);

    //adds a scroll area
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setBackgroundRole(QPalette::Base);
    scrollArea->setWidget(imageLabel);
    setCentralWidget(scrollArea);
}

/**
 * @desc If the about button is pressed.
 *
 * @brief MainWindow::on_actionAbout_triggered
 */

void MainWindow::on_actionAbout_triggered()
{
    MainWindow::about();
}

/**
 * @desc Button for a new text file pressed.
 *
 * @brief MainWindow::on_actionNew_triggered
 */

void MainWindow::on_actionNew_triggered()
{
    fileNew();
}

/**
 * @desc Create a new file and set up the window.
 * @brief MainWindow::fileNew
 * @param type
 */

void MainWindow::fileNew() {
    TextEditor *editor = createEditorWindow();
    editor->editor()->setFocus();
}

/**
 * @desc Print button pressed.
 * @brief MainWindow::on_actionPrint_triggered
 */
void MainWindow::on_actionPrint_triggered(){
    PrintDialog *dialog = nullptr;
    if(BibleWindow *bible = activeBibleWindow()){
        dialog = new PrintDialog(bible, this);
    } else if(TextEditor *editor = activeTextEditor()){
        const QTextCursor cursor = editor->editor()->textCursor();
        QString title = editor->currentFile().isEmpty()
            ? editor->windowTitle().remove(QStringLiteral("[*]"))
            : QFileInfo(editor->currentFile()).fileName();
        dialog = new PrintDialog(editor->editor()->document(), title,
                                 cursor.hasSelection() ? cursor.selectionStart() : -1,
                                 cursor.hasSelection() ? cursor.selectionEnd() : -1, this);
    } else {
        QMessageBox::information(this, tr("Print"),
            tr("Open a bible or a document to print or export it."));
        return;
    }
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->open();     // window modal: the source stays unchanged while the dialog is open
}
/**
 * @desc Print file method
 * @brief MainWindow::printFile
 */
void MainWindow::printFile(){
    //TODO: Finish printing file
}

/**
 * @desc Preview print file.
 * @brief MainWindow::filePrintPreview
 */
void MainWindow::filePrintPreview(){
    //TODO: finish
}

/**
 * @desc Print preview.
 * @brief MainWindow::printPreview
 */
void MainWindow::printPreview(){
    //TODO: finish
}

/**
 * @desc Print a pdf file.
 * @brief MainWindow::filePrintPdf
 */
void MainWindow::filePrintPdf(){
    //TODO: finish
}

/**
 * @desc Settings button pressed.
 * @brief MainWindow::on_action_Settings_triggered
 */
void MainWindow::on_action_Settings_triggered()
{
    MainWindow::settings();
}

/**
 * @desc Open settings dialog.
 * @brief MainWindow::settings
 */
void MainWindow::settings()
{
    new SettingsDialog(this);   // shows itself, deleted on close
}

void MainWindow::showBibleSettings()
{
    auto *dialog = new SettingsDialog(this);
    dialog->selectPage(SettingsDialog::BiblesPage);
}

/**
 * @desc Splash screen.
 * @brief MainWindow::splashscreen
 */
void MainWindow::splashscreen() {
    QSplashScreen *splashScreen = new QSplashScreen();
    QPixmap pixmap(":/assets/splashscreen.jpg");
    splashScreen->setPixmap(pixmap);
    splashScreen->show();

    QTimer::singleShot(2500, splashScreen, SLOT(close()));
}
/**
 * @desc
 * @brief MainWindow::on_actionLogin_triggered
 */
void MainWindow::on_actionLogin_triggered()
{
    loginDialogShow();
}

/**
 * @desc Creates the login dialog.
 * @brief MainWindow::loginDialogShow
 */
void MainWindow::loginDialogShow(){
    loginDialog *login = new loginDialog(this);
}

/**
 * @desc Shows information about the resource of the active bible window.
 * @brief MainWindow::bookInfo
 */
void MainWindow::bookInfo(){
    BibleWindow *bible = activeBibleWindow();
    if(!bible){
        QMessageBox::information(this, tr("Book Info"),
            tr("Open a bible window to see information about it."));
        return;
    }
    const BibleResource resource = bible->resource();
    QStringList testaments;
    if(resource.oldTestament) testaments << tr("Old Testament");
    if(resource.newTestament) testaments << tr("New Testament");
    QMessageBox::information(this, tr("Book Info"),
        tr("<b>%1</b><br/>Book: %2<br/>Language: %3<br/>Content: %4<br/>"
           "Format: %5<br/>Identifier: %6<br/>Location: %7")
            .arg(resource.displayName().toHtmlEscaped(),
                 bible->currentBookName().toHtmlEscaped(),
                 resource.languageName(),
                 testaments.join(QStringLiteral(", ")),
                 resource.format,
                 resource.id.toHtmlEscaped(),
                 QDir::toNativeSeparators(resource.path).toHtmlEscaped()));
}

void MainWindow::on_actionAbout_Book_triggered()
{
    bookInfo();
}

void MainWindow::on_action_Fullscreen_triggered()
{

    if(!QMainWindow::isFullScreen()){
        showFullScreen();
        ui->action_Fullscreen->setText("Exit &Fullscreen");
    }else{
        showNormal();
        ui->action_Fullscreen->setText("&Fullscreen");
    }
}

void MainWindow::on_action_Cascade_triggered()
{
    if(mdiArea) mdiArea->cascadeSubWindows();
}

void MainWindow::on_action_Tile_triggered()
{
    if(mdiArea) mdiArea->tileSubWindows();
}

void MainWindow::on_actionZoomIn_triggered()
{
    if(ZoomController *zoom = activeZoom()) zoom->zoomIn();
}

void MainWindow::on_actionZoomOut_triggered()
{
    if(ZoomController *zoom = activeZoom()) zoom->zoomOut();
}

void MainWindow::on_actionZoomOriginal_triggered()
{
    if(ZoomController *zoom = activeZoom()) zoom->resetZoom();
}

ZoomController *MainWindow::activeZoom() const
{
    QMdiSubWindow *window = mdiArea ? mdiArea->currentSubWindow() : nullptr;
    return window ? ZoomController::forWidget(window->widget()) : nullptr;
}

void MainWindow::activeWindowChanged()
{
    // Follow the zoom state of the active window only.
    if(zoomSource)
        disconnect(zoomSource, nullptr, this, nullptr);
    zoomSource = activeZoom();
    if(zoomSource)
        connect(zoomSource, &ZoomController::zoomChanged, this, &MainWindow::updateZoomIndicator);
    updateZoomIndicator();
}

void MainWindow::updateZoomIndicator()
{
    ZoomController *zoom = activeZoom();
    const bool hasZoom = zoom != nullptr;
    ui->actionZoomIn->setEnabled(hasZoom && zoom->zoom() < ZoomController::MaximumZoom);
    ui->actionZoomOut->setEnabled(hasZoom && zoom->zoom() > ZoomController::MinimumZoom);
    ui->actionZoomOriginal->setEnabled(hasZoom);
    zoomLabel->setText(hasZoom ? tr("Zoom: %1%").arg(zoom->zoom()) : QString());
    zoomLabel->setVisible(hasZoom);
}

void MainWindow::on_actionScripts_triggered()
{
    createScriptingBox();
}

void MainWindow::createScriptingBox(){
    //panel belwo with input for scripts
    //TODO: Change Layout
    QDockWidget *dockWidget = new QDockWidget(tr("Scripting"));
    dockWidget->setAllowedAreas(Qt::BottomDockWidgetArea);

    gridLayout = new QGridLayout();
    QTextEdit *resultArea = new QTextEdit();
    resultArea->setReadOnly(true);
    QTextEdit *inputArea = new QTextEdit();
    QPushButton *runButton = new QPushButton(tr("Execute"));
    gridLayout->addWidget(resultArea,0,0);
    gridLayout->addWidget(inputArea,1,0);
    gridLayout->addWidget(runButton,1,1);

    dockWidget->setLayout(gridLayout);
    dockWidget->setWidget(resultArea);
    dockWidget->setWidget(inputArea);
    addDockWidget(Qt::BottomDockWidgetArea,dockWidget);
}

void MainWindow::on_actionWLC_triggered()
{
    openBookMenu();
}

void MainWindow::openBookMenu(){
    //TODO: readFolder and Genesis file

}

void MainWindow::addBooksToMenuBar(){
    QMenu *menuLibrary = new QMenu(tr("&Library"), this);
    menuBar()->insertMenu(ui->menuTools->menuAction(), menuLibrary);

    menuBibles = new QMenu(tr("&Bibles"), this);
    QMenu *menuDictionaries = new QMenu(tr("&Dictionaries"), this);
    QMenu *menuLexicas = new QMenu(tr("&Lexicas"), this);
    QMenu *menuOther = new QMenu(tr("&Other"), this);
    menuDictionaries->setEnabled(false);
    menuLexicas->setEnabled(false);
    menuOther->setEnabled(false);

    QAction *chooseBible = new QAction(tr("&Choose Bible\u2026"), this);
    connect(chooseBible, &QAction::triggered, this, [this]{ chooseAndOpenBible(); });
    QAction *addBible = new QAction(tr("&Add Local Bible\u2026"), this);
    connect(addBible, &QAction::triggered, this, [this]{
        const BibleResource resource =
            BibleChooserDialog::addLocalBible(ResourceRegistry::instance(), this);
        if(resource.isValid())
            openBible(resource);
    });

    menuLibrary->addAction(actionOpenDefaultBible);
    menuLibrary->addMenu(menuDefaultBibles);
    menuLibrary->addSeparator();
    menuLibrary->addAction(chooseBible);
    menuLibrary->addAction(addBible);
    menuLibrary->addSeparator();
    menuLibrary->addMenu(menuBibles);
    menuLibrary->addMenu(menuDictionaries);
    menuLibrary->addMenu(menuLexicas);
    menuLibrary->addMenu(menuOther);

    rebuildBibleMenu();
}

void MainWindow::createBibleActions()
{
    actionOpenDefaultBible = new QAction(tr("Open &Default Bible"), this);
    IconManager::instance()->bind(actionOpenDefaultBible, "book-open");
    actionOpenDefaultBible->setObjectName("actionOpenDefaultBible");
    actionOpenDefaultBible->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_B));
    actionOpenDefaultBible->setToolTip(tr("Open the general default bible in a new window"));
    actionOpenDefaultBible->setStatusTip(actionOpenDefaultBible->toolTip());
    connect(actionOpenDefaultBible, &QAction::triggered, this, [this]{
        openDefaultBible(DefaultBibleSettings::General);
    });

    menuDefaultBibles = new QMenu(tr("Default &Bibles"), this);
    menuDefaultBibles->setObjectName("menuDefaultBibles");
    // Rebuilt on every opening so it always reflects the settings.
    connect(menuDefaultBibles, &QMenu::aboutToShow, this, &MainWindow::rebuildDefaultBiblesMenu);
    rebuildDefaultBiblesMenu();

    bibleToolButton = new QToolButton(this);
    bibleToolButton->setObjectName("bibleToolButton");
    bibleToolButton->setPopupMode(QToolButton::MenuButtonPopup);
    bibleToolButton->setDefaultAction(actionOpenDefaultBible);
    bibleToolButton->setMenu(menuDefaultBibles);

    QAction *first = ui->toolBar->actions().value(0);
    ui->toolBar->insertWidget(first, bibleToolButton);
    ui->toolBar->insertSeparator(first);
}

void MainWindow::rebuildDefaultBiblesMenu()
{
    menuDefaultBibles->clear();
    ResourceRegistry *registry = ResourceRegistry::instance();

    const auto roles = DefaultBibleSettings::roles();
    for(DefaultBibleSettings::Role role : roles){
        const auto resolution = DefaultBibleSettings::resolve(role, *registry);
        QString text;
        switch(resolution.status){
        case DefaultBibleSettings::Status::Ok:
            text = tr("%1: %2").arg(DefaultBibleSettings::roleLabel(role),
                                    resolution.resource.displayName());
            break;
        case DefaultBibleSettings::Status::NotConfigured:
            text = tr("%1: not configured\u2026").arg(DefaultBibleSettings::roleLabel(role));
            break;
        case DefaultBibleSettings::Status::Missing:
            text = tr("%1: missing (%2)\u2026").arg(DefaultBibleSettings::roleLabel(role),
                                                    resolution.resourceId);
            break;
        }
        QAction *action = menuDefaultBibles->addAction(text);
        action->setData(DefaultBibleSettings::roleKey(role));
        if(role == DefaultBibleSettings::General)
            menuDefaultBibles->addSeparator();
        // Each entry opens a new bible window; without a usable
        // configuration the resource selection is offered instead.
        connect(action, &QAction::triggered, this, [this, role]{ openDefaultBible(role); });
    }

    menuDefaultBibles->addSeparator();
    QAction *choose = menuDefaultBibles->addAction(tr("Choose Bible\u2026"));
    connect(choose, &QAction::triggered, this, [this]{ chooseAndOpenBible(); });
    QAction *add = menuDefaultBibles->addAction(tr("Add Local Bible\u2026"));
    add->setIcon(IconManager::instance()->icon("book-plus"));
    connect(add, &QAction::triggered, this, [this]{
        const BibleResource resource =
            BibleChooserDialog::addLocalBible(ResourceRegistry::instance(), this);
        if(resource.isValid())
            openBible(resource);
    });
    QAction *configure = menuDefaultBibles->addAction(tr("Configure Default Bibles\u2026"));
    configure->setIcon(IconManager::instance()->icon("settings"));
    connect(configure, &QAction::triggered, this, &MainWindow::showBibleSettings);
}

void MainWindow::rebuildBibleMenu()
{
    if(!menuBibles)
        return;
    menuBibles->clear();

    const QList<BibleResource> resources = ResourceRegistry::instance()->resources();
    if(resources.isEmpty()){
        QAction *none = menuBibles->addAction(tr("No local bibles found"));
        none->setEnabled(false);
        return;
    }

    // Grouped by language; every entry opens a new bible window.
    QMap<QString, QMenu *> languageMenus;
    for(const BibleResource &resource : resources){
        QMenu *menu = languageMenus.value(resource.languageName());
        if(!menu){
            menu = menuBibles->addMenu(resource.languageName());
            languageMenus.insert(resource.languageName(), menu);
        }
        QAction *action = menu->addAction(resource.displayName());
        action->setToolTip(QDir::toNativeSeparators(resource.path));
        const QString id = resource.id;
        connect(action, &QAction::triggered, this, [this, id]{
            openBible(ResourceRegistry::instance()->resource(id));
        });
    }
}

BibleWindow *MainWindow::openBible(const BibleResource &resource, const QString &bookKey)
{
    if(!resource.isValid()){
        QMessageBox::warning(this, tr("Bible"),
            tr("The selected bible is not available."));
        return nullptr;
    }

    auto *bible = new BibleWindow;
    QString error;
    if(!bible->openResource(resource, bookKey, &error)){
        delete bible;
        QMessageBox::warning(this, tr("Bible"),
            tr("%1 cannot be opened:\n%2").arg(resource.displayName(), error));
        return nullptr;
    }

    QMdiSubWindow *window = mdiArea->addSubWindow(bible);
    window->setWindowIcon(QIcon(":/appicon/assets/icons/24.png"));
    window->setAttribute(Qt::WA_DeleteOnClose);
    window->setMinimumSize(300, 300);
    window->show();

    connect(bible, &BibleWindow::passageChanged, this, [bible]{
        DefaultBibleSettings::setLastPassage(bible->passage());
    });
    DefaultBibleSettings::setLastPassage(bible->passage());
    statusBar()->showMessage(tr("Opened %1").arg(resource.displayName()), 3000);
    return bible;
}

BibleWindow *MainWindow::openBibleFile(const QString &fileName)
{
    ResourceRegistry *registry = ResourceRegistry::instance();
    BibleResource resource = registry->resourceForPath(fileName);
    QString bookKey;
    if(!resource.isValid()){
        QString error;
        resource = ResourceRegistry::probe(fileName, &error);
        if(!resource.isValid()){
            QMessageBox::warning(this, tr("Bible"),
                tr("The file cannot be opened as a bible.\n%1").arg(error));
            return nullptr;
        }
    }
    // A single Tanach-XML file opens its book within the Tanach resource.
    if(resource.format == QLatin1String("tanach-xml") && QFileInfo(fileName).isFile())
        bookKey = QFileInfo(fileName).fileName();
    return openBible(resource, bookKey);
}

BibleWindow *MainWindow::chooseAndOpenBible(bool offerDefault)
{
    BibleChooserDialog dialog(ResourceRegistry::instance(), this);
    dialog.setUseAsGeneralDefault(offerDefault);
    if(dialog.exec() != QDialog::Accepted)
        return nullptr;
    const BibleResource resource = dialog.selectedResource();
    if(!resource.isValid())
        return nullptr;
    if(dialog.useAsGeneralDefault())
        DefaultBibleSettings::setResourceId(DefaultBibleSettings::General, resource.id);
    return openBible(resource);
}

BibleWindow *MainWindow::openDefaultBible(DefaultBibleSettings::Role role)
{
    const auto resolution = DefaultBibleSettings::resolve(role, *ResourceRegistry::instance());
    switch(resolution.status){
    case DefaultBibleSettings::Status::Ok:
        return openBible(resolution.resource);
    case DefaultBibleSettings::Status::Missing:
        QMessageBox::warning(this, tr("Default Bible"),
            tr("The configured %1 (%2) is not available.\n"
               "Please choose another bible.")
                .arg(DefaultBibleSettings::roleLabel(role), resolution.resourceId));
        break;
    case DefaultBibleSettings::Status::NotConfigured:
        break;
    }
    // Nothing usable configured: offer the resource selection.
    return chooseAndOpenBible(role == DefaultBibleSettings::General);
}

void MainWindow::openStartupBible()
{
    ResourceRegistry *registry = ResourceRegistry::instance();
    if(DefaultBibleSettings::restoreLastPassage()){
        const auto passage = DefaultBibleSettings::lastPassage();
        const BibleResource resource = registry->resource(passage.resourceId);
        if(resource.isValid()){
            if(BibleWindow *bible = openBible(resource, passage.bookKey))
                bible->goTo(passage.bookKey, passage.chapter, passage.verse);
            return;
        }
    }
    if(DefaultBibleSettings::openOnStartup()){
        const auto resolution = DefaultBibleSettings::resolve(DefaultBibleSettings::General, *registry);
        if(resolution.status == DefaultBibleSettings::Status::Ok)
            openBible(resolution.resource);
        else
            statusBar()->showMessage(tr("No general default bible is available."), 5000);
    }
}

void MainWindow::addPdf(QString fileName){
    //creates a window for display pdf files
    fileNew();

    //add pdf relevant icons
    gridLayout = new QGridLayout();
    QSpacerItem *spacerItem;

    //editor icons
    hBoxLayoutTextedit = new QHBoxLayout(); //new HBoxLayout for Pushbuttons

    //Search input
    QLineEdit *lineEditSearch = new QLineEdit();

    //Serch button
    QPushButton *btnSearch = new QPushButton();
    btnSearch->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/find.png"));
    btnSearch->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    //divider

    //begin button
    QPushButton *btnBegin = new QPushButton();
    btnBegin->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/go-top.png"));
    btnBegin->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);

    //end button
    QPushButton *btnEnd = new QPushButton();
    btnEnd->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/go-bottom.png"));
    btnEnd->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);

    //page up
    QPushButton *btnUp = new QPushButton();
    btnUp->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/go-up.png"));
    btnUp->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);

    //page down
    QPushButton *btnDown = new QPushButton();
    btnDown->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/go-down.png"));
    btnDown->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);

    //page input
    QLineEdit *lineEditPage = new QLineEdit();

    //TODO: sidebar with bookmarks

    //add buttons to menu
    hBoxLayoutTextedit->addWidget(lineEditSearch);
    hBoxLayoutTextedit->addWidget(btnSearch);
    hBoxLayoutTextedit->addSpacerItem(spacerItem);
    hBoxLayoutTextedit->addWidget(btnBegin);
    hBoxLayoutTextedit->addWidget(btnUp);
    hBoxLayoutTextedit->addWidget(lineEditPage);
    hBoxLayoutTextedit->addWidget(btnDown);
    hBoxLayoutTextedit->addWidget(btnEnd);

    //add all hBoxlayouts to gridlayout
    gridLayout->addLayout(hBoxLayoutTextedit,0,0);


    //Widget als central widget
    widget = new QWidget();
    widget->setLayout(gridLayout);
    //widget->setLayout()

    //TODO: load pdf
    //XXX pdfReader* reader = new pdfReader();
    //XXX reader->load(fileName);

}


void MainWindow::on_action_New_triggered()
{
    //trigger from
    fileNew();
}

void MainWindow::cut(){
    if(QTextEdit *view = activeTextView()) view->cut();
}

void MainWindow::copy(){
    if(QTextEdit *view = activeTextView()) view->copy();
}

void MainWindow::paste(){
    if(QTextEdit *view = activeTextView()) view->paste();
}

