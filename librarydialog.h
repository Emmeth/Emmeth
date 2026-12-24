/*********************************
 *
 * librarydialog.h
 *
 * Library browser and bookshop dialog. The library tab shows all
 * locally installed modules; the bookshop tab is a placeholder
 * for the future online catalogue.
 *
 **********************************/
#ifndef LIBRARYDIALOG_H
#define LIBRARYDIALOG_H

#include "resourceregistry.h"

#include <QDialog>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTabWidget;
class QTreeWidget;
class QTreeWidgetItem;

class LibraryDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LibraryDialog(ResourceRegistry *registry, QWidget *parent = nullptr);

private slots:
    void refresh();
    void filterChanged();
    void selectionChanged();
    void addClicked();
    void removeClicked();
    void openClicked();

signals:
    void openRequested(const BibleResource &resource);

private:
    void buildLibraryTab(QWidget *page);
    void buildBookshopTab(QWidget *page);
    void populateLanguageFilter();
    void showResourceDetails(const BibleResource &resource);

    ResourceRegistry *m_registry;
    QTabWidget *m_tabs;

    // Library tab
    QLineEdit *m_search;
    QComboBox *m_languageFilter;
    QTreeWidget *m_tree;
    QLabel *m_details;
    QPushButton *m_openButton;
    QPushButton *m_removeButton;
    QPushButton *m_addButton;
};

#endif // LIBRARYDIALOG_H
