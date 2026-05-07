#include "addtransactiondialog.h"
#include "database/databasemanager.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QMessageBox>

AddTransactionDialog::AddTransactionDialog(QWidget* parent) : QDialog(parent)
{
    setupUi();
    setWindowTitle("Add Transaction");
    setMinimumWidth(400);
}

void AddTransactionDialog::setupUi()
{
    QVBoxLayout* main = new QVBoxLayout(this);

    QFormLayout* form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    form->setSpacing(10);

    m_typeCombo = new QComboBox;
    m_typeCombo->addItems({"sell", "special-sell", "usage", "buy"});
    form->addRow("Type", m_typeCombo);

    m_date = new QDateEdit(QDate::currentDate());
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat("yyyy-MM-dd");
    form->addRow("Date", m_date);

    m_productCombo = new QComboBox;
    m_productCombo->setEditable(false);
    m_productCombo->setMinimumWidth(200);
    // Load products
    auto products = DatabaseManager::instance().getProducts();
    for (const auto& p : products) {
        m_productCombo->addItem(p.name);
        m_productIds[p.name]        = p.id;
        m_productCost[p.id]        = p.unitCost;
        m_productSellPrice[p.id]   = p.sellPrice;
    }
    form->addRow("Product *", m_productCombo);

    m_stockLabel = new QLabel;
    m_stockLabel->setStyleSheet("color:#607D8B; font-size:11px;");
    form->addRow("", m_stockLabel);

    m_quantity = new QDoubleSpinBox;
    m_quantity->setDecimals(2);
    m_quantity->setRange(0.01, 999999);
    m_quantity->setValue(1);
    m_quantity->setSingleStep(1);
    form->addRow("Quantity", m_quantity);

    m_price = new QDoubleSpinBox;
    m_price->setPrefix("$ ");
    m_price->setDecimals(2);
    m_price->setRange(0, 9999999);
    m_price->setSingleStep(0.5);
    form->addRow("Unit Price", m_price);

    m_totalLabel = new QLabel("Total: $0.00");
    m_totalLabel->setStyleSheet("font-weight:bold; font-size:14px; color:#2196F3;");
    form->addRow("", m_totalLabel);

    m_notes = new QLineEdit;
    m_notes->setPlaceholderText("Optional");
    form->addRow("Notes", m_notes);

    main->addLayout(form);

    QDialogButtonBox* btns = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, this, [this]() {
        if (m_productCombo->currentText().isEmpty()) {
            QMessageBox::warning(this, "Validation", "Please select a product.");
            return;
        }
        if (m_quantity->value() <= 0) {
            QMessageBox::warning(this, "Validation", "Quantity must be greater than 0.");
            return;
        }
        accept();
    });
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
    main->addWidget(btns);

    connect(m_typeCombo,    &QComboBox::currentIndexChanged,  this, &AddTransactionDialog::onTypeChanged);
    connect(m_productCombo, &QComboBox::currentIndexChanged,  this, &AddTransactionDialog::onProductChanged);
    connect(m_quantity,     &QDoubleSpinBox::valueChanged,    this, &AddTransactionDialog::updateTotal);
    connect(m_price,        &QDoubleSpinBox::valueChanged,    this, &AddTransactionDialog::updateTotal);

    onProductChanged();
}

void AddTransactionDialog::onProductChanged()
{
    QString name = m_productCombo->currentText();
    if (!m_productIds.contains(name)) return;

    int id = m_productIds[name];

    // Show current stock
    auto inv = DatabaseManager::instance().getInventory();
    for (const auto& item : inv) {
        if (item.productId == id) {
            m_stockLabel->setText(QString("Current stock: %1 units").arg(item.stock, 0, 'f', 2));
            break;
        }
    }

    onTypeChanged();
}

void AddTransactionDialog::onTypeChanged()
{
    QString name = m_productCombo->currentText();
    if (!m_productIds.contains(name)) return;

    int id      = m_productIds[name];
    QString typ = m_typeCombo->currentText();

    // Pre-fill price: buy → unit cost, usage → unit cost, sell types → sell price
    double defaultPrice = (typ == "buy" || typ == "usage")
                          ? m_productCost[id]
                          : m_productSellPrice[id];
    m_price->setValue(defaultPrice);

    updateTotal();
}

void AddTransactionDialog::updateTotal()
{
    double total = m_quantity->value() * m_price->value();
    m_totalLabel->setText(QString("Total: $%1").arg(total, 0, 'f', 2));
}

Transaction AddTransactionDialog::transaction() const
{
    Transaction t;
    t.date      = m_date->date();
    t.type      = m_typeCombo->currentText();
    t.quantity  = m_quantity->value();
    t.price     = m_price->value();
    t.total     = t.quantity * t.price;
    t.notes     = m_notes->text().trimmed();

    QString name = m_productCombo->currentText();
    if (m_productIds.contains(name))
        t.productId = m_productIds[name];

    return t;
}
