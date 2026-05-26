#include "mainwindow.h"
#include "database/databasemanager.h"
#include "auth/authmanager.h"
#include "tabs/dashboardtab.h"
#include "tabs/productstab.h"
#include "tabs/transactionstab.h"
#include "tabs/inventorytab.h"
#include "tabs/reportstab.h"
#include "tabs/userstab.h"
#include <QMessageBox>
#include <QStatusBar>
#include <QToolBar>
#include <QAction>
#include <QApplication>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    setupUi();
    connectSignals();

    const auto& u = AuthManager::instance().currentUser();
    setWindowTitle(QString("Shop Manager — %1 (%2)").arg(u.username, u.role));
    resize(1280, 800);
    statusBar()->showMessage(
        QString("Signed in as %1 (%2)").arg(u.username, u.role));
}

void MainWindow::setupUi()
{
    const bool admin = AuthManager::instance().isAdmin();

    m_tabs = new QTabWidget(this);
    m_tabs->setDocumentMode(true);
    m_tabs->setTabPosition(QTabWidget::North);

    // Products and Transactions tabs are always available (the only ones a
    // normal user can use). The tabs themselves are role-aware internally
    // and hide Edit/Delete/Import/Export for non-admins.
    m_products     = new ProductsTab(this);
    m_transactions = new TransactionsTab(this);

    if (admin) {
        m_dashboard = new DashboardTab(this);
        m_inventory = new InventoryTab(this);
        m_reports   = new ReportsTab(this);
        m_users     = new UsersTab(this);

        m_tabs->addTab(m_dashboard,    "Dashboard");
        m_tabs->addTab(m_products,     "Products");
        m_tabs->addTab(m_transactions, "Transactions");
        m_tabs->addTab(m_inventory,    "Inventory");
        m_tabs->addTab(m_reports,      "Reports");
        m_tabs->addTab(m_users,        "Users");
    } else {
        // Normal user: only the two add-capable tabs
        m_tabs->addTab(m_products,     "Products");
        m_tabs->addTab(m_transactions, "Transactions");
    }

    setCentralWidget(m_tabs);

    // Toolbar: sign-out
    QToolBar* tb = addToolBar("Session");
    tb->setMovable(false);
    QWidget* spacer = new QWidget;
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    tb->addWidget(spacer);
    QAction* signOut = tb->addAction("Sign out");
    connect(signOut, &QAction::triggered, this, [this]() {
        if (QMessageBox::question(this, "Sign out", "Sign out and quit?") == QMessageBox::Yes) {
            AuthManager::instance().logout();
            qApp->quit();
        }
    });
}

void MainWindow::connectSignals()
{
    // Whenever products change, refresh anything that depends on them
    connect(m_products, &ProductsTab::dataChanged,
            m_transactions, &TransactionsTab::refreshFilters);

    if (m_dashboard)
        connect(m_products,     &ProductsTab::dataChanged,     m_dashboard, &DashboardTab::refresh);
    if (m_inventory) {
        connect(m_products,     &ProductsTab::dataChanged,     m_inventory, &InventoryTab::refresh);
        connect(m_transactions, &TransactionsTab::dataChanged, m_inventory, &InventoryTab::refresh);
    }
    if (m_reports) {
        connect(m_products,     &ProductsTab::dataChanged,     m_reports, &ReportsTab::refresh);
        connect(m_transactions, &TransactionsTab::dataChanged, m_reports, &ReportsTab::refresh);
    }
    if (m_dashboard)
        connect(m_transactions, &TransactionsTab::dataChanged, m_dashboard, &DashboardTab::refresh);

    connect(m_tabs, &QTabWidget::currentChanged, this, [this](int idx) {
        QWidget* w = m_tabs->widget(idx);
        if (w == m_dashboard)    m_dashboard->refresh();
        if (w == m_inventory)    m_inventory->refresh();
        if (w == m_reports)      m_reports->refresh();
        if (w == m_transactions) m_transactions->refreshFilters();
    });
}
