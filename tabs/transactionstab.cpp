#include "transactionstab.h"
#include "database/databasemanager.h"
#include "dialogs/addtransactiondialog.h"
#include "excel/excelimporter.h"
#include "utils/format.h"
#include "auth/authmanager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QLabel>
#include <QFile>
#include <QTextStream>

static const QStringList HEADERS = {
    "ID", "Date", "Product", "Category", "Source",
    "Type", "Qty", "Unit Price", "Total", "Currency Rate", "Notes"
};

TransactionsTab::TransactionsTab(QWidget* parent) : QWidget(parent)
{
    setupUi();
    refreshFilters();
    loadData();
}

void TransactionsTab::setupUi()
{
    QVBoxLayout* main = new QVBoxLayout(this);
    main->setContentsMargins(12, 12, 12, 12);
    main->setSpacing(8);

    // Filter row
    QHBoxLayout* filterRow = new QHBoxLayout;
    filterRow->setSpacing(8);
    filterRow->addWidget(new QLabel("From:"));
    m_fromDate = new QDateEdit(QDate::currentDate().addMonths(-1));
    m_fromDate->setCalendarPopup(true);
    m_fromDate->setDisplayFormat("yyyy-MM-dd");
    filterRow->addWidget(m_fromDate);
    filterRow->addWidget(new QLabel("To:"));
    m_toDate = new QDateEdit(QDate::currentDate());
    m_toDate->setCalendarPopup(true);
    m_toDate->setDisplayFormat("yyyy-MM-dd");
    filterRow->addWidget(m_toDate);
    filterRow->addWidget(new QLabel("Type:"));
    m_typeCombo = new QComboBox;
    m_typeCombo->addItems({"All", "sell", "own-use", "buy", "special-buy"});
    filterRow->addWidget(m_typeCombo);
    filterRow->addWidget(new QLabel("Category:"));
    m_categoryCombo = new QComboBox;
    m_categoryCombo->setMinimumWidth(120);
    filterRow->addWidget(m_categoryCombo);
    filterRow->addWidget(new QLabel("Source:"));
    m_sourceCombo = new QComboBox;
    m_sourceCombo->setMinimumWidth(120);
    filterRow->addWidget(m_sourceCombo);

    QPushButton* filterBtn = new QPushButton("Apply");
    connect(filterBtn, &QPushButton::clicked, this, &TransactionsTab::applyFilter);
    filterRow->addWidget(filterBtn);
    filterRow->addStretch();
    main->addLayout(filterRow);

    connect(m_fromDate,     &QDateEdit::dateChanged,    this, &TransactionsTab::applyFilter);
    connect(m_toDate,       &QDateEdit::dateChanged,    this, &TransactionsTab::applyFilter);
    connect(m_typeCombo,    &QComboBox::currentIndexChanged, this, &TransactionsTab::applyFilter);
    connect(m_categoryCombo,&QComboBox::currentIndexChanged, this, &TransactionsTab::applyFilter);
    connect(m_sourceCombo,  &QComboBox::currentIndexChanged, this, &TransactionsTab::applyFilter);

    // Toolbar
    QHBoxLayout* toolbar = new QHBoxLayout;
    const bool admin = AuthManager::instance().isAdmin();

    QPushButton* addBtn = new QPushButton("+ Add Transaction");
    toolbar->addWidget(addBtn);
    connect(addBtn, &QPushButton::clicked, this, &TransactionsTab::addTransaction);

    if (admin) {
        QPushButton* importBtn = new QPushButton("Import CSV / Excel");
        QPushButton* exportBtn = new QPushButton("Export CSV");
        toolbar->addWidget(importBtn);
        toolbar->addWidget(exportBtn);
        connect(importBtn, &QPushButton::clicked, this, &TransactionsTab::importFile);
        connect(exportBtn, &QPushButton::clicked, this, &TransactionsTab::exportCsv);
    }
    toolbar->addStretch();
    m_totalLabel = new QLabel;
    m_totalLabel->setStyleSheet("font-weight:bold;");
    toolbar->addWidget(m_totalLabel);

    if (admin) {
        QPushButton* delBtn = new QPushButton("Delete");
        delBtn->setStyleSheet("QPushButton { color:#c0392b; }");
        toolbar->addWidget(delBtn);
        connect(delBtn, &QPushButton::clicked, this, &TransactionsTab::deleteTransaction);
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
    m_table->verticalHeader()->setVisible(false);
    m_table->setColumnHidden(0, true);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    main->addWidget(m_table);
}

void TransactionsTab::refreshFilters()
{
    auto& db = DatabaseManager::instance();

    QString prevCat = m_categoryCombo->currentText();
    QString prevSrc = m_sourceCombo->currentText();

    m_categoryCombo->blockSignals(true);
    m_sourceCombo->blockSignals(true);

    m_categoryCombo->clear();
    m_categoryCombo->addItem("All");
    m_categoryCombo->addItems(db.getCategories());

    m_sourceCombo->clear();
    m_sourceCombo->addItem("All");
    m_sourceCombo->addItems(db.getSources());

    int ci = m_categoryCombo->findText(prevCat);
    m_categoryCombo->setCurrentIndex(ci >= 0 ? ci : 0);
    int si = m_sourceCombo->findText(prevSrc);
    m_sourceCombo->setCurrentIndex(si >= 0 ? si : 0);

    m_categoryCombo->blockSignals(false);
    m_sourceCombo->blockSignals(false);

    loadData();
}

void TransactionsTab::applyFilter()
{
    loadData();
}

void TransactionsTab::loadData()
{
    QDate from = m_fromDate->date();
    QDate to   = m_toDate->date();
    QString type     = m_typeCombo->currentIndex() == 0    ? QString() : m_typeCombo->currentText();
    QString category = m_categoryCombo->currentIndex() == 0 ? QString() : m_categoryCombo->currentText();
    QString source   = m_sourceCombo->currentIndex() == 0   ? QString() : m_sourceCombo->currentText();

    auto txList = DatabaseManager::instance().getTransactions(from, to, type, category, source);

    m_table->setSortingEnabled(false);
    m_table->setRowCount(0);
    m_table->setRowCount(txList.size());

    double totalRevenue = 0, totalCost = 0;
    int row = 0;
    for (const auto& t : txList) {
        m_table->setItem(row, 0, new QTableWidgetItem(QString::number(t.id)));
        m_table->setItem(row, 1, new QTableWidgetItem(t.date.toString("yyyy-MM-dd")));
        m_table->setItem(row, 2, new QTableWidgetItem(t.productName));
        m_table->setItem(row, 3, new QTableWidgetItem(t.category));
        m_table->setItem(row, 4, new QTableWidgetItem(t.source));

        QTableWidgetItem* typeItem = new QTableWidgetItem(t.type.toUpper());
        QColor typeColor;
        if      (t.type == "sell")         typeColor = QColor("#27ae60");  // green
        else if (t.type == "own-use")      typeColor = QColor("#8e44ad");  // purple
        else if (t.type == "special-buy")  typeColor = QColor("#e67e22");  // orange
        else                               typeColor = QColor("#e74c3c");  // red (buy)
        typeItem->setForeground(typeColor);
        typeItem->setTextAlignment(Qt::AlignCenter);
        m_table->setItem(row, 5, typeItem);

        auto numItem = [&](int col, const QString& display, double sortVal) {
            QTableWidgetItem* item = new QTableWidgetItem(display);
            item->setData(Qt::UserRole, sortVal);
            item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            m_table->setItem(row, col, item);
        };
        numItem(6, fmtNum(t.quantity),   t.quantity);
        numItem(7, fmtMoney(t.price),    t.price);
        numItem(8, fmtMoney(t.total),    t.total);
        if (t.currencyRate > 0) numItem(9, fmtNum(t.currencyRate), t.currencyRate);
        else                    m_table->setItem(row, 9, new QTableWidgetItem(QString()));
        m_table->setItem(row, 10, new QTableWidgetItem(t.notes));

        if (t.type == "sell")                                    totalRevenue += t.total;
        else if (t.type == "buy" || t.type == "special-buy")    totalCost    += t.total;
        ++row;
    }

    m_table->setSortingEnabled(true);
    m_table->resizeColumnsToContents();
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);

    m_totalLabel->setText(QString("Revenue: %1  |  Purchases: %2  |  %3 rows")
        .arg(fmtMoney(totalRevenue))
        .arg(fmtMoney(totalCost))
        .arg(txList.size()));
}

