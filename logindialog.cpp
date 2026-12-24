/***************
 *
 * LoginDialog
 *
 * Benjamin Schnabel, 2015
 *
 * handles the user login.
 *
 * *************/

#include "logindialog.h"
#include <QWidget>
#include <QDialog>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QGridLayout>
#include <QSettings>
#include <QMessageBox>
#include <QDebug>

loginDialog::loginDialog(QWidget *parent) : QDialog(parent)
{
    editUsername = new QLineEdit(this);
    editPassword = new QLineEdit(this);

    setWindowTitle(tr("Login"));
    setWindowIcon(QIcon(":/faenza/actions/24/assets/icons/faenza/actions/24/lock.png"));

    QLabel *labelUsername = new QLabel(tr("Username"));
    QLabel *labelPassword = new QLabel(tr("Password"));

    editPassword->setEchoMode(QLineEdit::Password);
    editPassword->setInputMethodHints(Qt::ImhHiddenText | Qt::ImhNoPredictiveText | Qt::ImhNoAutoUppercase);

    QPushButton *btnOk = new QPushButton(tr("&Ok"), this);
    QPushButton *btnClose = new QPushButton(tr("&Close"), this);

    QGridLayout *gridLayout = new QGridLayout();
    gridLayout->addWidget(labelUsername, 0, 0);
    gridLayout->addWidget(editUsername, 0, 1);
    gridLayout->addWidget(labelPassword, 1, 0);
    gridLayout->addWidget(editPassword, 1, 1);
    gridLayout->addWidget(btnOk, 2, 0);
    gridLayout->addWidget(btnClose, 2, 1);

    setLayout(gridLayout);
    setMinimumSize(300, 150);

    connect(btnOk, &QPushButton::clicked, this, &loginDialog::okButton);
    connect(btnClose, &QPushButton::clicked, this, &loginDialog::closeButton);
}

loginDialog::~loginDialog(){
    //destructor

}

void loginDialog::loadSettings(){
}

void loginDialog::saveSettings(){
    QMessageBox::information(this, tr("Login"),
        tr("Login functionality is not yet available.\n"
           "Credentials are not stored for security reasons."));
}

void loginDialog::okButton(){
    saveSettings();
    this->close();
}

void loginDialog::closeButton(){
    this->close();
}
