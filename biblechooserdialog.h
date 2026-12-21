/*********************************
 *
 * biblechooserdialog.h
 *
 * Selection of a locally available bible resource.
 *
 **********************************/
#ifndef BIBLECHOOSERDIALOG_H
#define BIBLECHOOSERDIALOG_H

#include "resourceregistry.h"

#include <QDialog>

class QCheckBox;
class QLabel;
class QListWidget;
class QPushButton;

class BibleChooserDialog : public QDialog
{
    Q_OBJECT

public:
    explicit BibleChooserDialog(ResourceRegistry *registry, QWidget *parent = nullptr);

    BibleResource selectedResource() const;
    bool useAsGeneralDefault() const;
    void setUseAsGeneralDefault(bool enabled);

    /**
     * Asks for a local bible file, registers it and returns it. Shows
     * an explanation if the file cannot be used. Remembers the import
     * directory only after a successful selection.
     */
    static BibleResource addLocalBible(ResourceRegistry *registry, QWidget *parent);

private slots:
    void refresh();
    void addClicked();
    void updateButtons();

private:
    ResourceRegistry *m_registry;
    QListWidget *m_list;
    QLabel *m_info;
    QCheckBox *m_setDefault;
    QPushButton *m_openButton;
};

#endif // BIBLECHOOSERDIALOG_H
