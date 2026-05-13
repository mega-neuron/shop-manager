#include "databasemanager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QDebug>

DatabaseManager& DatabaseManager::instance()
{
    static DatabaseManager inst;
    return inst;
}

DatabaseManager::DatabaseManager(QObject* parent) : QObject(parent) {}

bool DatabaseManager::initDatabase()
{
    // Locate the data folder. The app exe lives in <root>/dll/ShopManager-app.exe,
    // so the data folder is one level up: <root>/data/.
    // If that doesn't apply (e.g. running from build dir without the launcher
    // layout), fall back to <exe-dir>/data/.
    QString exeDir = QCoreApplication::applicationDirPath();
    QString parentData = QDir::cleanPath(exeDir + "/../data");
    QString siblingData = exeDir + "/data";

    QString dir;
    if (QFileInfo::exists(parentData) || QFileInfo(exeDir).fileName() == "dll")
        dir = parentData;
    else
        dir = siblingData;

    QDir().mkpath(dir);
    QString path = dir + "/shopmanager.db";

    qInfo() << "Database location:" << path;

    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(path);

    if (!m_db.open()) {
        qCritical() << "Cannot open database:" << m_db.lastError().text();
        return false;
    }

    QSqlQuery q;
    q.exec("PRAGMA foreign_keys = ON");
    q.exec("PRAGMA journal_mode = WAL");

    return createTables();
}

bool DatabaseManager::createTables()
{
    QSqlQuery q;

    bool ok = q.exec(R"(
        CREATE TABLE IF NOT EXISTS products (
            id         INTEGER PRIMARY KEY AUTOINCREMENT,
            name       TEXT    NOT NULL UNIQUE,
            category   TEXT    NOT NULL DEFAULT '',
            source     TEXT    NOT NULL DEFAULT '',
            unit_cost  REAL    NOT NULL DEFAULT 0.0,
            sell_price REAL    NOT NULL DEFAULT 0.0,
            sku        TEXT    NOT NULL DEFAULT '',
            created_at TEXT    NOT NULL DEFAULT (datetime('now','localtime'))
        )
    )");
    if (!ok) { qCritical() << "Create products failed:" << q.lastError().text(); return false; }

    ok = q.exec(R"(
        CREATE TABLE IF NOT EXISTS transactions (
            id            INTEGER PRIMARY KEY AUTOINCREMENT,
            date          TEXT    NOT NULL,
            product_id    INTEGER NOT NULL,
            type          TEXT    NOT NULL,
            quantity      REAL    NOT NULL,
            price         REAL    NOT NULL,
            total         REAL    NOT NULL,
            currency_rate REAL    NOT NULL DEFAULT 0.0,
            notes         TEXT    NOT NULL DEFAULT '',
            created_at    TEXT    NOT NULL DEFAULT (datetime('now','localtime')),
            FOREIGN KEY(product_id) REFERENCES products(id) ON DELETE CASCADE
        )
    )");
    if (!ok) { qCritical() << "Create transactions failed:" << q.lastError().text(); return false; }

    // Migration for older databases that don't yet have currency_rate.
    QSqlQuery info("PRAGMA table_info(transactions)");
    bool hasCurrencyRate = false;
    while (info.next()) {
        if (info.value(1).toString() == "currency_rate") { hasCurrencyRate = true; break; }
    }
    if (!hasCurrencyRate)
        q.exec("ALTER TABLE transactions ADD COLUMN currency_rate REAL NOT NULL DEFAULT 0.0");

    q.exec("CREATE INDEX IF NOT EXISTS idx_tx_date    ON transactions(date)");
    q.exec("CREATE INDEX IF NOT EXISTS idx_tx_product ON transactions(product_id)");

    return true;
}

// ─── Products ────────────────────────────────────────────────────────────────

bool DatabaseManager::addProduct(const Product& p)
{
    QSqlQuery q;
    q.prepare("INSERT INTO products (name, category, source, unit_cost, sell_price) "
              "VALUES (:name, :cat, :src, :cost, :sell)");
    q.bindValue(":name", p.name);
    q.bindValue(":cat",  p.category);
    q.bindValue(":src",  p.source);
    q.bindValue(":cost", p.unitCost);
    q.bindValue(":sell", p.sellPrice);
    if (!q.exec()) { qWarning() << q.lastError().text(); return false; }
    return true;
}

