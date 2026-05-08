#include "addproductdialog.h"
#include "database/databasemanager.h"
#include "utils/format.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialogButtonBox>
#include <QLabel>
#include <QMessageBox>

AddProductDialog::AddProductDialog(QWidget* parent, const Product* existing)
    : QDialog(parent), m_isEditMode(existing != nullptr)
{
    setupUi(existing);
    setWindowTitle(existing ? "Edit Product" : "Add Product");
    setMinimumWidth(480);
}

void AddProductDialog::setInitialName(const QString& name)
{
    m_name->setText(name);
}

bool AddProductDialog::addAnother() const
{
    return m_addAnother && m_addAnother->isChecked();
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

    m_category = new QComboBox;
    m_category->setEditable(true);
    m_category->setMinimumWidth(280);
    m_category->addItem("");
    m_category->addItems(DatabaseManager::instance().getCategories());
    form->addRow("Category", m_category);

    m_source = new QComboBox;
    m_source->setEditable(true);
    m_source->setMinimumWidth(280);
    m_source->addItem("");
    m_source->addItems(DatabaseManager::instance().getSources());
    form->addRow("Source / Supplier", m_source);

    m_unitCost = new CleanSpinBox;
    m_unitCost->setPrefix("$ ");
    m_unitCost->setDecimals(2);
    m_unitCost->setRange(0, 9999999);
    m_unitCost->setSingleStep(0.5);
    m_unitCost->setSpecialValueText(" ");   // hide "0" when empty
    form->addRow("Buy (unit cost)", m_unitCost);

    m_sellPrice = new CleanSpinBox;
    m_sellPrice->setPrefix("$ ");
    m_sellPrice->setDecimals(2);
    m_sellPrice->setRange(0, 9999999);
    m_sellPrice->setSingleStep(0.5);
    m_sellPrice->setSpecialValueText(" ");
    form->addRow("Sell price (default)", m_sellPrice);

    connect(m_unitCost, &QDoubleSpinBox::valueChanged, this, [this](double cost) {
        if (m_sellPrice->value() == 0 && cost > 0)
            m_sellPrice->setValue(cost * 1.3);
    });

    main->addLayout(form);

    QLabel* marginLbl = new QLabel;
    marginLbl->setStyleSheet("color:#2196F3;");
    auto updateMargin = [this, marginLbl]() {
        double cost = m_unitCost->value();
        double sell = m_sellPrice->value();
        double margin = (sell > 0 && cost >= 0) ? (sell - cost) / sell * 100 : 0;
        marginLbl->setText(QString("Margin: %1%  |  Profit per unit: %2")
            .arg(fmtNum(margin)).arg(fmtMoney(sell - cost)));
    };
    connect(m_unitCost,  &QDoubleSpinBox::valueChanged, this, updateMargin);
    connect(m_sellPrice, &QDoubleSpinBox::valueChanged, this, updateMargin);
    main->addWidget(marginLbl);

    // "Add another" checkbox — only meaningful when adding new (not editing)
    m_addAnother = nullptr;
    if (!m_isEditMode) {
        m_addAnother = new QCheckBox("Continue adding another product after save");
        m_addAnother->setChecked(true);
        main->addWidget(m_addAnother);
    }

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

    if (p) {
        m_name->setText(p->name);
        m_category->setCurrentText(p->category);
        m_source->setCurrentText(p->source);
        m_unitCost->setValue(p->unitCost);
        m_sellPrice->setValue(p->sellPrice);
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
    return p;
}
