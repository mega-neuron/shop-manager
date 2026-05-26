#pragma once
#include <QMainWindow>
#include <QTabWidget>

class DashboardTab;
class ProductsTab;
class TransactionsTab;
class InventoryTab;
class ReportsTab;
class UsersTab;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    QTabWidget*      m_tabs;
    DashboardTab*    m_dashboard    = nullptr;
    ProductsTab*     m_products     = nullptr;
    TransactionsTab* m_transactions = nullptr;
    InventoryTab*    m_inventory    = nullptr;
    ReportsTab*      m_reports      = nullptr;
    UsersTab*        m_users        = nullptr;

    void setupUi();
    void connectSignals();
};
