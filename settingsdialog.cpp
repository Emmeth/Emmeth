/*********************************
 *
 * settingsdialog.cpp
 *
 * (C) Benjamin Schnabel, 2016
 *
 * LGPL
 *
 * manages the settings.
 *
 **********************************/

#include "settingsdialog.h"
#include "thememanager.h"
#include <QWidget>
#include <QtWidgets>
#include <QStringList>
#include <QObject>
#include <QSettings>
#include <QApplication>
#include <QDebug>

SettingsDialog::SettingsDialog(QWidget* parent) : QWidget(parent)
{   //constructor
    //TODO: Close the Dialog if the Mainwindow is closed.

    //latinFont = new QFont(); //initialize Font
    //Dialog GUI
    setWindowTitle(QObject::tr("Settings"));
    setWindowIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/system-run.png"));
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowFlags(Qt::Window);

    //languages list
    QStringList languages;
    languages << "English" << "Deutsch" << "עברית" << "Polski";
    cmbLanguages = new QComboBox();
    cmbLanguages->addItems(languages);

    //create buttons
    QPushButton *btnOk = new QPushButton();
    btnOk->setText(QObject::tr("Ok"));
    QPushButton *btnCancel = new QPushButton();
    btnCancel->setText(QObject::tr("Cancel"));
    QPushButton *btnSave = new QPushButton();
    btnSave->setText(QObject::tr("Save"));  

    //add the buttons to the layout
    //XXX QHBoxLayout *hBoxLayout = new QHBoxLayout();
    //XXX hBoxLayout->addWidget(btnOk);
    //XXX hBoxLayout->addWidget(btnCancel);
    //XXX hBoxLayout->addWidget(btnSave);

    QVBoxLayout *vBoxLayout = new QVBoxLayout();
    vBoxLayout->addWidget(cmbLanguages);


    //layout for the general settings

    //system wide font settings

    //latin text font settings
    //font family
    QLabel *latinFontSettingsLabel = new QLabel(this);
    latinFontSettingsLabel->setText("Latin Font Settings");
    latinFontSettingsLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);

    //XXX for testing create a font Dialog
    QPushButton *fontDialogButton = new QPushButton("Open Fonts Dialog", this);

    connect(fontDialogButton, SIGNAL(clicked()), this, SLOT(openFontDialog()) );

    //Font
    QFontComboBox *fontComboBox = new QFontComboBox(this);
    fontComboBox->setWritingSystem(QFontDatabase::Latin);

    //font size
    QComboBox *fontSizeComboBox = new QComboBox(this); //TODO: declare in Header file
    fontSizeComboBox->setEditable(true);
    fontSizeComboBox->setInsertPolicy(QComboBox::InsertAlphabetically);
    fontSizeComboBox->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    fontSizeComboBox->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);

    QStringList fontSizes;
    fontSizes << "8" << "9" << "10" << "11" << "12" << "14" << "16" << "18" << "20" << "22" << "24" << "26" << "28" << "36" << "48" << "72";
    fontSizeComboBox->insertItems(0,fontSizes);

    QHBoxLayout *fontsLayout = new QHBoxLayout();
    fontsLayout->addWidget(fontDialogButton);
    fontsLayout->addWidget(latinFontSettingsLabel);
    fontsLayout->addWidget(fontComboBox);
    fontsLayout->addWidget(fontSizeComboBox);

    QLabel *themeLabel = new QLabel(tr("Appearance"), this);
    cmbTheme = new QComboBox(this);
    cmbTheme->addItem(tr("Light"));
    cmbTheme->addItem(tr("Dark"));
    cmbTheme->addItem(tr("System"));
    if(auto *tm = ThemeManager::instance())
        cmbTheme->setCurrentIndex(static_cast<int>(tm->currentTheme()));

    QHBoxLayout *themeLayout = new QHBoxLayout();
    themeLayout->addWidget(themeLabel);
    themeLayout->addWidget(cmbTheme);
    themeLayout->addStretch();

    QVBoxLayout *generalLayout = new QVBoxLayout();
    generalLayout->addLayout(fontsLayout);
    generalLayout->addLayout(themeLayout);
    generalLayout->addStretch();

    QGroupBox *groupBoxLanguages = new QGroupBox(tr("Languages"));
    groupBoxLanguages->setLayout(vBoxLayout);

    QGroupBox *groupBoxGeneral = new QGroupBox(tr("General"));
    groupBoxGeneral->setLayout(generalLayout);

    QTabWidget *tabs = new QTabWidget();
    tabs->setContentsMargins(0,0,0,0);
    tabs->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    tabs->addTab(groupBoxGeneral, tr("General"));
    tabs->addTab(groupBoxLanguages, tr("Languages"));

     //GridLayout as master
    QGridLayout *layout = new QGridLayout();
    //Header label
    QLabel *header = new QLabel();
    //default header
    header->setText(tr("General"));

    //Search input field
    QLineEdit *searchInput = new QLineEdit();
    searchInput->setPlaceholderText(tr("search"));

    //ListWidget on the left side
    QListWidget *listWidget = new QListWidget();
    //Add the corresponding items.
    new QListWidgetItem(tr("General"), listWidget);
    new QListWidgetItem(tr("Editor"), listWidget);
    new QListWidgetItem(tr("Languages"), listWidget);

    //XXX QVBoxLayout *layout = new QVBoxLayout();
    //XXX layout->addWidget(tabs);
    //XXX layout->addLayout(hBoxLayout);

    layout->addWidget(searchInput,0,0);
    layout->addWidget(listWidget,1,0,2,1);
    layout->addWidget(header,0,1);
    layout->addWidget(tabs,1,1,1,3);
    layout->addWidget(btnSave,3,0);
    QSpacerItem *spacer = new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::MinimumExpanding);
    layout->addItem(spacer,3,1);
    layout->addWidget(btnCancel,3,2);
    layout->addWidget(btnOk,3,3);

    setLayout(layout);

    setMinimumSize(500,200);
    show();
    raise();
    activateWindow();
    setFocus();

    connect(btnOk, &QPushButton::clicked, this, &SettingsDialog::okButton);
    connect(btnCancel, &QPushButton::clicked, this, &SettingsDialog::cancelButton);
    connect(btnSave, &QPushButton::clicked, this, &SettingsDialog::saveButton);

    loadSettings();

}

