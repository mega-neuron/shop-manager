#pragma once
#include <QWidget>
#include <QTableWidget>
#include <QComboBox>
#include <QLabel>

class InventoryTab : public QWidget
{
    Q_OBJECT
public:
    explicit InventoryTab(QWidget* parent = nullptr);

public slots:
    void refresh();

private:
    QTableWidget* m_table;
    QComboBox*    m_categoryCombo;
    QLabel*       m_summaryLabel;

    void setupUi();
    void loadData();
};
