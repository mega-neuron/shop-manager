#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QLabel>

// Shown once when the users table is empty. Forces the user to create
// the initial admin account before they can use the app.
class FirstRunDialog : public QDialog
{
    Q_OBJECT
public:
    explicit FirstRunDialog(QWidget* parent = nullptr);

private slots:
    void createAdmin();

private:
    QLineEdit* m_username;
    QLineEdit* m_password;
    QLineEdit* m_confirm;
    QLabel*    m_status;
};
