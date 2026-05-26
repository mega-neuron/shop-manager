#pragma once
#include <QWidget>
#include <QTableWidget>

// Admin-only tab. Lets the signed-in admin add/remove users,
// reset passwords, and change roles.
class UsersTab : public QWidget
{
    Q_OBJECT
public:
    explicit UsersTab(QWidget* parent = nullptr);

private slots:
    void addUser();
    void resetPassword();
    void toggleRole();
    void deleteUser();
    void loadData();

private:
    QTableWidget* m_table;
    int selectedUserId() const;
    QString selectedUserName() const;
    QString selectedUserRole() const;
};
