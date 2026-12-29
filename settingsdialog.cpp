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
#include "scriptfontsettings.h"
#include "biblechooserdialog.h"
#include "defaultbiblesettings.h"
#include "pathmanager.h"
#include "resourceregistry.h"
#include <QWidget>
#include <QtWidgets>
#include <QStandardItemModel>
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

    cmbLanguages = new QComboBox();
    cmbLanguages->addItem(tr("System language"), QString());
    cmbLanguages->addItem(QStringLiteral("English"), QStringLiteral("en"));
    cmbLanguages->addItem(QStringLiteral("Deutsch"), QStringLiteral("de"));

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


    QStringList fontSizes;
    fontSizes << "8" << "9" << "10" << "11" << "12" << "14" << "16" << "18"
              << "20" << "22" << "24" << "26" << "28" << "36" << "48" << "72";

    static const QFontDatabase::WritingSystem kWritingSystems[] = {
        QFontDatabase::Latin, QFontDatabase::Hebrew,
        QFontDatabase::Greek, QFontDatabase::Syriac
    };

    static const QStringList kRecommended[] = {
        // Latin
        {QStringLiteral("Times New Roman"), QStringLiteral("Georgia"),
         QStringLiteral("Gentium Plus"), QStringLiteral("Palatino"),
         QStringLiteral("Cardo"), QStringLiteral("EB Garamond")},
        // Hebrew
        {QStringLiteral("SBL Hebrew"), QStringLiteral("Ezra SIL"),
         QStringLiteral("Frank Ruehl"), QStringLiteral("David"),
         QStringLiteral("Noto Sans Hebrew"), QStringLiteral("Noto Serif Hebrew")},
        // Greek
        {QStringLiteral("SBL Greek"), QStringLiteral("Gentium Plus"),
         QStringLiteral("GFS Didot"), QStringLiteral("Cardo"),
         QStringLiteral("Noto Sans"), QStringLiteral("Noto Serif")},
        // Syriac
        {QStringLiteral("Estrangelo Edessa"), QStringLiteral("Noto Sans Syriac"),
         QStringLiteral("Serto Jerusalem"), QStringLiteral("East Syriac Adiabene"),
         QStringLiteral("Serto Batnan")}
    };

    const QStringList allFamilies = QFontDatabase::families();

    auto *fontsForm = new QFormLayout();
    for(int i = 0; i < ScriptFontSettings::ScriptCount; ++i){
        const auto script = static_cast<ScriptFontSettings::Script>(i);
        const QFont current = ScriptFontSettings::instance().font(script);
        const QStringList compatible = QFontDatabase::families(kWritingSystems[i]);

        auto *fontCombo = new QComboBox(this);
        fontCombo->setEditable(false);
        fontCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        fontCombo->setMinimumContentsLength(20);

        // Recommended fonts (only those actually installed)
        bool hasRecommended = false;
        for(const QString &family : kRecommended[i]){
            if(allFamilies.contains(family)){
                if(!hasRecommended){
                    fontCombo->addItem(tr("— Recommended —"), QString());
                    auto *model = qobject_cast<QStandardItemModel*>(fontCombo->model());
                    if(model){
                        auto *item = model->item(fontCombo->count() - 1);
                        item->setEnabled(false);
                        QFont headerFont = item->font();
                        headerFont.setBold(true);
                        item->setFont(headerFont);
                    }
                    hasRecommended = true;
                }
                fontCombo->addItem(family, family);
            }
        }

        // All compatible fonts
        fontCombo->addItem(hasRecommended ? tr("— All —") : tr("— Fonts —"), QString());
        {
            auto *model = qobject_cast<QStandardItemModel*>(fontCombo->model());
            if(model){
                auto *item = model->item(fontCombo->count() - 1);
                item->setEnabled(false);
                QFont headerFont = item->font();
                headerFont.setBold(true);
                item->setFont(headerFont);
            }
        }
        for(const QString &family : compatible){
            if(!kRecommended[i].contains(family))
                fontCombo->addItem(family, family);
        }

        // Select current font
        int idx = fontCombo->findData(current.family());
        if(idx < 0) idx = fontCombo->findText(current.family());
        if(idx >= 0) fontCombo->setCurrentIndex(idx);

        auto *sizeCombo = new QComboBox(this);
        sizeCombo->setEditable(true);
        sizeCombo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        sizeCombo->insertItems(0, fontSizes);
        sizeCombo->setCurrentText(QString::number(current.pointSize()));

        auto *row = new QHBoxLayout();
        row->addWidget(fontCombo, 1);
        row->addWidget(sizeCombo);

        fontsForm->addRow(ScriptFontSettings::scriptName(script) + QLatin1Char(':'), row);
        m_scriptFontCombos[i] = fontCombo;
        m_scriptSizeCombos[i] = sizeCombo;
    }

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
    generalLayout->addLayout(fontsForm);
    generalLayout->addLayout(themeLayout);
    generalLayout->addStretch();

    QGroupBox *groupBoxLanguages = new QGroupBox(tr("Languages"));
    groupBoxLanguages->setLayout(vBoxLayout);

    QGroupBox *groupBoxGeneral = new QGroupBox(tr("General"));
    groupBoxGeneral->setLayout(generalLayout);

    QTabWidget *tabs = new QTabWidget();
    m_tabs = tabs;
    tabs->setContentsMargins(0,0,0,0);
    tabs->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    tabs->addTab(groupBoxGeneral, tr("General"));
    tabs->addTab(createBiblesPage(), tr("Bibles"));
    tabs->addTab(groupBoxLanguages, tr("Languages"));

     //GridLayout as master
    QGridLayout *layout = new QGridLayout();
    //Header label
    QLabel *header = new QLabel();
    m_header = header;
    //default header
    header->setText(tr("General"));

    //Search input field
    QLineEdit *searchInput = new QLineEdit();
    searchInput->setPlaceholderText(tr("search"));

    //ListWidget on the left side
    QListWidget *listWidget = new QListWidget();
    m_pages = listWidget;
    //Add the corresponding items (same order as the tabs).
    new QListWidgetItem(tr("General"), listWidget);
    new QListWidgetItem(tr("Bibles"), listWidget);
    new QListWidgetItem(tr("Languages"), listWidget);
    connect(listWidget, &QListWidget::currentRowChanged, this, [this](int row){
        if(row >= 0) selectPage(static_cast<Page>(row));
    });
    connect(tabs, &QTabWidget::currentChanged, this, [this](int index){
        if(index >= 0) selectPage(static_cast<Page>(index));
    });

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

    setMinimumSize(640,360);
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
    QSettings settings;
    const QString language = settings.value("Common/language").toString();
    int index = cmbLanguages->findData(language);
    if(index >= 0)
        cmbLanguages->setCurrentIndex(index);
}

