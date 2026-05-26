#pragma once
#include <QObject>
#include <QString>
#include <QList>

struct User {
    int     id = 0;
    QString username;
    QString role;       // "admin" or "user"
    QString createdAt;
};

class AuthManager : public QObject
{
    Q_OBJECT
public:
    static AuthManager& instance();

    bool initUsersTable();
    bool hasAnyUsers();

    // User management (admin operations)
    bool        createUser(const QString& username, const QString& password, const QString& role);
    bool        changePassword(int userId, const QString& newPassword);
    bool        changeRole(int userId, const QString& newRole);
    bool        deleteUser(int userId);
    QList<User> listUsers();

    // Authentication / session
    bool login(const QString& username, const QString& password);
    void logout();

    bool       isLoggedIn() const { return m_currentUser.id != 0; }
    bool       isAdmin()    const { return m_currentUser.role == "admin"; }
    const User& currentUser() const { return m_currentUser; }

private:
    explicit AuthManager(QObject* parent = nullptr) : QObject(parent) {}
    User m_currentUser;

    static QString generateSalt();
    static QString hashPassword(const QString& password, const QString& salt);
};