bool DatabaseManager::updateProduct(const Product& p)
{
    QSqlQuery q;
    q.prepare("UPDATE products SET name=:name, category=:cat, source=:src, "
              "unit_cost=:cost, sell_price=:sell WHERE id=:id");
    q.bindValue(":name", p.name);
    q.bindValue(":cat",  p.category);
    q.bindValue(":src",  p.source);
    q.bindValue(":cost", p.unitCost);
    q.bindValue(":sell", p.sellPrice);
    q.bindValue(":id",   p.id);
    if (!q.exec()) { qWarning() << q.lastError().text(); return false; }
    return true;
}

bool DatabaseManager::deleteProduct(int id)
{
    QSqlQuery q;
    q.prepare("DELETE FROM products WHERE id=:id");
    q.bindValue(":id", id);
    if (!q.exec()) { qWarning() << q.lastError().text(); return false; }
    return true;
}

QList<Product> DatabaseManager::getProducts(const QString& search)
{
    QSqlQuery q;
    if (search.isEmpty()) {
        q.prepare("SELECT id, name, category, source, unit_cost, sell_price, created_at "
                  "FROM products ORDER BY name COLLATE NOCASE");
    } else {
        q.prepare("SELECT id, name, category, source, unit_cost, sell_price, created_at "
                  "FROM products WHERE name LIKE :s OR category LIKE :s "
                  "ORDER BY name COLLATE NOCASE");
        q.bindValue(":s", "%" + search + "%");
    }
    q.exec();

    QList<Product> list;
    while (q.next()) {
        Product p;
        p.id        = q.value(0).toInt();
        p.name      = q.value(1).toString();
        p.category  = q.value(2).toString();
        p.source    = q.value(3).toString();
        p.unitCost  = q.value(4).toDouble();
        p.sellPrice = q.value(5).toDouble();
        p.createdAt = q.value(6).toString();
        list.append(p);
    }
    return list;
}

Product DatabaseManager::getProductById(int id)
{
    QSqlQuery q;
    q.prepare("SELECT id, name, category, source, unit_cost, sell_price, created_at "
              "FROM products WHERE id=:id");
    q.bindValue(":id", id);
    q.exec();
    if (q.next()) {
        Product p;
        p.id        = q.value(0).toInt();
        p.name      = q.value(1).toString();
        p.category  = q.value(2).toString();
        p.source    = q.value(3).toString();
        p.unitCost  = q.value(4).toDouble();
        p.sellPrice = q.value(5).toDouble();
        p.createdAt = q.value(6).toString();
        return p;
    }
    return {};
}

QStringList DatabaseManager::getCategories()
{
    QSqlQuery q("SELECT DISTINCT category FROM products WHERE category != '' ORDER BY category COLLATE NOCASE");
    QStringList list;
    while (q.next()) list.append(q.value(0).toString());
    return list;
}

QStringList DatabaseManager::getSources()
{
    QSqlQuery q("SELECT DISTINCT source FROM products WHERE source != '' ORDER BY source COLLATE NOCASE");
    QStringList list;
    while (q.next()) list.append(q.value(0).toString());
    return list;
}

// ─── Transactions ─────────────────────────────────────────────────────────────

bool DatabaseManager::addTransaction(const Transaction& t)
{
    QSqlQuery q;
    q.prepare("INSERT INTO transactions (date, product_id, type, quantity, price, total, currency_rate, notes) "
              "VALUES (:date, :pid, :type, :qty, :price, :total, :rate, :notes)");
    q.bindValue(":date",  t.date.toString(Qt::ISODate));
    q.bindValue(":pid",   t.productId);
    q.bindValue(":type",  t.type);
    q.bindValue(":qty",   t.quantity);
    q.bindValue(":price", t.price);
    q.bindValue(":total", t.total);
    q.bindValue(":rate",  t.currencyRate);
    q.bindValue(":notes", t.notes);
    if (!q.exec()) { qWarning() << q.lastError().text(); return false; }
    return true;
}

bool DatabaseManager::deleteTransaction(int id)
{
    QSqlQuery q;
    q.prepare("DELETE FROM transactions WHERE id=:id");
    q.bindValue(":id", id);
    if (!q.exec()) { qWarning() << q.lastError().text(); return false; }
    return true;
}

