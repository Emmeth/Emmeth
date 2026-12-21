#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QWidget>
#include <QString>
#include <QComboBox>
#include <QFont>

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
    QFont latinFont;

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
private:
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
    void loadGeneralTab();
};

#endif // SETTINGSDIALOG_H