int TransactionsTab::selectedTxId() const
{
    int row = m_table->currentRow();
    if (row < 0) return -1;
    QTableWidgetItem* item = m_table->item(row, 0);
    return item ? item->text().toInt() : -1;
}

void TransactionsTab::addTransaction()
{
    while (true) {
        AddTransactionDialog dlg(this);
        if (dlg.exec() != QDialog::Accepted) break;

        if (!DatabaseManager::instance().addTransaction(dlg.transaction())) {
            QMessageBox::warning(this, "Error", "Failed to add transaction.");
            continue;
        }

        loadData();
        emit dataChanged();

        if (!dlg.addAnother()) break;
    }
}

void TransactionsTab::deleteTransaction()
{
    auto selected = m_table->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, "Select", "Please select one or more transactions first.");
        return;
    }

    QList<int> idsToDelete;
    for (const auto& idx : selected)
        idsToDelete.append(m_table->item(idx.row(), 0)->text().toInt());

    QString msg = idsToDelete.size() == 1
        ? "Delete this transaction?"
        : QString("Delete %1 transactions?").arg(idsToDelete.size());

    if (QMessageBox::question(this, "Confirm Delete", msg) != QMessageBox::Yes) return;

    int failed = 0;
    for (int id : idsToDelete)
        if (!DatabaseManager::instance().deleteTransaction(id)) ++failed;

    if (failed > 0)
        QMessageBox::warning(this, "Partial delete",
            QString("Failed to delete %1 of %2 transactions.").arg(failed).arg(idsToDelete.size()));

    loadData();
    emit dataChanged();
}

