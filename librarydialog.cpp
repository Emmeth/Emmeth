/*********************************
 *
 * librarydialog.cpp
 *
 * Library browser and bookshop dialog.
 *
 **********************************/
#include "librarydialog.h"

#include "biblechooserdialog.h"
#include "pathmanager.h"

#include <QComboBox>
#include <QDir>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

static const int IdRole = Qt::UserRole;

LibraryDialog::LibraryDialog(ResourceRegistry *registry, QWidget *parent)
    : QDialog(parent)
    , m_registry(registry)
{
    setWindowTitle(tr("Library & Bookshop"));
    resize(700, 500);

    m_tabs = new QTabWidget(this);

    auto *libraryPage = new QWidget;
    buildLibraryTab(libraryPage);
    m_tabs->addTab(libraryPage, tr("Library"));

    auto *bookshopPage = new QWidget;
    buildBookshopTab(bookshopPage);
    m_tabs->addTab(bookshopPage, tr("Bookshop"));

    auto *closeButton = new QPushButton(tr("Close"), this);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_tabs);

    auto *bottomRow = new QHBoxLayout;
    bottomRow->addStretch();
    bottomRow->addWidget(closeButton);
    layout->addLayout(bottomRow);

    connect(m_registry, &ResourceRegistry::resourcesChanged, this, &LibraryDialog::refresh);
    refresh();
}

// --- Library tab -----------------------------------------------------------

void LibraryDialog::buildLibraryTab(QWidget *page)
{
    m_search = new QLineEdit(page);
    m_search->setPlaceholderText(tr("Search modules…"));
    m_search->setClearButtonEnabled(true);

    m_languageFilter = new QComboBox(page);

    auto *filterRow = new QHBoxLayout;
    filterRow->addWidget(new QLabel(tr("Search:"), page));
    filterRow->addWidget(m_search, 1);
    filterRow->addWidget(new QLabel(tr("Language:"), page));
    filterRow->addWidget(m_languageFilter);

    m_tree = new QTreeWidget(page);
    m_tree->setHeaderLabels({tr("Title"), tr("Language"), tr("Format"), tr("Location")});
    m_tree->setRootIsDecorated(false);
    m_tree->setAlternatingRowColors(true);
    m_tree->setSortingEnabled(true);
    m_tree->sortByColumn(0, Qt::AscendingOrder);
    m_tree->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tree->header()->setStretchLastSection(true);
    m_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);

    m_details = new QLabel(page);
    m_details->setWordWrap(true);
    m_details->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_details->setMinimumHeight(60);
    m_details->setStyleSheet(QStringLiteral("QLabel { padding: 8px; }"));

    m_openButton = new QPushButton(tr("Open"), page);
    m_openButton->setEnabled(false);

    m_removeButton = new QPushButton(tr("Remove"), page);
    m_removeButton->setEnabled(false);
    m_removeButton->setToolTip(tr("Remove a user-added bible from the registry (the file is not deleted)"));

    m_addButton = new QPushButton(tr("Add Local Bible…"), page);

    auto *buttonRow = new QHBoxLayout;
    buttonRow->addWidget(m_addButton);
    buttonRow->addWidget(m_removeButton);
    buttonRow->addStretch();
    buttonRow->addWidget(m_openButton);

    auto *layout = new QVBoxLayout(page);
    layout->addLayout(filterRow);
    layout->addWidget(m_tree, 1);
    layout->addWidget(m_details);
    layout->addLayout(buttonRow);

    connect(m_search, &QLineEdit::textChanged, this, &LibraryDialog::filterChanged);
    connect(m_languageFilter, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &LibraryDialog::filterChanged);
    connect(m_tree, &QTreeWidget::currentItemChanged, this, &LibraryDialog::selectionChanged);
    connect(m_tree, &QTreeWidget::itemDoubleClicked, this, &LibraryDialog::openClicked);
    connect(m_addButton, &QPushButton::clicked, this, &LibraryDialog::addClicked);
    connect(m_removeButton, &QPushButton::clicked, this, &LibraryDialog::removeClicked);
    connect(m_openButton, &QPushButton::clicked, this, &LibraryDialog::openClicked);
}

// --- Bookshop tab ----------------------------------------------------------

void LibraryDialog::buildBookshopTab(QWidget *page)
{
    auto *label = new QLabel(page);
    label->setAlignment(Qt::AlignCenter);
    label->setWordWrap(true);
    label->setText(tr("The online bookshop is not yet available.\n\n"
                      "In a future version you will be able to browse, download "
                      "and update modules from the Emmeth catalogue.\n\n"
                      "Use \u201cAdd Local Bible\u2026\u201d in the Library tab to register "
                      "bible files you already have."));

    auto *layout = new QVBoxLayout(page);
    layout->addStretch();
    layout->addWidget(label);
    layout->addStretch();
}

// --- Data ------------------------------------------------------------------

