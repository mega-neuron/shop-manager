#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QLabel>

// Shown at startup. Accepts only on successful AuthManager::login().
// If the users table is empty, runs FirstRunDialog first to create an admin.
class LoginDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LoginDialog(QWidget* parent = nullptr);

private slots:
    void tryLogin();

private:
    QLineEdit* m_username;
    QLineEdit* m_password;
    QLabel*    m_status;
};
