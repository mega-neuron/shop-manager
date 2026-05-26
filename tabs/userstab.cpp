#include "userstab.h"
#include "auth/authmanager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>
#include <QComboBox>
#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QDialogButtonBox>

static const QStringList HEADERS = {"ID", "Username", "Role", "Created"};

UsersTab::UsersTab(QWidget* parent) : QWidget(parent)
{
    QVBoxLayout* main = new QVBoxLayout(this);
    main->setContentsMargins(12, 12, 12, 12);
    main->setSpacing(8);

    QHBoxLayout* toolbar = new QHBoxLayout;
    QPushButton* addBtn   = new QPushButton("+ Add user");
    QPushButton* pwBtn    = new QPushButton("Reset password");
    QPushButton* roleBtn  = new QPushButton("Toggle role");
    QPushButton* delBtn   = new QPushButton("Delete");
    delBtn->setStyleSheet("QPushButton { color:#c0392b; }");
    toolbar->addWidget(addBtn);
    toolbar->addWidget(pwBtn);
    toolbar->addWidget(roleBtn);
    toolbar->addWidget(delBtn);
    toolbar->addStretch();
    main->addLayout(toolbar);

    connect(addBtn,  &QPushButton::clicked, this, &UsersTab::addUser);
    connect(pwBtn,   &QPushButton::clicked, this, &UsersTab::resetPassword);
    connect(roleBtn, &QPushButton::clicked, this, &UsersTab::toggleRole);
    connect(delBtn,  &QPushButton::clicked, this, &UsersTab::deleteUser);

    m_table = new QTableWidget;
    m_table->setColumnCount(HEADERS.size());
    m_table->setHorizontalHeaderLabels(HEADERS);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->setColumnHidden(0, true);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    main->addWidget(m_table);

    loadData();
}

void UsersTab::loadData()
{
    auto users = AuthManager::instance().listUsers();
    m_table->setRowCount(0);
    m_table->setRowCount(users.size());

    int row = 0;
    for (const auto& u : users) {
        m_table->setItem(row, 0, new QTableWidgetItem(QString::number(u.id)));
        m_table->setItem(row, 1, new QTableWidgetItem(u.username));
        QTableWidgetItem* roleItem = new QTableWidgetItem(u.role);
        roleItem->setForeground(u.role == "admin" ? QColor("#2980b9") : QColor("#27ae60"));
        m_table->setItem(row, 2, roleItem);
        m_table->setItem(row, 3, new QTableWidgetItem(u.createdAt));
        ++row;
    }
    m_table->resizeColumnsToContents();
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
}

int UsersTab::selectedUserId() const
{
    int row = m_table->currentRow();
    if (row < 0) return -1;
    return m_table->item(row, 0)->text().toInt();
}

QString UsersTab::selectedUserName() const
{
    int row = m_table->currentRow();
    return row < 0 ? QString() : m_table->item(row, 1)->text();
}

QString UsersTab::selectedUserRole() const
{
    int row = m_table->currentRow();
    return row < 0 ? QString() : m_table->item(row, 2)->text();
}

void UsersTab::addUser()
{
    QDialog dlg(this);
    dlg.setWindowTitle("Add user");
    dlg.setMinimumWidth(360);

    QFormLayout* form = new QFormLayout(&dlg);

    QLineEdit* uName = new QLineEdit;
    uName->setPlaceholderText("Username");
    form->addRow("Username", uName);

    QLineEdit* uPw = new QLineEdit;
    uPw->setEchoMode(QLineEdit::Password);
    uPw->setPlaceholderText("At least 4 characters");
    form->addRow("Password", uPw);

    QComboBox* roleCombo = new QComboBox;
    roleCombo->addItems({"user", "admin"});
    form->addRow("Role", roleCombo);

    QDialogButtonBox* btns = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    form->addRow(btns);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted) return;

    if (uName->text().trimmed().isEmpty() || uPw->text().length() < 4) {
        QMessageBox::warning(this, "Validation",
            "Username required and password must be at least 4 characters.");
        return;
    }

    if (!AuthManager::instance().createUser(
            uName->text(), uPw->text(), roleCombo->currentText())) {
        QMessageBox::warning(this, "Error", "Failed to create user. Username may already exist.");
        return;
    }
    loadData();
}

void UsersTab::resetPassword()
{
    int id = selectedUserId();
    if (id < 0) { QMessageBox::information(this, "Select", "Select a user first."); return; }

    bool ok = false;
    QString newPw = QInputDialog::getText(this, "Reset password",
        QString("New password for %1:").arg(selectedUserName()),
        QLineEdit::Password, "", &ok);
    if (!ok) return;
    if (newPw.length() < 4) {
        QMessageBox::warning(this, "Validation", "Password must be at least 4 characters.");
        return;
    }
    if (!AuthManager::instance().changePassword(id, newPw))
        QMessageBox::warning(this, "Error", "Failed to change password.");
    else
        QMessageBox::information(this, "Done", "Password updated.");
}

void UsersTab::toggleRole()
{
    int id = selectedUserId();
    if (id < 0) { QMessageBox::information(this, "Select", "Select a user first."); return; }

    if (id == AuthManager::instance().currentUser().id) {
        QMessageBox::warning(this, "Not allowed", "You cannot change your own role.");
        return;
    }

    QString cur = selectedUserRole();
    QString nxt = (cur == "admin") ? "user" : "admin";

    if (QMessageBox::question(this, "Change role",
            QString("Change %1 from %2 to %3?").arg(selectedUserName(), cur, nxt))
        != QMessageBox::Yes) return;

    if (!AuthManager::instance().changeRole(id, nxt))
        QMessageBox::warning(this, "Error", "Failed to change role.");
    else
        loadData();
}

void UsersTab::deleteUser()
{
    int id = selectedUserId();
    if (id < 0) { QMessageBox::information(this, "Select", "Select a user first."); return; }

    if (id == AuthManager::instance().currentUser().id) {
        QMessageBox::warning(this, "Not allowed", "You cannot delete the currently signed-in user.");
        return;
    }

    // Don't allow deleting the last admin
    auto users = AuthManager::instance().listUsers();
    int adminCount = 0;
    bool victimIsAdmin = false;
    for (const auto& u : users) {
        if (u.role == "admin") {
            ++adminCount;
            if (u.id == id) victimIsAdmin = true;
        }
    }
    if (victimIsAdmin && adminCount <= 1) {
        QMessageBox::warning(this, "Not allowed",
            "Cannot delete the last admin account.");
        return;
    }

    if (QMessageBox::question(this, "Delete user",
            QString("Delete user \"%1\"?").arg(selectedUserName())) != QMessageBox::Yes)
        return;

    if (!AuthManager::instance().deleteUser(id))
        QMessageBox::warning(this, "Error", "Failed to delete user.");
    else
        loadData();
}
