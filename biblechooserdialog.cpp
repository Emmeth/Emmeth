/*********************************
 *
 * biblechooserdialog.cpp
 *
 * Selection of a locally available bible resource.
 *
 **********************************/
#include "biblechooserdialog.h"

#include "pathmanager.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

BibleChooserDialog::BibleChooserDialog(ResourceRegistry *registry, QWidget *parent)
    : QDialog(parent)
    , m_registry(registry)
{
    setWindowTitle(tr("Choose Bible"));

    m_list = new QListWidget(this);
    m_info = new QLabel(this);
    m_info->setWordWrap(true);
    m_info->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_setDefault = new QCheckBox(tr("Use as general default bible"), this);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Open | QDialogButtonBox::Cancel, this);
    m_openButton = buttons->button(QDialogButtonBox::Open);
    QPushButton *addButton = buttons->addButton(tr("Add Local Bible\u2026"), QDialogButtonBox::ActionRole);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("Locally available bibles:"), this));
    layout->addWidget(m_list);
    layout->addWidget(m_info);
    layout->addWidget(m_setDefault);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(addButton, &QPushButton::clicked, this, &BibleChooserDialog::addClicked);
    connect(m_list, &QListWidget::itemSelectionChanged, this, &BibleChooserDialog::updateButtons);
    connect(m_list, &QListWidget::itemDoubleClicked, this, &QDialog::accept);
    connect(m_registry, &ResourceRegistry::resourcesChanged, this, &BibleChooserDialog::refresh);

    resize(520, 380);
    refresh();
}

void BibleChooserDialog::refresh()
{
    const QString previous = selectedResource().id;
    m_list->clear();

    const QList<BibleResource> resources = m_registry->resources();
    for(const BibleResource &resource : resources){
        auto *item = new QListWidgetItem(QStringLiteral("%1 \u2014 %2")
                                             .arg(resource.languageName(), resource.displayName()),
                                         m_list);
        item->setData(Qt::UserRole, resource.id);
        item->setToolTip(QDir::toNativeSeparators(resource.path));
        if(resource.id == previous)
            m_list->setCurrentItem(item);
    }
    if(!m_list->currentItem() && m_list->count() > 0)
        m_list->setCurrentRow(0);

    QStringList messages;
    if(resources.isEmpty()){
        const QString library = PathManager::libraryRoot();
        messages << (library.isEmpty()
                         ? tr("No local library was found. Use \u201cAdd Local Bible\u2026\u201d to register a bible file.")
                         : tr("No supported bible was found in %1. Use \u201cAdd Local Bible\u2026\u201d to register a bible file.")
                               .arg(QDir::toNativeSeparators(library)));
    }
    const QList<MissingResource> missing = m_registry->missingResources();
    for(const MissingResource &resource : missing){
        messages << tr("Not available: %1 (%2)")
                        .arg(resource.title.isEmpty() ? resource.id : resource.title,
                             QDir::toNativeSeparators(resource.path));
    }
    m_info->setText(messages.join(QLatin1Char('\n')));
    m_info->setVisible(!messages.isEmpty());
    updateButtons();
}

void BibleChooserDialog::updateButtons()
{
    m_openButton->setEnabled(selectedResource().isValid());
}

BibleResource BibleChooserDialog::selectedResource() const
{
    const QListWidgetItem *item = m_list->currentItem();
    return item ? m_registry->resource(item->data(Qt::UserRole).toString()) : BibleResource();
}

bool BibleChooserDialog::useAsGeneralDefault() const
{
    return m_setDefault->isChecked();
}

void BibleChooserDialog::setUseAsGeneralDefault(bool enabled)
{
    m_setDefault->setChecked(enabled);
}

void BibleChooserDialog::addClicked()
{
    const BibleResource resource = addLocalBible(m_registry, this);
    if(!resource.isValid())
        return;
    for(int row = 0; row < m_list->count(); ++row){
        if(m_list->item(row)->data(Qt::UserRole).toString() == resource.id)
            m_list->setCurrentRow(row);
    }
}

BibleResource BibleChooserDialog::addLocalBible(ResourceRegistry *registry, QWidget *parent)
{
    const QString fileName = QFileDialog::getOpenFileName(parent,
        tr("Add Local Bible"),
        PathManager::lastDirectory(PathManager::Role::ResourceImport),
        tr("Bible XML Files (*.xml);;All Files (*)"));
    if(fileName.isEmpty())
        return BibleResource();     // cancelled: settings unchanged

    QString error;
    const BibleResource resource = registry->addLocalResource(fileName, &error);
    if(!resource.isValid()){
        QMessageBox::warning(parent, tr("Add Local Bible"),
            tr("The file cannot be used as a bible.\n\n%1\n\n"
               "Supported formats: Tanach.us XML, SBLGNT XML and "
               "<bible>/<book>/<chapter>/<verse> XML.").arg(error));
        return resource;
    }
    PathManager::rememberFile(PathManager::Role::ResourceImport, fileName);
    return resource;
}
