#include "addproductdialog.h"
#include "database/databasemanager.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialogButtonBox>
#include <QLabel>
#include <QMessageBox>

AddProductDialog::AddProductDialog(QWidget* parent, const Product* existing)
    : QDialog(parent)
{
    setupUi(existing);
    setWindowTitle(existing ? "Edit Product" : "Add Product");
    setMinimumWidth(380);
}

void AddProductDialog::setupUi(const Product* p)
{
    QVBoxLayout* main = new QVBoxLayout(this);

    QFormLayout* form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    form->setSpacing(10);

    m_name = new QLineEdit;
    m_name->setPlaceholderText("Required");
    form->addRow("Name *", m_name);

    // Category — editable combo (existing or new)
    m_category = new QComboBox;
    m_category->setEditable(true);
    m_category->addItem("");
    m_category->addItems(DatabaseManager::instance().getCategories());
    form->addRow("Category", m_category);

    // Source — editable combo
    m_source = new QComboBox;
    m_source->setEditable(true);
    m_source->addItem("");
    m_source->addItems(DatabaseManager::instance().getSources());
    form->addRow("Source / Supplier", m_source);

    m_unitCost = new QDoubleSpinBox;
    m_unitCost->setPrefix("$ ");
    m_unitCost->setDecimals(2);
    m_unitCost->setRange(0, 9999999);
    m_unitCost->setSingleStep(0.5);
    form->addRow("Buy (unit cost)", m_unitCost);

    m_sellPrice = new QDoubleSpinBox;
    m_sellPrice->setPrefix("$ ");
    m_sellPrice->setDecimals(2);
    m_sellPrice->setRange(0, 9999999);
    m_sellPrice->setSingleStep(0.5);
    form->addRow("Sell price (default)", m_sellPrice);

    // Auto-suggest margin when cost changes
    connect(m_unitCost, &QDoubleSpinBox::valueChanged, this, [this](double cost) {
        if (m_sellPrice->value() == 0 && cost > 0)
            m_sellPrice->setValue(cost * 1.3);
    });

    m_sku = new QLineEdit;
    m_sku->setPlaceholderText("Optional");
    form->addRow("SKU / Code", m_sku);

    main->addLayout(form);

    // Margin preview
    QLabel* marginLbl = new QLabel;
    marginLbl->setStyleSheet("color:#2196F3;");
    auto updateMargin = [this, marginLbl]() {
        double cost = m_unitCost->value();
        double sell = m_sellPrice->value();
        double margin = (sell > 0 && cost >= 0) ? (sell - cost) / sell * 100 : 0;
        marginLbl->setText(QString("Margin: %1%  |  Profit per unit: $%2")
            .arg(margin, 0, 'f', 1)
            .arg(sell - cost, 0, 'f', 2));
    };
    connect(m_unitCost,  &QDoubleSpinBox::valueChanged, this, updateMargin);
    connect(m_sellPrice, &QDoubleSpinBox::valueChanged, this, updateMargin);
    main->addWidget(marginLbl);

    QDialogButtonBox* btns = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, this, [this]() {
        if (m_name->text().trimmed().isEmpty()) {
            QMessageBox::warning(this, "Validation", "Product name is required.");
            return;
        }
        accept();
    });
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
    main->addWidget(btns);

    // Populate if editing
    if (p) {
        m_name->setText(p->name);
        m_category->setCurrentText(p->category);
        m_source->setCurrentText(p->source);
        m_unitCost->setValue(p->unitCost);
        m_sellPrice->setValue(p->sellPrice);
        m_sku->setText(p->sku);
    }
    updateMargin();
}

Product AddProductDialog::product() const
{
    Product p;
    p.name      = m_name->text().trimmed();
    p.category  = m_category->currentText().trimmed();
    p.source    = m_source->currentText().trimmed();
    p.unitCost  = m_unitCost->value();
    p.sellPrice = m_sellPrice->value();
    p.sku       = m_sku->text().trimmed();
    return p;
}
