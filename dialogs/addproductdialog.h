#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QComboBox>
#include "models/product.h"

class AddProductDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AddProductDialog(QWidget* parent = nullptr, const Product* existing = nullptr);
    Product product() const;

private:
    QLineEdit*      m_name;
    QComboBox*      m_category;
    QComboBox*      m_source;
    QDoubleSpinBox* m_unitCost;
    QDoubleSpinBox* m_sellPrice;
    QLineEdit*      m_sku;

    void setupUi(const Product* existing);
};
