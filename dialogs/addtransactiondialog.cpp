#include "addtransactiondialog.h"
#include "addproductdialog.h"
#include "database/databasemanager.h"
#include "utils/format.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QCompleter>

AddTransactionDialog::AddTransactionDialog(QWidget* parent) : QDialog(parent)
{
    setupUi();
    setWindowTitle("Add Transaction");
    setMinimumWidth(420);
}

bool AddTransactionDialog::addAnother() const
{
    return m_addAnother && m_addAnother->isChecked();
}

void AddTransactionDialog::setupUi()
{
    QVBoxLayout* main = new QVBoxLayout(this);

    QFormLayout* form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    form->setSpacing(10);

    m_typeCombo = new QComboBox;
    m_typeCombo->addItems({"sell", "own-use", "buy", "special-buy"});
    form->addRow("Type", m_typeCombo);

    m_date = new QDateEdit(QDate::currentDate());
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat("yyyy-MM-dd");
    form->addRow("Date", m_date);

    // Product row: combo + "+ New" button
    QHBoxLayout* prodRow = new QHBoxLayout;
    m_productCombo = new QComboBox;
    m_productCombo->setEditable(true);
    m_productCombo->setInsertPolicy(QComboBox::NoInsert);
    m_productCombo->setMinimumWidth(220);
    // Make the dropdown filter as the user types (case-insensitive substring)
    if (auto* c = m_productCombo->completer()) {
        c->setCaseSensitivity(Qt::CaseInsensitive);
        c->setFilterMode(Qt::MatchContains);
        c->setCompletionMode(QCompleter::PopupCompletion);
    }
    m_productCombo->lineEdit()->setPlaceholderText("Type to search…");
    QPushButton* newProdBtn = new QPushButton("+ New");
    newProdBtn->setToolTip("Create a new product");
    connect(newProdBtn, &QPushButton::clicked, this, &AddTransactionDialog::newProduct);
    prodRow->addWidget(m_productCombo, 1);
    prodRow->addWidget(newProdBtn);
    form->addRow("Product *", prodRow);

    m_stockLabel = new QLabel;
    m_stockLabel->setStyleSheet("color:#607D8B; font-size:11px;");
    form->addRow("", m_stockLabel);

    m_quantity = new CleanSpinBox;
    m_quantity->setDecimals(2);
    m_quantity->setRange(0.01, 999999);
    m_quantity->setValue(1);
    m_quantity->setSingleStep(1);
    form->addRow("Quantity", m_quantity);

    m_price = new CleanSpinBox;
    m_price->setPrefix("$ ");
    m_price->setDecimals(2);
    m_price->setRange(0, 9999999);
    m_price->setSingleStep(0.5);
    m_price->setSpecialValueText(" ");
    form->addRow("Unit Price", m_price);

    m_totalLabel = new QLabel("Total: $0");
    m_totalLabel->setStyleSheet("font-weight:bold; font-size:14px; color:#2196F3;");
    form->addRow("", m_totalLabel);

    m_currencyRate = new CleanSpinBox;
    m_currencyRate->setDecimals(4);
    m_currencyRate->setRange(0, 9999999);
    m_currencyRate->setSingleStep(0.01);
    m_currencyRate->setSpecialValueText(" ");
    form->addRow("Currency rate (optional)", m_currencyRate);

    m_notes = new QLineEdit;
    m_notes->setPlaceholderText("Optional");
    form->addRow("Notes", m_notes);

    main->addLayout(form);

    m_addAnother = new QCheckBox("Continue adding another transaction after save");
    m_addAnother->setChecked(true);
    main->addWidget(m_addAnother);

    QDialogButtonBox* btns = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, this, [this]() {
        if (m_productCombo->currentText().isEmpty()
            || !m_productIds.contains(m_productCombo->currentText())) {
            QMessageBox::warning(this, "Validation", "Please select a product.");
            return;
        }
        if (m_quantity->value() <= 0) {
            QMessageBox::warning(this, "Validation", "Quantity must be greater than 0.");
            return;
        }
        // Stock check on sell
        if (m_typeCombo->currentText() == "sell") {
            int    pid       = m_productIds[m_productCombo->currentText()];
            double available = m_productStock.value(pid, 0.0);
            if (m_quantity->value() > available) {
                QMessageBox::warning(this, "Out of stock",
                    QString("Stock is already out, can you check again?\n\n"
                            "Current stock: %1\nRequested: %2")
                        .arg(fmtNum(available)).arg(fmtNum(m_quantity->value())));
                return;
            }
        }
        accept();
    });
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
    main->addWidget(btns);

    connect(m_typeCombo,    &QComboBox::currentIndexChanged, this, &AddTransactionDialog::onTypeChanged);
    connect(m_productCombo, &QComboBox::currentIndexChanged, this, &AddTransactionDialog::onProductChanged);
    connect(m_quantity,     &QDoubleSpinBox::valueChanged,   this, &AddTransactionDialog::updateTotal);
    connect(m_price,        &QDoubleSpinBox::valueChanged,   this, &AddTransactionDialog::updateTotal);

    reloadProducts();
    onProductChanged();
}

