#include "logindialog.h"
#include "auth/authmanager.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QDialogButtonBox>

LoginDialog::LoginDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle("Sign in");
    setMinimumWidth(360);

    QVBoxLayout* main = new QVBoxLayout(this);

    QLabel* title = new QLabel("<b>Shop Manager</b>");
    title->setStyleSheet("font-size:18px;");
    title->setAlignment(Qt::AlignCenter);
    main->addWidget(title);
    main->addSpacing(8);

    QFormLayout* form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_username = new QLineEdit;
    m_username->setPlaceholderText("Username");
    form->addRow("Username", m_username);

    m_password = new QLineEdit;
    m_password->setPlaceholderText("Password");
    m_password->setEchoMode(QLineEdit::Password);
    form->addRow("Password", m_password);

    main->addLayout(form);

    m_status = new QLabel;
    m_status->setStyleSheet("color:#c0392b;");
    m_status->setAlignment(Qt::AlignCenter);
    main->addWidget(m_status);

    QDialogButtonBox* btns = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    btns->button(QDialogButtonBox::Ok)->setText("Sign in");
    main->addWidget(btns);

    connect(btns, &QDialogButtonBox::accepted, this, &LoginDialog::tryLogin);
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_password, &QLineEdit::returnPressed, this, &LoginDialog::tryLogin);
}

void LoginDialog::tryLogin()
{
    QString u = m_username->text().trimmed();
    QString p = m_password->text();

    if (u.isEmpty() || p.isEmpty()) {
        m_status->setText("Enter username and password.");
        return;
    }

    if (AuthManager::instance().login(u, p)) {
        accept();
    } else {
        m_status->setText("Invalid username or password.");
        m_password->clear();
        m_password->setFocus();
    }
}
