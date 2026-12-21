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
    addBooksToMenuBar();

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

    QSettings settings;
    restoreGeometry(settings.value("window/geometry").toByteArray());
    restoreState(settings.value("window/state").toByteArray());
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
    return textEdit;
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
    if(ending == "pdf"){    //load reader classes and render by the reader.
        //construct new window and menu for pdf
        addPdf(fileName);


    }

    /***************************************************
     * if the file is of type xml => load the xml parser
     *
     */

    if(ending == "xml"){
        // opening xml file
        // same as emmeth file (.emt)

        qDebug() << "reading xml file.";
        statusBar()->showMessage("opening document", 3000);
        qDebug() << fileName;
        //read the content and more
        xmlReader *reader = new xmlReader();
        QString result = reader->load(fileName);

        // If the file returns nothing,
        // don't continue.
        if(!result.isEmpty()){
            chapterVerses = reader->readChapterVerses(fileName);
            bookName = reader->readBookTitle(fileName);

            // build UI
            //XXX if(newFile == true){
            createMdiArea(result);
            //XXX }

            if(!bookName.isEmpty()){
                cmbBook->blockSignals(true);
                cmbChapter->blockSignals(true);
                cmbVerse->blockSignals(true);

                cmbBook->setCurrentIndex(cmbBook->findText(bookName));

                cmbChapter->clear();
                for(int i = 1; i <= chapterVerses.count(); i++){
                    cmbChapter->addItem(QString::number(i));
                }

                cmbVerse->clear();
                if(!chapterVerses.isEmpty()){
                    for(int i = 1; i <= chapterVerses[0].toInt(); i++){
                        cmbVerse->addItem(QString::number(i));
                    }
                }

                cmbBook->blockSignals(false);
                cmbChapter->blockSignals(false);
                cmbVerse->blockSignals(false);
            }
        }else {
           QErrorMessage *errorMessage = new QErrorMessage(this);
           errorMessage->showMessage(QString("Could not open file"));
        }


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
 * @desc  used to display mdiArea
 *
 * @brief MainWindow::display
 * @param string
 */
void MainWindow::display(QString string){

    //TODO: delete
    createMdiArea("");

}

/**
 * @desc  create an MdiArea.
 * @brief MainWindow::createMdiArea
 * @param content
 */

void MainWindow::createMdiArea(QString content){
    //creates the MdiArea

    //Widget als central widget
    QWidget *widget = new QWidget();
    //create mdiSubWindow
    //XXX subWindow = new QMdiSubWindow(mdiArea);
    QWidget *subWindow = new QWidget(this);
    gridLayout = new QGridLayout();
    gridLayout->setColumnStretch(0,1);
    gridLayout->setOriginCorner(Qt::TopRightCorner);

    //create the search bar.
    createSearchArea();

    //create Textedit
    textEdit = new QTextEdit(subWindow);
    textEdit->setText(content);
    textEdit->setReadOnly(true);

    textEdit->setAutoFillBackground(true);

    //create context menu
    textEdit->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(textEdit, &QWidget::customContextMenuRequested,
            this, &MainWindow::showContextMenu);

    //Align scrollbar to the left for Hebrew
    textEdit->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QScrollBar* scrollBar = textEdit->verticalScrollBar();
    gridLayout->addWidget(scrollBar,1,1);

    //TODO: set font in the settings.
    QFont fontHebrew = QFont("SBL Hebrew");
    QFont fontGreek = QFont("SBL Greek");
    QFont fontLatin = QFont("Roboto");
    QFont fontArabic = QFont("Traditional Arabic");
    QFont fontSyriac = QFont("Estrangelo (V1.1) Standard");
    QString languageFamily; //FIXME: get the font from the settings.

    font.setPixelSize(20); //FIXME
    
    if(languageFamily == "hebrew"){
        textEdit->setFont(fontHebrew);
    }
    if(languageFamily == "greek"){
        textEdit->setFont(fontGreek);
    }
    if(languageFamily == "latin"){
        textEdit->setFont(fontLatin);
    }
    if(languageFamily == "arabic"){
        textEdit->setFont(fontArabic);
    }
    if(languageFamily == "syriac"){
        textEdit->setFont(fontSyriac);
    }


    //mdiSubWindow->setWindowTitle(fileName);
    subWindow->setWindowIcon(QIcon(":/appicon/assets/icons/24.png"));
    subWindow->setWindowState(Qt::WindowNoState);
    subWindow->setAttribute(Qt::WA_DeleteOnClose);
    //mdiSubWindow->setLayout();

    //XXX mdiArea->addSubWindow(subWindow);
    gridLayout->addWidget(textEdit,1,0);

    widget->setLayout(gridLayout);
    widget->setParent(this);
    widget->setMinimumSize(300,300);
    widget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    widget->setWindowFlags(Qt::Window);
    widget->show();

    //XXX subWindow->setLayout(gridLayout);

    //XXX setCentralWidget(widget);
    //XXX subWindow->setMinimumSize(300,300);
    //XXX subWindow->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    
    
    //XXX subWindow->show();

}

/**
 * @desc  Create a new search Area
 * Should run on default.
 * @brief MainWindow::createNewSearchArea
 */

void MainWindow::createSearchArea(){
    //creates the search bar on top of the mdiSubWindow
    //below there nees to the be the text edit

    QHBoxLayout *hBoxLayout = new QHBoxLayout();

    QPushButton *btnSearch = new QPushButton("&Search");
    btnSearch->setIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/find.png"));
    QComboBox *cmbSearch = new QComboBox();
    cmbSearch->setEditable(true);
    cmbSearch->setMinimumContentsLength(30);
    cmbBook = new QComboBox();
    cmbChapter = new QComboBox();
    cmbVerse = new QComboBox();

    cmbSearch->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    cmbBook->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    cmbChapter->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    cmbVerse->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    QSpacerItem *spacerItem = new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum);

    //hboxlayout
    hBoxLayout->addWidget(cmbSearch);
    hBoxLayout->addWidget(btnSearch);
    hBoxLayout->addWidget(cmbBook);
    hBoxLayout->addWidget(cmbChapter);
    hBoxLayout->addWidget(cmbVerse);
    hBoxLayout->addSpacerItem(spacerItem);

    gridLayout->addLayout(hBoxLayout,0,0);

    cmbBook->blockSignals(true);
    cmbChapter->blockSignals(true);
    cmbVerse->blockSignals(true);
    getBookNames();
    cmbBook->blockSignals(false);
    cmbChapter->blockSignals(false);
    cmbVerse->blockSignals(false);

    connect(cmbBook, &QComboBox::currentIndexChanged, this, &MainWindow::bookNameChanged);
    connect(cmbChapter, &QComboBox::currentIndexChanged, this, &MainWindow::on_action_cmbChapter_triggered);
    connect(cmbVerse, &QComboBox::currentIndexChanged, this, &MainWindow::on_action_cmbVerse_triggered);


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
    //TODO: print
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
    SettingsDialog *settings = new SettingsDialog(this);
    //settings->show();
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
 * @desc Displays an info about the book.
 * @brief MainWindow::bookInfo
 */
void MainWindow::bookInfo(){
    QDialog *bookInfo = new QDialog();

    //QLabel *label = new QLabel();
    xmlReader *reader = new xmlReader();

    QString result = reader->loadInfo(QDir(PathManager::biblesDirectory()).filePath("tanach-xml/Genesis.xml"));
    //label->setText(result);

    textEdit->setText(result);
    qDebug() << result;

    gridLayout = new QGridLayout();
    QPushButton *btnClose = new QPushButton();
    btnClose->setText(tr("&Close"));

    gridLayout->addWidget(textEdit);
    gridLayout->addWidget(btnClose);

    bookInfo->setLayout(gridLayout);
    bookInfo->setMinimumSize(200,200);
    bookInfo->setWindowTitle("Book Info");
    bookInfo->setWindowIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/gtk-info.png"));
    bookInfo->show();
    bookInfo->raise();
    QObject::connect(btnClose, SIGNAL(clicked(bool)),bookInfo, SLOT(close()));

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
    if(!textEdit) return;
    QFont font = textEdit->font();
    font.setPointSize(font.pointSize() + 1);
    textEdit->setFont(font);
}

void MainWindow::on_actionZoomOut_triggered()
{
    if(!textEdit) return;
    QFont font = textEdit->font();
    int size = qMax(8, font.pointSize() - 1);
    font.setPointSize(size);
    textEdit->setFont(font);
}

void MainWindow::on_actionZoomOriginal_triggered()
{
    if(!textEdit) return;
    QFont font = textEdit->font();
    font.setPointSize(12);
    textEdit->setFont(font);
}

void MainWindow::getBookNames()
{
    const QString bibles = PathManager::biblesDirectory();
    libraryBasePath = bibles.isEmpty() ? QString() : QDir(bibles).filePath("tanach-xml");
    QDir dir(libraryBasePath);

    if(libraryBasePath.isEmpty() || !dir.exists()){
        qDebug() << "Library path not found:" << libraryBasePath;
        return;
    }

    QStringList xmlFiles = dir.entryList({"*.xml"}, QDir::Files, QDir::Name);
    QStringList bookNames;
    for(const QString &file : xmlFiles){
        QString name = file.chopped(4);
        if(name.startsWith("Tanach") || name.endsWith(".DH"))
            continue;
        if(name.contains("_")){
            int lastUnderscore = name.lastIndexOf('_');
            QString suffix = name.mid(lastUnderscore + 1);
            bool isNumber = false;
            suffix.toInt(&isNumber);
            if(isNumber){
                QString base = name.left(lastUnderscore);
                base.replace("_", " ");
                name = suffix + " " + base;
            } else {
                name.replace("_", " ");
            }
        }
        bookNames << name;
    }
    cmbBook->insertItems(0, bookNames);
}

void MainWindow::bookNameChanged(){
    if(cmbBook->currentText()!= bookName){
        qDebug() << "Book Index Changed: " + cmbBook->currentText();
        qDebug() << "Book name:" + bookName;
        changeBook();
    }
}

void MainWindow::changeBook(){
    bookName = cmbBook->currentText();
    if(bookName.isEmpty() || libraryBasePath.isEmpty())
        return;

    QString xmlName = bookName;
    if(xmlName.at(0) == QLatin1Char('1') || xmlName.at(0) == QLatin1Char('2')){
        QChar number = xmlName.at(0);
        xmlName.remove(0, 2);
        xmlName.append("_");
        xmlName.append(number);
    }
    xmlName.replace(" ", "_");
    xmlName.append(".xml");

    QDir dir(libraryBasePath);
    QString fileName = dir.absoluteFilePath(xmlName);
    if(QFile::exists(fileName)){
        loadFile(fileName);
    } else {
        qWarning() << "Book file not found:" << fileName;
        statusBar()->showMessage(tr("Book file not found"), 3000);
    }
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

void MainWindow::on_action_cmbChapter_triggered(){
    //TODO: highlight it for 1 sec.
    changeChapter();
}

void MainWindow::on_action_cmbVerse_triggered(){
    //TODO: highlight it for 1 sec.
    changeVerse();
}

void MainWindow::changeChapter(){
    qDebug() << "Chapter index changed:" << cmbChapter->currentText();

    int chapterIdx = cmbChapter->currentIndex();
    if(chapterIdx >= 0 && chapterIdx < chapterVerses.count()){
        cmbVerse->blockSignals(true);
        cmbVerse->clear();
        int verseCount = chapterVerses[chapterIdx].toInt();
        for(int i = 1; i <= verseCount; i++){
            cmbVerse->addItem(QString::number(i));
        }
        cmbVerse->blockSignals(false);
    }

    textEdit->moveCursor(QTextCursor::Start);
    QString anchor = "ch_" + cmbChapter->currentText();
    textEdit->scrollToAnchor(anchor);
}

void MainWindow::changeVerse(){
    //changes the verse

    //FIXME: jumps back to chapter 1
    qDebug() << "Verse index changed: " << cmbVerse->currentText();
    textEdit->moveCursor(QTextCursor::Start);
    QString text = "c" + cmbChapter->currentText() + "_v" + cmbVerse->currentText();
    qDebug() << "Verse Text: " << text;
    textEdit->scrollToAnchor(text);
}

void MainWindow::textScrolled(){
    //calles when the the text is scrolled to update the book chapter and verses.

}

void MainWindow::addBooksToMenuBar(){
    //add book to the menu Bar
    //ToDO load lists from the downloaded book
    //Create multideimensional array for the content
    QStringList Categories;
    Categories << "Bibles" << "Dictionaries" << "Lexicas" << "Maps" << "Other";
    QStringList Languages;
    Languages << "English" << "Hebrew" << "German" << "Greek" << "French" << "Spanish" << "Arabic";
    Languages.sort();
    QStringList hebrewBibles;
    hebrewBibles << "Westminster Leningrad Codex" << "Aleppo Codex" << "BHS" << "Masoretic Text";
    hebrewBibles.sort();
    QStringList englishBibles;
    englishBibles << "King James" << "NIV" << "ESV";
    englishBibles.sort();
    QStringList germanBibles;
    germanBibles << "Luther 1912" << "Elberfelder" << "Buber-Rosenzweig" << "Hoffnung für alle" << "NGÜ" << "Schlacher 2000";
    //germanBibles.sort();
    QStringList greekBibles;
    greekBibles << "NA 28";
    greekBibles.sort();

    QMenu *menuLibrary;
    QMenu *menuBibles = new QMenu(tr("&Bibles"),this);
    QMenu *menuDictionaries = new QMenu(tr("&Dictionaries"),this);
    QMenu *menuLexicas = new QMenu(tr("&Lexicas"),this);
    QMenu *menuOther = new QMenu(tr("&Other"),this);

    menuLibrary = new QMenu(tr("&Library"), this);

    menuBar()->insertMenu(ui->menuTools->menuAction(), menuLibrary);
    menuLibrary->addMenu(menuBibles);
    menuLibrary->addMenu(menuDictionaries);
    menuLibrary->addMenu(menuLexicas);
    menuLibrary->addMenu(menuOther);

    QAction* wlc = new QAction("WLC",this);
    menuBibles->addAction(wlc);

    QAction* sblgnt = new QAction("SBLGNT",this);
    menuBibles->addAction(sblgnt);

    connect(wlc, &QAction::triggered, this, [this]() { defaultBook("wlc"); });
    connect(sblgnt, &QAction::triggered, this, [this]() { defaultBook("sblgnt"); });

    //TODO: dynamically add bibles from the library
    //menuBibles->addActions(germanBibles);
    QListIterator<QString>i(Languages);
    while(i.hasNext()){
        QMenu *newMenu = new QMenu(QString(i.next()),menuBibles);
        menuBibles->addMenu(newMenu);
    }

    //XXX
    //QListIterator<QString>j (germanBibles);
    //while(i.hasNext()){
    //    QAction *newAction = new QAction(QString(j.next()), newMenu);
    //    newMenu->addAction(newAction);
    //}

    //TODO: add a connector to each slot
    //XXX QList<QAction*> actions = newMenu->actions();
    //XXX qDebug() << actions;

}

void MainWindow::defaultBook(QString book){
    //default books from the Main Menu

    const QString bibles = PathManager::biblesDirectory();
    if(bibles.isEmpty()){
        QMessageBox::information(this, tr("Library"),
            tr("No local library was found."));
        return;
    }
    QString path;
    if(book == "wlc"){
        path = QDir(bibles).filePath("tanach-xml/Genesis.xml");
    }
    if(book == "sblgnt"){
        path = QDir(bibles).filePath("SBLGNTxml/sblgnt.xml");
    }
    if(!path.isEmpty()){
        qDebug() << "path:" << path;

        //load the File
        loadFile(path, true);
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

void MainWindow::showContextMenu(const QPoint &pt){
    if(!textEdit) return;
    QMenu *contextMenu = textEdit->createStandardContextMenu();
    contextMenu->exec(textEdit->mapToGlobal(pt));
    delete contextMenu;
}

