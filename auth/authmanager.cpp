#include "authmanager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QCryptographicHash>
#include <QRandomGenerator>
#include <QDebug>

AuthManager& AuthManager::instance()
{
    static AuthManager inst;
    return inst;
}

bool AuthManager::initUsersTable()
{
    QSqlQuery q;
    bool ok = q.exec(R"(
        CREATE TABLE IF NOT EXISTS users (
            id            INTEGER PRIMARY KEY AUTOINCREMENT,
            username      TEXT    NOT NULL UNIQUE,
            salt          TEXT    NOT NULL,
            password_hash TEXT    NOT NULL,
            role          TEXT    NOT NULL CHECK(role IN ('admin','user')),
            created_at    TEXT    NOT NULL DEFAULT (datetime('now','localtime'))
        )
    )");
    if (!ok) { qCritical() << "Create users table failed:" << q.lastError().text(); return false; }
    return true;
}

bool AuthManager::hasAnyUsers()
{
    QSqlQuery q("SELECT COUNT(*) FROM users");
    if (q.next()) return q.value(0).toInt() > 0;
    return false;
}

QString AuthManager::generateSalt()
{
    QByteArray ba;
    ba.resize(16);
    for (int i = 0; i < ba.size(); ++i)
        ba[i] = static_cast<char>(QRandomGenerator::global()->bounded(256));
    return QString::fromLatin1(ba.toHex());
}

QString AuthManager::hashPassword(const QString& password, const QString& salt)
{
    QByteArray combined = (salt + password).toUtf8();
    // Cheap key-stretch: 10k rounds of SHA-256. Plenty for a local app.
    QByteArray hash = combined;
    for (int i = 0; i < 10000; ++i)
        hash = QCryptographicHash::hash(hash, QCryptographicHash::Sha256);
    return QString::fromLatin1(hash.toHex());
}

bool AuthManager::createUser(const QString& username, const QString& password, const QString& role)
{
    if (username.trimmed().isEmpty() || password.isEmpty()) return false;
    if (role != "admin" && role != "user") return false;

    QString salt = generateSalt();
    QString hash = hashPassword(password, salt);

    QSqlQuery q;
    q.prepare("INSERT INTO users (username, salt, password_hash, role) VALUES (?, ?, ?, ?)");
    q.addBindValue(username.trimmed());
    q.addBindValue(salt);
    q.addBindValue(hash);
    q.addBindValue(role);
    if (!q.exec()) { qWarning() << "createUser:" << q.lastError().text(); return false; }
    return true;
}

bool AuthManager::changePassword(int userId, const QString& newPassword)
{
    if (newPassword.isEmpty()) return false;
    QString salt = generateSalt();
    QString hash = hashPassword(newPassword, salt);

    QSqlQuery q;
    q.prepare("UPDATE users SET salt = ?, password_hash = ? WHERE id = ?");
    q.addBindValue(salt);
    q.addBindValue(hash);
    q.addBindValue(userId);
    if (!q.exec()) { qWarning() << "changePassword:" << q.lastError().text(); return false; }
    return true;
}

bool AuthManager::changeRole(int userId, const QString& newRole)
{
    if (newRole != "admin" && newRole != "user") return false;
    QSqlQuery q;
    q.prepare("UPDATE users SET role = ? WHERE id = ?");
    q.addBindValue(newRole);
    q.addBindValue(userId);
    return q.exec();
}

bool AuthManager::deleteUser(int userId)
{
    QSqlQuery q;
    q.prepare("DELETE FROM users WHERE id = ?");
    q.addBindValue(userId);
    return q.exec();
}

QList<User> AuthManager::listUsers()
{
    QList<User> list;
    QSqlQuery q("SELECT id, username, role, created_at FROM users ORDER BY role, username COLLATE NOCASE");
    while (q.next()) {
        User u;
        u.id        = q.value(0).toInt();
        u.username  = q.value(1).toString();
        u.role      = q.value(2).toString();
        u.createdAt = q.value(3).toString();
        list.append(u);
    }
    return list;
}

bool AuthManager::login(const QString& username, const QString& password)
{
    QSqlQuery q;
    q.prepare("SELECT id, salt, password_hash, role, created_at FROM users WHERE username = ?");
    q.addBindValue(username.trimmed());
    if (!q.exec() || !q.next()) return false;

    QString salt        = q.value(1).toString();
    QString storedHash  = q.value(2).toString();
    QString computed    = hashPassword(password, salt);

    if (computed != storedHash) return false;

    m_currentUser.id        = q.value(0).toInt();
    m_currentUser.username  = username.trimmed();
    m_currentUser.role      = q.value(3).toString();
    m_currentUser.createdAt = q.value(4).toString();
    return true;
}

void AuthManager::logout()
{
    m_currentUser = {};
}
