#pragma once
#include <QDialog>
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QLabel>
#include "models/transaction.h"

class AddTransactionDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AddTransactionDialog(QWidget* parent = nullptr);
    Transaction transaction() const;

private:
    QComboBox*      m_typeCombo;
    QDateEdit*      m_date;
    QComboBox*      m_productCombo;
    QDoubleSpinBox* m_quantity;
    QDoubleSpinBox* m_price;
    QLineEdit*      m_notes;
    QLabel*         m_totalLabel;
    QLabel*         m_stockLabel;

    QMap<QString, int>    m_productIds;
    QMap<int, double>     m_productCost;
    QMap<int, double>     m_productSellPrice;

    void setupUi();
    void onProductChanged();
    void onTypeChanged();
    void updateTotal();
};
