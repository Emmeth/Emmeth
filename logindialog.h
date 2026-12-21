#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QWidget>
#include <QDialog>
#include <QLineEdit>

/**
 * @brief
 *
 */
class loginDialog : public QDialog
{
    Q_OBJECT
public:
    /**
     * @brief
     *
     * @param parent
     */
    explicit loginDialog(QWidget *parent);
    /**
     * @brief
     *
     */
    ~loginDialog();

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
    void closeButton();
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

    QLineEdit *editUsername = nullptr;
    QLineEdit *editPassword = nullptr;

};

#endif // LOGINDIALOG_H