void SettingsDialog::saveSettings(){
    QSettings settings;

    const QString oldLanguage = settings.value("Common/language").toString();
    const QString newLanguage = cmbLanguages->currentData().toString();
    settings.setValue("Common/language", newLanguage);

    if(auto *tm = ThemeManager::instance()){
        tm->setTheme(static_cast<ThemeManager::Theme>(cmbTheme->currentIndex()));
        tm->saveToSettings();
    }

    for(int i = 0; i < ScriptFontSettings::ScriptCount; ++i){
        const auto script = static_cast<ScriptFontSettings::Script>(i);
        const QString family = m_scriptFontCombos[i]->currentData().toString();
        if(family.isEmpty()) continue;
        QFont font(family);
        font.setPointSize(m_scriptSizeCombos[i]->currentText().toInt());
        ScriptFontSettings::instance().setFont(script, font);
    }
    ScriptFontSettings::instance().saveToSettings();

    saveBibleSettings();

    if(oldLanguage != newLanguage)
        QMessageBox::information(this, tr("Language Changed"),
            tr("The language will be applied the next time you start Emmeth."));
}

void SettingsDialog::selectPage(Page page)
{
    const int index = static_cast<int>(page);
    if(m_tabs && m_tabs->currentIndex() != index)
        m_tabs->setCurrentIndex(index);
    if(m_pages && m_pages->currentRow() != index)
        m_pages->setCurrentRow(index);
    if(m_header && m_tabs)
        m_header->setText(m_tabs->tabText(index));
}