SettingsDialog::~SettingsDialog(){
    //destructor
}

void SettingsDialog::loadSettings(){
    //loads the settings
    qDebug() << "load Settings";
    QSettings settings;
    settings.setDefaultFormat(QSettings::NativeFormat);
    settings.beginGroup("Common");
    QString sLanguage = settings.value("language").toString();
    settings.endGroup();
    qDebug() << sLanguage;
    qDebug() << settings.allKeys();

    //select the right language
    if(sLanguage.isNull() == false){
        cmbLanguages->setCurrentText(sLanguage);
    }

    //TODO: apply the language to the system.
}

void SettingsDialog::saveSettings(){
    QSettings settings;

    settings.beginGroup("Common");
    settings.setValue("language", cmbLanguages->currentText());
    settings.endGroup();

    if(auto *tm = ThemeManager::instance()){
        tm->setTheme(static_cast<ThemeManager::Theme>(cmbTheme->currentIndex()));
        tm->saveToSettings();
    }
}

void SettingsDialog::closeDialog(){
   //close the dialog properly
   close();
   qDebug() << "Settings closed";
}

void SettingsDialog::okButton(){
    //ok button, saves and closes the dialog
    saveSettings();
    closeDialog();
}

void SettingsDialog::cancelButton(){
    //cancel button, closes without saving
    closeDialog();
}

void SettingsDialog::saveButton(){
    //save button, saves only
    saveSettings();
}

void SettingsDialog::openFontDialog(){
    //opens the font dialog
    bool ok;

    QFont font = QFontDialog::getFont(&ok, QFont("Arial", 10), this, "Select Latin Font");
    latinFont = font; //TODO: refactor for general use.
}

void SettingsDialog::loadGeneralTab(){

}