QList<Transaction> DatabaseManager::getTransactions(const QDate& from, const QDate& to,
                                                     const QString& type,
                                                     const QString& category,
                                                     const QString& source)
{
    QString sql =
        "SELECT t.id, t.date, p.id, p.name, p.category, p.source, t.type, "
        "       t.quantity, t.price, t.total, t.notes, t.currency_rate "
        "FROM transactions t JOIN products p ON t.product_id = p.id "
        "WHERE t.date BETWEEN :from AND :to ";
    if (!type.isEmpty())     sql += "AND t.type = :type ";
    if (!category.isEmpty()) sql += "AND p.category = :cat ";
    if (!source.isEmpty())   sql += "AND p.source = :src ";
    sql += "ORDER BY t.date DESC, t.id DESC";

    QSqlQuery q;
    q.prepare(sql);
    q.bindValue(":from", from.toString(Qt::ISODate));
    q.bindValue(":to",   to.toString(Qt::ISODate));
    if (!type.isEmpty())     q.bindValue(":type", type);
    if (!category.isEmpty()) q.bindValue(":cat",  category);
    if (!source.isEmpty())   q.bindValue(":src",  source);
    q.exec();

    QList<Transaction> list;
    while (q.next()) {
        Transaction t;
        t.id          = q.value(0).toInt();
        t.date        = QDate::fromString(q.value(1).toString(), Qt::ISODate);
        t.productId   = q.value(2).toInt();
        t.productName = q.value(3).toString();
        t.category    = q.value(4).toString();
        t.source      = q.value(5).toString();
        t.type        = q.value(6).toString();
        t.quantity     = q.value(7).toDouble();
        t.price        = q.value(8).toDouble();
        t.total        = q.value(9).toDouble();
        t.notes        = q.value(10).toString();
        t.currencyRate = q.value(11).toDouble();
        list.append(t);
    }
    return list;
}

// ─── Inventory ────────────────────────────────────────────────────────────────

QList<InventoryItem> DatabaseManager::getInventory(const QString& category)
{
    QString sql =
        "SELECT p.id, p.name, p.category, p.source, p.unit_cost, p.sell_price, "
        "  COALESCE(SUM(CASE WHEN t.type IN ('buy','special-buy') THEN t.quantity "
        "                    WHEN t.type IN ('sell','own-use') THEN -t.quantity "
        "                    ELSE 0 END), 0) AS stock "
        "FROM products p "
        "LEFT JOIN transactions t ON t.product_id = p.id ";
    if (!category.isEmpty()) sql += "WHERE p.category = :cat ";
    sql += "GROUP BY p.id ORDER BY p.name COLLATE NOCASE";

    QSqlQuery q;
    q.prepare(sql);
    if (!category.isEmpty()) q.bindValue(":cat", category);
    q.exec();

    QList<InventoryItem> list;
    while (q.next()) {
        InventoryItem item;
        item.productId  = q.value(0).toInt();
        item.name       = q.value(1).toString();
        item.category   = q.value(2).toString();
        item.source     = q.value(3).toString();
        item.unitCost   = q.value(4).toDouble();
        item.sellPrice  = q.value(5).toDouble();
        item.stock      = q.value(6).toDouble();
        item.stockValue = item.stock * item.unitCost;
        list.append(item);
    }
    return list;
}

// ─── Aggregates ───────────────────────────────────────────────────────────────

QList<DailySummary> DatabaseManager::getDailySummary(const QDate& from, const QDate& to)
{
    QSqlQuery q;
    q.prepare(
        "SELECT t.date, "
        "  COALESCE(SUM(CASE WHEN t.type = 'sell' THEN t.total ELSE 0 END), 0) AS revenue, "
        "  COALESCE(SUM(CASE WHEN t.type IN ('buy','special-buy') THEN t.total ELSE 0 END), 0) AS purchases, "
        "  COALESCE(SUM(CASE WHEN t.type = 'sell' THEN (t.price-p.unit_cost)*t.quantity ELSE 0 END), 0) AS profit, "
        "  COALESCE(SUM(CASE WHEN t.type='own-use' THEN p.unit_cost*t.quantity ELSE 0 END), 0) AS own_use_cost "
        "FROM transactions t JOIN products p ON t.product_id = p.id "
        "WHERE t.date BETWEEN :from AND :to "
        "GROUP BY t.date ORDER BY t.date");
    q.bindValue(":from", from.toString(Qt::ISODate));
    q.bindValue(":to",   to.toString(Qt::ISODate));
    q.exec();

    QList<DailySummary> list;
    while (q.next()) {
        DailySummary d;
        d.date        = QDate::fromString(q.value(0).toString(), Qt::ISODate);
        d.revenue     = q.value(1).toDouble();
        d.purchases   = q.value(2).toDouble();
        d.profit      = q.value(3).toDouble();
        d.ownUseCost  = q.value(4).toDouble();
        list.append(d);
    }
    return list;
}

