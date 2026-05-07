#pragma once
#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>

class ProductsTab : public QWidget
{
    Q_OBJECT
public:
    explicit ProductsTab(QWidget* parent = nullptr);

signals:
    void dataChanged();

private slots:
    void addProduct();
    void editProduct();
    void deleteProduct();
    void onSearch(const QString& text);

private:
    QTableWidget* m_table;
    QLineEdit*    m_search;

    void setupUi();
    void loadData(const QString& search = {});
    int  selectedProductId() const;
};
