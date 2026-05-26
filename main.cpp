#include <QApplication>
#include <QStyleFactory>
#include <QIcon>
#include <QMessageBox>
#include "mainwindow.h"
#include "database/databasemanager.h"
#include "auth/authmanager.h"
#include "dialogs/firstrundialog.h"
#include "dialogs/logindialog.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Shop Manager");
    app.setOrganizationName("ShopManager");
    app.setApplicationVersion("1.0");
    app.setStyle(QStyleFactory::create("Fusion"));
    app.setWindowIcon(QIcon(":/icon.ico"));

    // Database first
    if (!DatabaseManager::instance().initDatabase()) {
        QMessageBox::critical(nullptr, "Database Error",
            "Failed to open the database. The application cannot start.");
        return 1;
    }

    // Users table + first-run admin setup
    AuthManager::instance().initUsersTable();
    if (!AuthManager::instance().hasAnyUsers()) {
        FirstRunDialog setup;
        if (setup.exec() != QDialog::Accepted) return 0;
    }

    // Login
    LoginDialog login;
    if (login.exec() != QDialog::Accepted) return 0;

    MainWindow w;
    w.show();
    return app.exec();
}