QList<ProductSummary> DatabaseManager::getProductSummary(const QDate& from, const QDate& to,
                                                          const QString& category,
                                                          const QString& source)
{
    QString sql =
        "SELECT p.name, p.category, p.source, "
        "  COALESCE(SUM(CASE WHEN t.type = 'sell' THEN t.total ELSE 0 END), 0) AS revenue, "
        "  COALESCE(SUM(CASE WHEN t.type = 'sell' THEN t.quantity ELSE 0 END), 0) AS qty_sold, "
        "  COALESCE(SUM(CASE WHEN t.type = 'sell' THEN (t.price-p.unit_cost)*t.quantity ELSE 0 END), 0) AS profit, "
        "  COALESCE(SUM(CASE WHEN t.type IN ('buy','special-buy') THEN t.total ELSE 0 END), 0) AS purchases, "
        "  COALESCE(SUM(CASE WHEN t.type='own-use' THEN p.unit_cost*t.quantity ELSE 0 END), 0) AS own_use_cost "
        "FROM products p "
        "LEFT JOIN transactions t ON t.product_id=p.id AND t.date BETWEEN :from AND :to ";
    if (!category.isEmpty()) sql += "WHERE p.category = :cat ";
    if (!source.isEmpty())   sql += (category.isEmpty() ? "WHERE" : "AND");
    if (!source.isEmpty())   sql += " p.source = :src ";
    sql += "GROUP BY p.id ORDER BY revenue DESC";

    QSqlQuery q;
    q.prepare(sql);
    q.bindValue(":from", from.toString(Qt::ISODate));
    q.bindValue(":to",   to.toString(Qt::ISODate));
    if (!category.isEmpty()) q.bindValue(":cat", category);
    if (!source.isEmpty())   q.bindValue(":src", source);
    q.exec();

    QList<ProductSummary> list;
    while (q.next()) {
        ProductSummary s;
        s.name        = q.value(0).toString();
        s.category    = q.value(1).toString();
        s.source      = q.value(2).toString();
        s.revenue     = q.value(3).toDouble();
        s.qtySold     = q.value(4).toDouble();
        s.profit      = q.value(5).toDouble();
        s.purchases   = q.value(6).toDouble();
        s.ownUseCost  = q.value(7).toDouble();
        list.append(s);
    }
    return list;
}

QList<CategorySummary> DatabaseManager::getCategorySummary(const QDate& from, const QDate& to)
{
    QSqlQuery q;
    q.prepare(
        "SELECT p.category, "
        "  COALESCE(SUM(CASE WHEN t.type = 'sell' THEN t.total ELSE 0 END), 0) AS revenue, "
        "  COALESCE(SUM(CASE WHEN t.type IN ('buy','special-buy') THEN t.total ELSE 0 END), 0) AS purchases, "
        "  COALESCE(SUM(CASE WHEN t.type = 'sell' THEN (t.price-p.unit_cost)*t.quantity ELSE 0 END), 0) AS profit, "
        "  COALESCE(SUM(CASE WHEN t.type='own-use' THEN p.unit_cost*t.quantity ELSE 0 END), 0) AS own_use_cost "
        "FROM products p "
        "LEFT JOIN transactions t ON t.product_id=p.id AND t.date BETWEEN :from AND :to "
        "WHERE p.category != '' "
        "GROUP BY p.category ORDER BY revenue DESC");
    q.bindValue(":from", from.toString(Qt::ISODate));
    q.bindValue(":to",   to.toString(Qt::ISODate));
    q.exec();

    QList<CategorySummary> list;
    while (q.next()) {
        CategorySummary s;
        s.category    = q.value(0).toString();
        s.revenue     = q.value(1).toDouble();
        s.purchases   = q.value(2).toDouble();
        s.profit      = q.value(3).toDouble();
        s.ownUseCost  = q.value(4).toDouble();
        list.append(s);
    }
    return list;
}

