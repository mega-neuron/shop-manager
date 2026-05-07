#pragma once
#include <QMainWindow>
#include <QTabWidget>

class DashboardTab;
class ProductsTab;
class TransactionsTab;
class InventoryTab;
class ReportsTab;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    QTabWidget*     m_tabs;
    DashboardTab*   m_dashboard;
    ProductsTab*    m_products;
    TransactionsTab* m_transactions;
    InventoryTab*   m_inventory;
    ReportsTab*     m_reports;

    void setupUi();
    void connectSignals();
};
