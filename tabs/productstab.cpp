#include "productstab.h"
#include "database/databasemanager.h"
#include "dialogs/addproductdialog.h"
#include "utils/format.h"
#include "auth/authmanager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QHeaderView>
#include <QMessageBox>

static const QStringList HEADERS = {
    "ID", "Name", "Category", "Source / Supplier",
    "Buy Price", "Sell Price", "Created"
};

ProductsTab::ProductsTab(QWidget* parent) : QWidget(parent)
{
    setupUi();
    loadData();
}

void ProductsTab::setupUi()
{
    QVBoxLayout* main = new QVBoxLayout(this);
    main->setContentsMargins(12, 12, 12, 12);
    main->setSpacing(8);

    // Toolbar
    QHBoxLayout* toolbar = new QHBoxLayout;
    m_search = new QLineEdit;
    m_search->setPlaceholderText("Search by name or category…");
    m_search->setClearButtonEnabled(true);
    m_search->setMaximumWidth(320);
    connect(m_search, &QLineEdit::textChanged, this, &ProductsTab::onSearch);
    toolbar->addWidget(m_search);
    toolbar->addStretch();

    const bool admin = AuthManager::instance().isAdmin();

    QPushButton* addBtn  = new QPushButton("+ Add Product");
    toolbar->addWidget(addBtn);
    connect(addBtn, &QPushButton::clicked, this, &ProductsTab::addProduct);

    if (admin) {
        QPushButton* editBtn = new QPushButton("Edit");
        QPushButton* delBtn  = new QPushButton("Delete");
        delBtn->setStyleSheet("QPushButton { color: #c0392b; }");
        toolbar->addWidget(editBtn);
        toolbar->addWidget(delBtn);
        connect(editBtn, &QPushButton::clicked, this, &ProductsTab::editProduct);
        connect(delBtn,  &QPushButton::clicked, this, &ProductsTab::deleteProduct);
    }
    main->addLayout(toolbar);

    // Table
    m_table = new QTableWidget;
    m_table->setColumnCount(HEADERS.size());
    m_table->setHorizontalHeaderLabels(HEADERS);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);  // Ctrl/Shift for multi-select
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setSortingEnabled(true);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->setColumnHidden(0, true);    // hide internal ID column
    m_table->verticalHeader()->setVisible(false);
    if (admin)
        connect(m_table, &QTableWidget::cellDoubleClicked, this, &ProductsTab::editProduct);
    main->addWidget(m_table);
}

void ProductsTab::loadData(const QString& search)
{
    auto products = DatabaseManager::instance().getProducts(search);

    m_table->setSortingEnabled(false);
    m_table->setRowCount(0);
    m_table->setRowCount(products.size());

    int row = 0;
    for (const auto& p : products) {
        m_table->setItem(row, 0, new QTableWidgetItem(QString::number(p.id)));
        m_table->setItem(row, 1, new QTableWidgetItem(p.name));
        m_table->setItem(row, 2, new QTableWidgetItem(p.category));
        m_table->setItem(row, 3, new QTableWidgetItem(p.source));

        auto moneyItem = [&](int col, double val) {
            QTableWidgetItem* item = new QTableWidgetItem(fmtMoney(val));
            item->setData(Qt::UserRole, val);   // for sorting
            item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            m_table->setItem(row, col, item);
        };
        moneyItem(4, p.unitCost);
        moneyItem(5, p.sellPrice);

        m_table->setItem(row, 6, new QTableWidgetItem(p.createdAt));
        ++row;
    }
    m_table->setSortingEnabled(true);
    m_table->resizeColumnsToContents();
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
}

int ProductsTab::selectedProductId() const
{
    int row = m_table->currentRow();
    if (row < 0) return -1;
    QTableWidgetItem* item = m_table->item(row, 0);
    return item ? item->text().toInt() : -1;
}

void ProductsTab::addProduct()
{
    while (true) {
        AddProductDialog dlg(this);
        if (dlg.exec() != QDialog::Accepted) break;

        if (!DatabaseManager::instance().addProduct(dlg.product())) {
            QMessageBox::warning(this, "Error", "Failed to add product. Name may already exist.");
            continue;   // keep showing dialog with same data so user can fix
        }

        loadData(m_search->text());
        emit dataChanged();

        if (!dlg.addAnother()) break;
    }
}

void ProductsTab::editProduct()
{
    int id = selectedProductId();
    if (id < 0) { QMessageBox::information(this, "Select", "Please select a product first."); return; }

    Product p = DatabaseManager::instance().getProductById(id);
    AddProductDialog dlg(this, &p);
    if (dlg.exec() == QDialog::Accepted) {
        Product updated = dlg.product();
        updated.id = id;
        if (DatabaseManager::instance().updateProduct(updated)) {
            loadData(m_search->text());
            emit dataChanged();
        } else {
            QMessageBox::warning(this, "Error", "Failed to update product.");
        }
    }
}

void ProductsTab::deleteProduct()
{
    auto selected = m_table->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, "Select", "Please select one or more products first.");
        return;
    }

    QList<int>  idsToDelete;
    QStringList names;
    for (const auto& idx : selected) {
        int row = idx.row();
        idsToDelete.append(m_table->item(row, 0)->text().toInt());
        names.append(m_table->item(row, 1)->text());
    }

    QString preview = names.mid(0, 5).join("\n");
    if (names.size() > 5) preview += QString("\n…and %1 more").arg(names.size() - 5);

    QString msg = idsToDelete.size() == 1
        ? QString("Delete product \"%1\"?\n\nThis will also delete all its transactions.").arg(names.first())
        : QString("Delete %1 products?\n\n%2\n\nThis will also delete all their transactions.")
              .arg(idsToDelete.size()).arg(preview);

    if (QMessageBox::question(this, "Confirm Delete", msg) != QMessageBox::Yes) return;

    int failed = 0;
    for (int id : idsToDelete)
        if (!DatabaseManager::instance().deleteProduct(id)) ++failed;

    if (failed > 0)
        QMessageBox::warning(this, "Partial delete",
            QString("Failed to delete %1 of %2 products.").arg(failed).arg(idsToDelete.size()));

    loadData(m_search->text());
    emit dataChanged();
}

void ProductsTab::onSearch(const QString& text)
{
    loadData(text);
}
