#include "firstrundialog.h"
#include "auth/authmanager.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QDialogButtonBox>

FirstRunDialog::FirstRunDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle("Initial setup");
    setMinimumWidth(420);

    QVBoxLayout* main = new QVBoxLayout(this);

    QLabel* title = new QLabel("<b>Welcome to Shop Manager</b>");
    title->setStyleSheet("font-size:18px;");
    title->setAlignment(Qt::AlignCenter);
    main->addWidget(title);

    QLabel* desc = new QLabel(
        "Create the administrator account.\n"
        "This account can manage products, transactions, reports, and other users.");
    desc->setWordWrap(true);
    desc->setStyleSheet("color:#555;");
    main->addWidget(desc);
    main->addSpacing(8);

    QFormLayout* form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    m_username = new QLineEdit("admin");
    form->addRow("Username", m_username);

    m_password = new QLineEdit;
    m_password->setEchoMode(QLineEdit::Password);
    m_password->setPlaceholderText("At least 4 characters");
    form->addRow("Password", m_password);

    m_confirm = new QLineEdit;
    m_confirm->setEchoMode(QLineEdit::Password);
    form->addRow("Confirm password", m_confirm);

    main->addLayout(form);

    m_status = new QLabel;
    m_status->setStyleSheet("color:#c0392b;");
    m_status->setAlignment(Qt::AlignCenter);
    main->addWidget(m_status);

    QDialogButtonBox* btns = new QDialogButtonBox(QDialogButtonBox::Ok);
    btns->button(QDialogButtonBox::Ok)->setText("Create admin account");
    main->addWidget(btns);

    connect(btns, &QDialogButtonBox::accepted, this, &FirstRunDialog::createAdmin);
}

void FirstRunDialog::createAdmin()
{
    QString u = m_username->text().trimmed();
    QString p = m_password->text();
    QString c = m_confirm->text();

    if (u.isEmpty()) { m_status->setText("Username required."); return; }
    if (p.length() < 4) { m_status->setText("Password must be at least 4 characters."); return; }
    if (p != c) { m_status->setText("Passwords do not match."); return; }

    if (!AuthManager::instance().createUser(u, p, "admin")) {
        m_status->setText("Failed to create admin account.");
        return;
    }
    accept();
}
