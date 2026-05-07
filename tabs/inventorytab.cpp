#include "inventorytab.h"
#include "database/databasemanager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QHeaderView>

static const QStringList HEADERS = {
    "Product", "Category", "Source", "In Stock", "Buy Price", "Sell Price", "Stock Value"
};

InventoryTab::InventoryTab(QWidget* parent) : QWidget(parent)
{
    setupUi();
    refresh();
}

void InventoryTab::setupUi()
{
    QVBoxLayout* main = new QVBoxLayout(this);
    main->setContentsMargins(12, 12, 12, 12);
    main->setSpacing(8);

    QHBoxLayout* toolbar = new QHBoxLayout;
    toolbar->addWidget(new QLabel("Category:"));
    m_categoryCombo = new QComboBox;
    m_categoryCombo->setMinimumWidth(160);
    toolbar->addWidget(m_categoryCombo);
    connect(m_categoryCombo, &QComboBox::currentIndexChanged, this, &InventoryTab::loadData);

    QPushButton* refreshBtn = new QPushButton("Refresh");
    connect(refreshBtn, &QPushButton::clicked, this, &InventoryTab::refresh);
    toolbar->addWidget(refreshBtn);
    toolbar->addStretch();

    m_summaryLabel = new QLabel;
    m_summaryLabel->setStyleSheet("font-weight:bold;");
    toolbar->addWidget(m_summaryLabel);
    main->addLayout(toolbar);

    m_table = new QTableWidget;
    m_table->setColumnCount(HEADERS.size());
    m_table->setHorizontalHeaderLabels(HEADERS);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setSortingEnabled(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    main->addWidget(m_table);

    // Legend
    QHBoxLayout* legend = new QHBoxLayout;
    auto addLegend = [&](const QString& color, const QString& label) {
        QLabel* dot = new QLabel;
        dot->setFixedSize(14, 14);
        dot->setStyleSheet(QString("background:%1; border-radius:7px;").arg(color));
        legend->addWidget(dot);
        legend->addWidget(new QLabel(label));
        legend->addSpacing(16);
    };
    addLegend("#e74c3c", "Out of stock");
    addLegend("#f39c12", "Low stock (≤5)");
    addLegend("#ffffff", "Normal");
    legend->addStretch();
    main->addLayout(legend);
}

void InventoryTab::refresh()
{
    auto& db = DatabaseManager::instance();
    QString prev = m_categoryCombo->currentText();

    m_categoryCombo->blockSignals(true);
    m_categoryCombo->clear();
    m_categoryCombo->addItem("All Categories");
    m_categoryCombo->addItems(db.getCategories());
    int idx = m_categoryCombo->findText(prev);
    m_categoryCombo->setCurrentIndex(idx >= 0 ? idx : 0);
    m_categoryCombo->blockSignals(false);

    loadData();
}

void InventoryTab::loadData()
{
    QString cat = m_categoryCombo->currentIndex() == 0
                  ? QString()
                  : m_categoryCombo->currentText();

    auto items = DatabaseManager::instance().getInventory(cat);

    m_table->setSortingEnabled(false);
    m_table->setRowCount(0);
    m_table->setRowCount(items.size());

    double totalValue = 0;
    int outOfStock = 0, lowStock = 0;

    int row = 0;
    for (const auto& item : items) {
        m_table->setItem(row, 0, new QTableWidgetItem(item.name));
        m_table->setItem(row, 1, new QTableWidgetItem(item.category));
        m_table->setItem(row, 2, new QTableWidgetItem(item.source));

        QTableWidgetItem* stockItem = new QTableWidgetItem;
        stockItem->setData(Qt::DisplayRole, item.stock);
        stockItem->setData(Qt::UserRole, item.stock);
        stockItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_table->setItem(row, 3, stockItem);

        auto moneyItem = [&](int col, double val) {
            QTableWidgetItem* it = new QTableWidgetItem(
                QString("$%1").arg(val, 0, 'f', 2));
            it->setData(Qt::UserRole, val);
            it->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            m_table->setItem(row, col, it);
        };
        moneyItem(4, item.unitCost);
        moneyItem(5, item.sellPrice);
        moneyItem(6, item.stockValue);

        // Color-code rows
        QColor rowColor;
        if (item.stock <= 0)    { rowColor = QColor("#fde8e8"); ++outOfStock; }
        else if (item.stock <= 5) { rowColor = QColor("#fef9e7"); ++lowStock; }

        if (rowColor.isValid()) {
            for (int c = 0; c < HEADERS.size(); ++c) {
                if (m_table->item(row, c))
                    m_table->item(row, c)->setBackground(rowColor);
            }
        }

        totalValue += item.stockValue;
        ++row;
    }

    m_table->setSortingEnabled(true);
    m_table->resizeColumnsToContents();
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);

    m_summaryLabel->setText(
        QString("Total Stock Value: $%1  |  Out of stock: %2  |  Low stock: %3")
            .arg(totalValue, 0, 'f', 2)
            .arg(outOfStock)
            .arg(lowStock));
}
