#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QWidget>
#include <QString>
#include <QComboBox>
#include <QFont>
#include <QMap>
#include "scriptfontsettings.h"

class QCheckBox;
class QLabel;
class QListWidget;
class QTabWidget;

/**
 * @brief
 *
 */
class SettingsDialog : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief
     *
     * @param parent
     */
    explicit SettingsDialog(QWidget *parent = nullptr);
    /**
     * @brief
     *
     */
    ~SettingsDialog();

    enum Page { GeneralPage = 0, BiblesPage = 1, LanguagesPage = 2 };
    /** Shows the given settings page. */
    void selectPage(Page page);

private slots:
    /**
     * @brief
     *
     */
    void okButton();
    /**
     * @brief
     *
     */
    void cancelButton();
    /**
     * @brief
     *
     */
    void saveButton();

    void openFontDialog();
    void populateBibleCombos();
    void updateBibleStatus();
    void addLocalBible();
private:
    QWidget *createBiblesPage();
    void saveBibleSettings();

    QTabWidget *m_tabs = nullptr;
    QListWidget *m_pages = nullptr;
    QLabel *m_header = nullptr;
    QMap<int, QComboBox *> m_bibleCombos;
    QMap<int, QLabel *> m_bibleStatus;
    QCheckBox *m_openOnStartup = nullptr;
    QCheckBox *m_restorePassage = nullptr;

    /**
     * @brief
     *
     */
    void loadSettings();
    /**
     * @brief
     *
     */
    void saveSettings();
    /**
     * @brief
     *
     */
    void closeDialog();
    QComboBox *cmbLanguages;
    QComboBox *cmbTheme;
    QComboBox *m_scriptFontCombos[ScriptFontSettings::ScriptCount] = {};
    QComboBox *m_scriptSizeCombos[ScriptFontSettings::ScriptCount] = {};
    void loadGeneralTab();
};

#endif // SETTINGSDIALOG_H
