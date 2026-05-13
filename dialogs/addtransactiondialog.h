#pragma once
#include <QDialog>
#include <QComboBox>
#include <QDateEdit>
#include <QLineEdit>
#include <QLabel>
#include <QCheckBox>
#include "models/transaction.h"
#include "utils/cleanspinbox.h"

class AddTransactionDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AddTransactionDialog(QWidget* parent = nullptr);
    Transaction transaction() const;
    bool        addAnother() const;

private:
    QComboBox*    m_typeCombo;
    QDateEdit*    m_date;
    QComboBox*    m_productCombo;
    CleanSpinBox* m_quantity;
    CleanSpinBox* m_price;
    CleanSpinBox* m_currencyRate;
    QLineEdit*    m_notes;
    QLabel*       m_totalLabel;
    QLabel*       m_stockLabel;
    QCheckBox*    m_addAnother;

    QMap<QString, int> m_productIds;
    QMap<int, double>  m_productCost;
    QMap<int, double>  m_productSellPrice;
    QMap<int, double>  m_productStock;

    void setupUi();
    void reloadProducts(const QString& selectName = {});
    void onProductChanged();
    void onTypeChanged();
    void updateTotal();
    void newProduct();
};