void TransactionsTab::importFile()
{
    QString path = QFileDialog::getOpenFileName(this, "Import File", {},
        "Spreadsheet files (*.csv *.xlsx *.xls);;CSV files (*.csv);;All files (*)");
    if (path.isEmpty()) return;

    ExcelImporter importer;
    auto result = importer.import(path);
    if (!result.error.isEmpty()) {
        QMessageBox::warning(this, "Import Error", result.error);
        return;
    }

    int imported = 0, failed = 0;
    for (const auto& t : result.transactions) {
        if (DatabaseManager::instance().addTransaction(t)) ++imported;
        else                                               ++failed;
    }

    QMessageBox::information(this, "Import Complete",
        QString("Imported: %1 rows\nFailed: %2 rows%3")
            .arg(imported)
            .arg(failed)
            .arg(failed > 0 ? "\n\nFailed rows may have unknown product names. "
                              "Add the products first, then re-import." : ""));

    if (imported > 0) {
        loadData();
        emit dataChanged();
    }
}

void TransactionsTab::exportCsv()
{
    if (m_table->rowCount() == 0) {
        QMessageBox::information(this, "Nothing to export",
            "The current view has no transactions.");
        return;
    }

    QString defaultName = QString("transactions_%1_to_%2.csv")
        .arg(m_fromDate->date().toString("yyyy-MM-dd"))
        .arg(m_toDate->date().toString("yyyy-MM-dd"));

    QString path = QFileDialog::getSaveFileName(this, "Export Transactions",
        defaultName, "CSV files (*.csv)");
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Export Error", "Cannot write to file:\n" + path);
        return;
    }

    QTextStream out(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    out.setEncoding(QStringConverter::Utf8);
#else
    out.setCodec("UTF-8");
#endif

    // Header (skip the hidden ID column)
    QStringList hdrs;
    for (int c = 1; c < m_table->columnCount(); ++c)
        hdrs << m_table->horizontalHeaderItem(c)->text();
    out << hdrs.join(",") << "\n";

    auto escape = [](QString v) {
        if (v.contains(',') || v.contains('"') || v.contains('\n'))
            v = "\"" + v.replace("\"", "\"\"") + "\"";
        return v;
    };

    for (int r = 0; r < m_table->rowCount(); ++r) {
        QStringList row;
        for (int c = 1; c < m_table->columnCount(); ++c) {
            QTableWidgetItem* item = m_table->item(r, c);
            row << escape(item ? item->text() : QString());
        }
        out << row.join(",") << "\n";
    }

    QMessageBox::information(this, "Export Complete",
        QString("Exported %1 transactions to:\n%2")
            .arg(m_table->rowCount()).arg(path));
}