QWidget *SettingsDialog::createBiblesPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);

    auto *form = new QFormLayout;
    const auto roles = DefaultBibleSettings::roles();
    for(DefaultBibleSettings::Role role : roles){
        auto *combo = new QComboBox(page);
        combo->setObjectName(QStringLiteral("defaultBible_") + DefaultBibleSettings::roleKey(role));
        combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        combo->setMinimumContentsLength(28);
        auto *status = new QLabel(page);
        status->setWordWrap(true);
        auto *cell = new QVBoxLayout;
        cell->setSpacing(2);
        cell->addWidget(combo);
        cell->addWidget(status);
        form->addRow(DefaultBibleSettings::roleLabel(role) + QLatin1Char(':'), cell);
        m_bibleCombos.insert(role, combo);
        m_bibleStatus.insert(role, status);
        connect(combo, &QComboBox::currentIndexChanged, this, &SettingsDialog::updateBibleStatus);
    }
    layout->addLayout(form);

    m_openOnStartup = new QCheckBox(tr("Open the general default bible at startup"), page);
    m_openOnStartup->setChecked(DefaultBibleSettings::openOnStartup());
    m_restorePassage = new QCheckBox(tr("Restore the last bible passage"), page);
    m_restorePassage->setChecked(DefaultBibleSettings::restoreLastPassage());
    layout->addWidget(m_openOnStartup);
    layout->addWidget(m_restorePassage);

    auto *buttons = new QHBoxLayout;
    auto *addButton = new QPushButton(tr("Add Local Bible\u2026"), page);
    connect(addButton, &QPushButton::clicked, this, &SettingsDialog::addLocalBible);
    const QString library = PathManager::libraryRoot();
    auto *libraryLabel = new QLabel(library.isEmpty()
                                        ? tr("No local library found.")
                                        : tr("Library: %1").arg(QDir::toNativeSeparators(library)), page);
    libraryLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    buttons->addWidget(addButton);
    buttons->addWidget(libraryLabel, 1);
    layout->addLayout(buttons);
    layout->addStretch();

    connect(ResourceRegistry::instance(), &ResourceRegistry::resourcesChanged,
            this, &SettingsDialog::populateBibleCombos);
    populateBibleCombos();
    return page;
}

void SettingsDialog::populateBibleCombos()
{
    const QList<BibleResource> resources = ResourceRegistry::instance()->resources();
    for(auto it = m_bibleCombos.cbegin(); it != m_bibleCombos.cend(); ++it){
        const auto role = static_cast<DefaultBibleSettings::Role>(it.key());
        QComboBox *combo = it.value();

        // Keep a pending (unsaved) selection across refreshes.
        const QString selected = combo->count() > 0 ? combo->currentData().toString()
                                                    : DefaultBibleSettings::effectiveResourceId(
                                                          role, *ResourceRegistry::instance());

        const QSignalBlocker blocker(combo);
        combo->clear();
        const QList<BibleResource> candidates = DefaultBibleSettings::candidates(role, resources);
        combo->addItem(candidates.isEmpty() ? tr("(no suitable bible available)")
                                            : tr("(not configured)"), QString());
        for(const BibleResource &resource : candidates)
            combo->addItem(resource.displayName(), resource.id);

        int index = combo->findData(selected);
        if(index < 0 && !selected.isEmpty()){
            // Configured, but not available any more: keep it visible.
            combo->addItem(tr("Missing: %1").arg(selected), selected);
            index = combo->count() - 1;
        }
        combo->setCurrentIndex(qMax(0, index));
        combo->setEnabled(combo->count() > 1);
    }
    updateBibleStatus();
}

void SettingsDialog::updateBibleStatus()
{
    ResourceRegistry *registry = ResourceRegistry::instance();
    for(auto it = m_bibleCombos.cbegin(); it != m_bibleCombos.cend(); ++it){
        QLabel *status = m_bibleStatus.value(it.key());
        const QString id = it.value()->currentData().toString();
        if(it.value()->count() <= 1){
            status->setText(tr("No suitable local bible. Use \u201cAdd Local Bible\u2026\u201d."));
        } else if(!id.isEmpty() && !registry->resource(id).isValid()){
            status->setText(tr("The configured bible is not available. Choose another one "
                               "or restore the file."));
        } else {
            status->clear();
        }
        status->setVisible(!status->text().isEmpty());
    }
}

void SettingsDialog::addLocalBible()
{
    BibleChooserDialog::addLocalBible(ResourceRegistry::instance(), this);
}

void SettingsDialog::saveBibleSettings()
{
    for(auto it = m_bibleCombos.cbegin(); it != m_bibleCombos.cend(); ++it){
        const auto role = static_cast<DefaultBibleSettings::Role>(it.key());
        const QString id = it.value()->currentData().toString();
        // Keep an untouched built-in default implicit (e.g. SBLGNT not yet installed).
        if(!DefaultBibleSettings::isExplicit(role)
           && id == DefaultBibleSettings::effectiveResourceId(role, *ResourceRegistry::instance()))
            continue;
        DefaultBibleSettings::setResourceId(role, id);
    }
    if(m_openOnStartup)
        DefaultBibleSettings::setOpenOnStartup(m_openOnStartup->isChecked());
    if(m_restorePassage)
        DefaultBibleSettings::setRestoreLastPassage(m_restorePassage->isChecked());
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
}

void SettingsDialog::loadGeneralTab(){

}
