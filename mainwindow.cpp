#include "mainwindow.h"
#include "database/databasemanager.h"
#include "tabs/dashboardtab.h"
#include "tabs/productstab.h"
#include "tabs/transactionstab.h"
#include "tabs/inventorytab.h"
#include "tabs/reportstab.h"
#include <QMessageBox>
#include <QStatusBar>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    if (!DatabaseManager::instance().initDatabase()) {
        QMessageBox::critical(this, "Database Error",
                              "Failed to open the database. The application cannot continue.");
        return;
    }

    setupUi();
    connectSignals();
    setWindowTitle("Shop Manager");
    resize(1280, 800);
    statusBar()->showMessage("Ready");
}

void MainWindow::setupUi()
{
    m_tabs = new QTabWidget(this);
    m_tabs->setDocumentMode(true);
    m_tabs->setTabPosition(QTabWidget::North);

    m_dashboard    = new DashboardTab(this);
    m_products     = new ProductsTab(this);
    m_transactions = new TransactionsTab(this);
    m_inventory    = new InventoryTab(this);
    m_reports      = new ReportsTab(this);

    m_tabs->addTab(m_dashboard,    "Dashboard");
    m_tabs->addTab(m_products,     "Products");
    m_tabs->addTab(m_transactions, "Transactions");
    m_tabs->addTab(m_inventory,    "Inventory");
    m_tabs->addTab(m_reports,      "Reports");

    setCentralWidget(m_tabs);
}

void MainWindow::connectSignals()
{
    // Refresh dependent tabs when products or transactions change
    connect(m_products,     &ProductsTab::dataChanged,     m_dashboard,    &DashboardTab::refresh);
    connect(m_products,     &ProductsTab::dataChanged,     m_transactions, &TransactionsTab::refreshFilters);
    connect(m_products,     &ProductsTab::dataChanged,     m_inventory,    &InventoryTab::refresh);
    connect(m_products,     &ProductsTab::dataChanged,     m_reports,      &ReportsTab::refresh);

    connect(m_transactions, &TransactionsTab::dataChanged, m_dashboard,    &DashboardTab::refresh);
    connect(m_transactions, &TransactionsTab::dataChanged, m_inventory,    &InventoryTab::refresh);
    connect(m_transactions, &TransactionsTab::dataChanged, m_reports,      &ReportsTab::refresh);

    connect(m_tabs, &QTabWidget::currentChanged, this, [this](int idx) {
        QWidget* w = m_tabs->widget(idx);
        if (w == m_dashboard)    m_dashboard->refresh();
        if (w == m_inventory)    m_inventory->refresh();
        if (w == m_reports)      m_reports->refresh();
        if (w == m_transactions) m_transactions->refreshFilters();
    });
}