QList<SourceSummary> DatabaseManager::getSourceSummary(const QDate& from, const QDate& to)
{
    QSqlQuery q;
    q.prepare(
        "SELECT p.source, "
        "  COALESCE(SUM(CASE WHEN t.type = 'sell' THEN t.total ELSE 0 END), 0) AS revenue, "
        "  COALESCE(SUM(CASE WHEN t.type IN ('buy','special-buy') THEN t.total ELSE 0 END), 0) AS purchases, "
        "  COALESCE(SUM(CASE WHEN t.type = 'sell' THEN (t.price-p.unit_cost)*t.quantity ELSE 0 END), 0) AS profit, "
        "  COALESCE(SUM(CASE WHEN t.type='own-use' THEN p.unit_cost*t.quantity ELSE 0 END), 0) AS own_use_cost "
        "FROM products p "
        "LEFT JOIN transactions t ON t.product_id=p.id AND t.date BETWEEN :from AND :to "
        "WHERE p.source != '' "
        "GROUP BY p.source ORDER BY revenue DESC");
    q.bindValue(":from", from.toString(Qt::ISODate));
    q.bindValue(":to",   to.toString(Qt::ISODate));
    q.exec();

    QList<SourceSummary> list;
    while (q.next()) {
        SourceSummary s;
        s.source      = q.value(0).toString();
        s.revenue     = q.value(1).toDouble();
        s.purchases   = q.value(2).toDouble();
        s.profit      = q.value(3).toDouble();
        s.ownUseCost  = q.value(4).toDouble();
        list.append(s);
    }
    return list;
}

QList<TypeSummary> DatabaseManager::getTypeSummary(const QDate& from, const QDate& to,
                                                    const QString& category,
                                                    const QString& source)
{
    QString sql =
        "SELECT t.type, COUNT(*) AS cnt, "
        "  COALESCE(SUM(t.quantity), 0) AS qty, "
        "  COALESCE(SUM(t.total), 0) AS amount "
        "FROM transactions t JOIN products p ON t.product_id = p.id "
        "WHERE t.date BETWEEN :from AND :to ";
    if (!category.isEmpty()) sql += "AND p.category = :cat ";
    if (!source.isEmpty())   sql += "AND p.source = :src ";
    sql += "GROUP BY t.type ORDER BY amount DESC";

    QSqlQuery q;
    q.prepare(sql);
    q.bindValue(":from", from.toString(Qt::ISODate));
    q.bindValue(":to",   to.toString(Qt::ISODate));
    if (!category.isEmpty()) q.bindValue(":cat", category);
    if (!source.isEmpty())   q.bindValue(":src", source);
    q.exec();

    QList<TypeSummary> list;
    while (q.next()) {
        TypeSummary s;
        s.type        = q.value(0).toString();
        s.txCount     = q.value(1).toInt();
        s.totalQty    = q.value(2).toDouble();
        s.totalAmount = q.value(3).toDouble();
        s.avgPrice    = s.totalQty > 0 ? s.totalAmount / s.totalQty : 0.0;
        list.append(s);
    }
    return list;
}

DatabaseManager::KpiData DatabaseManager::getKpi(const QDate& from, const QDate& to)
{
    QSqlQuery q;
    q.prepare(
        "SELECT "
        "  COALESCE(SUM(CASE WHEN t.type = 'sell' THEN t.total ELSE 0 END), 0) AS revenue, "
        "  COALESCE(SUM(CASE WHEN t.type IN ('buy','special-buy') THEN t.total ELSE 0 END), 0) AS purchases, "
        "  COALESCE(SUM(CASE WHEN t.type = 'sell' THEN (t.price-p.unit_cost)*t.quantity ELSE 0 END), 0) AS profit, "
        "  COALESCE(SUM(CASE WHEN t.type='own-use' THEN p.unit_cost*t.quantity ELSE 0 END), 0) AS own_use_cost, "
        "  COUNT(*) AS tx_count "
        "FROM transactions t JOIN products p ON t.product_id=p.id "
        "WHERE t.date BETWEEN :from AND :to");
    q.bindValue(":from", from.toString(Qt::ISODate));
    q.bindValue(":to",   to.toString(Qt::ISODate));
    q.exec();

    KpiData kpi;
    if (q.next()) {
        kpi.totalRevenue = q.value(0).toDouble();
        kpi.totalCost    = q.value(1).toDouble();
        kpi.grossProfit  = q.value(2).toDouble();
        kpi.ownUseCost   = q.value(3).toDouble();
        kpi.txCount      = q.value(4).toInt();
        kpi.avgMargin    = kpi.totalRevenue > 0
                           ? (kpi.grossProfit / kpi.totalRevenue) * 100.0
                           : 0.0;
    }
    return kpi;
}
