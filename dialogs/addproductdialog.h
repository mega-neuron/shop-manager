#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include "models/product.h"
#include "utils/cleanspinbox.h"

class AddProductDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AddProductDialog(QWidget* parent = nullptr, const Product* existing = nullptr);
    Product product() const;
    bool    addAnother() const;
    void    setInitialName(const QString& name);

private:
    QLineEdit*    m_name;
    QComboBox*    m_category;
    QComboBox*    m_source;
    CleanSpinBox* m_unitCost;
    CleanSpinBox* m_sellPrice;
    QCheckBox*    m_addAnother;
    bool          m_isEditMode;

    void setupUi(const Product* existing);
};
