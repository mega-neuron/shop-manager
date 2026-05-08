#pragma once
#include <QObject>
#include <QSqlDatabase>
#include <QList>
#include <QDate>
#include <QStringList>
#include "models/product.h"
#include "models/transaction.h"

struct InventoryItem {
    int     productId  = 0;
    QString name;
    QString category;
    QString source;
    double  stock      = 0.0;
    double  unitCost   = 0.0;
    double  sellPrice  = 0.0;
    double  stockValue = 0.0;   // stock * unitCost
};

struct DailySummary {
    QDate  date;
    double revenue    = 0.0;
    double purchases  = 0.0;
    double profit     = 0.0;   // (sellPrice - unitCost) * qtySold for sell+sell only
    double ownUseCost = 0.0;   // unitCost * qty for own-use
};

struct ProductSummary {
    QString name;
    QString category;
    QString source;
    double  revenue    = 0.0;
    double  qtySold    = 0.0;
    double  profit     = 0.0;
    double  purchases  = 0.0;
    double  ownUseCost = 0.0;
};

struct CategorySummary {
    QString category;
    double  revenue    = 0.0;
    double  purchases  = 0.0;
    double  profit     = 0.0;
    double  ownUseCost = 0.0;
};

struct SourceSummary {
    QString source;
    double  revenue    = 0.0;
    double  purchases  = 0.0;
    double  profit     = 0.0;
    double  ownUseCost = 0.0;
};

struct TypeSummary {
    QString type;
    int     txCount     = 0;
    double  totalQty    = 0.0;
    double  totalAmount = 0.0;   // sum of t.total
    double  avgPrice    = 0.0;   // totalAmount / totalQty
};

class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    static DatabaseManager& instance();

    bool initDatabase();

    // Products
    bool           addProduct(const Product& p);
    bool           updateProduct(const Product& p);
    bool           deleteProduct(int id);
    QList<Product> getProducts(const QString& search = {});
    QStringList    getCategories();
    QStringList    getSources();
    Product        getProductById(int id);

    // Transactions
    bool                  addTransaction(const Transaction& t);
    bool                  deleteTransaction(int id);
    QList<Transaction>    getTransactions(const QDate& from, const QDate& to,
                                          const QString& type     = {},
                                          const QString& category = {},
                                          const QString& source   = {});

    // Inventory (computed from transactions)
    QList<InventoryItem> getInventory(const QString& category = {});

    // Aggregates
    QList<DailySummary>    getDailySummary(const QDate& from, const QDate& to);
    QList<ProductSummary>  getProductSummary(const QDate& from, const QDate& to,
                                              const QString& category = {},
                                              const QString& source   = {});
    QList<CategorySummary> getCategorySummary(const QDate& from, const QDate& to);
    QList<SourceSummary>   getSourceSummary(const QDate& from, const QDate& to);
    QList<TypeSummary>     getTypeSummary(const QDate& from, const QDate& to,
                                            const QString& category = {},
                                            const QString& source   = {});

    // Totals for KPI cards
    struct KpiData {
        double totalRevenue  = 0.0;
        double totalCost     = 0.0;   // sum of buy transactions
        double grossProfit   = 0.0;   // (sell_price - unit_cost) * qty for sell+sell only
        double ownUseCost    = 0.0;   // unit_cost * qty for own-use
        int    txCount       = 0;
        double avgMargin     = 0.0;   // grossProfit / totalRevenue * 100
    };
    KpiData getKpi(const QDate& from, const QDate& to);

private:
    explicit DatabaseManager(QObject* parent = nullptr);
    bool createTables();
    QSqlDatabase m_db;
};