void LibraryDialog::refresh()
{
    populateLanguageFilter();
    filterChanged();
}

void LibraryDialog::populateLanguageFilter()
{
    const QString previous = m_languageFilter->currentData().toString();
    m_languageFilter->blockSignals(true);
    m_languageFilter->clear();
    m_languageFilter->addItem(tr("All"), QString());

    QStringList languages;
    for(const BibleResource &r : m_registry->resources()){
        const QString name = r.languageName();
        if(!languages.contains(name))
            languages << name;
    }
    languages.sort();
    for(const QString &lang : languages)
        m_languageFilter->addItem(lang, lang);

    int idx = m_languageFilter->findData(previous);
    m_languageFilter->setCurrentIndex(idx >= 0 ? idx : 0);
    m_languageFilter->blockSignals(false);
}

void LibraryDialog::filterChanged()
{
    const QString search = m_search->text().trimmed();
    const QString langFilter = m_languageFilter->currentData().toString();

    m_tree->clear();

    for(const BibleResource &resource : m_registry->resources()){
        if(!langFilter.isEmpty() && resource.languageName() != langFilter)
            continue;
        if(!search.isEmpty()
            && !resource.displayName().contains(search, Qt::CaseInsensitive)
            && !resource.languageName().contains(search, Qt::CaseInsensitive)
            && !resource.id.contains(search, Qt::CaseInsensitive))
            continue;

        auto *item = new QTreeWidgetItem(m_tree);
        item->setText(0, resource.displayName());
        item->setText(1, resource.languageName());
        item->setText(2, resource.formatLabel());
        item->setText(3, QDir::toNativeSeparators(resource.path));
        item->setData(0, IdRole, resource.id);
        item->setToolTip(0, resource.id);
    }

    const QList<MissingResource> missing = m_registry->missingResources();
    for(const MissingResource &resource : missing){
        auto *item = new QTreeWidgetItem(m_tree);
        const QString title = resource.title.isEmpty() ? resource.id : resource.title;
        item->setText(0, title + QStringLiteral(" \u2014 ") + tr("missing"));
        item->setText(3, QDir::toNativeSeparators(resource.path));
        item->setData(0, IdRole, resource.id);
        item->setForeground(0, QColor(180, 60, 60));
        item->setFlags(item->flags() & ~Qt::ItemIsSelectable);
    }

    selectionChanged();
}

void LibraryDialog::selectionChanged()
{
    QTreeWidgetItem *item = m_tree->currentItem();
    if(!item || !item->data(0, IdRole).isValid()){
        m_details->clear();
        m_openButton->setEnabled(false);
        m_removeButton->setEnabled(false);
        return;
    }

    const BibleResource resource = m_registry->resource(item->data(0, IdRole).toString());
    m_openButton->setEnabled(resource.isValid());
    m_removeButton->setEnabled(resource.isValid() && resource.userAdded);
    showResourceDetails(resource);
}

void LibraryDialog::showResourceDetails(const BibleResource &resource)
{
    if(!resource.isValid()){
        m_details->clear();
        return;
    }

    QStringList parts;
    parts << QStringLiteral("<b>%1</b>").arg(resource.displayName().toHtmlEscaped());

    QStringList meta;
    meta << tr("Language: %1").arg(resource.languageName());
    meta << tr("Format: %1").arg(resource.formatLabel());

    QStringList content;
    if(resource.oldTestament)
        content << tr("Old Testament");
    if(resource.newTestament)
        content << tr("New Testament");
    if(!content.isEmpty())
        meta << tr("Content: %1").arg(content.join(QStringLiteral(", ")));

    meta << tr("Identifier: %1").arg(resource.id);
    meta << tr("Location: %1").arg(QDir::toNativeSeparators(resource.path));

    if(resource.userAdded)
        meta << tr("Source: user-added");

    parts << meta.join(QStringLiteral("<br/>"));
    m_details->setText(parts.join(QStringLiteral("<br/>")));
}

void LibraryDialog::addClicked()
{
    BibleChooserDialog::addLocalBible(m_registry, this);
}

void LibraryDialog::removeClicked()
{
    QTreeWidgetItem *item = m_tree->currentItem();
    if(!item)
        return;

    const QString id = item->data(0, IdRole).toString();
    const BibleResource resource = m_registry->resource(id);
    if(!resource.isValid() || !resource.userAdded)
        return;

    int result = QMessageBox::question(this, tr("Remove Module"),
        tr("Remove \u201c%1\u201d from the library?\n\n"
           "The file will not be deleted.").arg(resource.displayName()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if(result != QMessageBox::Yes)
        return;

    m_registry->removeUserResource(id);
}

void LibraryDialog::openClicked()
{
    QTreeWidgetItem *item = m_tree->currentItem();
    if(!item)
        return;

    const BibleResource resource = m_registry->resource(item->data(0, IdRole).toString());
    if(resource.isValid()){
        emit openRequested(resource);
        accept();
    }
}