void AddTransactionDialog::reloadProducts(const QString& selectName)
{
    QString prev = selectName.isEmpty() ? m_productCombo->currentText() : selectName;

    m_productCombo->blockSignals(true);
    m_productCombo->clear();
    m_productIds.clear();
    m_productCost.clear();
    m_productSellPrice.clear();
    m_productStock.clear();

    auto& db = DatabaseManager::instance();
    auto products = db.getProducts();
    for (const auto& p : products) {
        m_productCombo->addItem(p.name);
        m_productIds[p.name]      = p.id;
        m_productCost[p.id]       = p.unitCost;
        m_productSellPrice[p.id]  = p.sellPrice;
    }

    // Cache current stock per product
    auto inv = db.getInventory();
    for (const auto& it : inv) m_productStock[it.productId] = it.stock;

    int idx = m_productCombo->findText(prev);
    if (idx >= 0) m_productCombo->setCurrentIndex(idx);
    m_productCombo->blockSignals(false);
}

void AddTransactionDialog::newProduct()
{
    AddProductDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        Product p = dlg.product();
        if (DatabaseManager::instance().addProduct(p)) {
            reloadProducts(p.name);
            onProductChanged();
        } else {
            QMessageBox::warning(this, "Error",
                "Failed to add product. Name may already exist.");
        }
    }
}

void AddTransactionDialog::onProductChanged()
{
    QString name = m_productCombo->currentText();
    if (!m_productIds.contains(name)) {
        m_stockLabel->clear();
        return;
    }

    int    id    = m_productIds[name];
    double stock = m_productStock.value(id, 0.0);

    QString stockTxt = QString("Current stock: %1 units").arg(fmtNum(stock));
    if (stock <= 0)
        stockTxt = QString("<span style='color:#c0392b;'>OUT OF STOCK</span> — sell will be blocked");
    else if (stock <= 5)
        stockTxt = QString("<span style='color:#e67e22;'>Low stock: %1 units</span>").arg(fmtNum(stock));
    m_stockLabel->setText(stockTxt);

    onTypeChanged();
}

void AddTransactionDialog::onTypeChanged()
{
    QString name = m_productCombo->currentText();
    if (!m_productIds.contains(name)) return;

    int     id  = m_productIds[name];
    QString typ = m_typeCombo->currentText();

    double defaultPrice = (typ == "buy" || typ == "special-buy" || typ == "own-use")
                          ? m_productCost[id]
                          : m_productSellPrice[id];
    m_price->setValue(defaultPrice);

    updateTotal();
}

void AddTransactionDialog::updateTotal()
{
    double total = m_quantity->value() * m_price->value();
    m_totalLabel->setText(QString("Total: %1").arg(fmtMoney(total)));
}

Transaction AddTransactionDialog::transaction() const
{
    Transaction t;
    t.date         = m_date->date();
    t.type         = m_typeCombo->currentText();
    t.quantity     = m_quantity->value();
    t.price        = m_price->value();
    t.total        = t.quantity * t.price;
    t.currencyRate = m_currencyRate->value();
    t.notes        = m_notes->text().trimmed();

    QString name = m_productCombo->currentText();
    if (m_productIds.contains(name))
        t.productId = m_productIds[name];

    return t;
}
