#pragma once
#include <QWidget>
#include <QTableWidget>
#include <QDateEdit>
#include <QComboBox>
#include <QLabel>

class TransactionsTab : public QWidget
{
    Q_OBJECT
public:
    explicit TransactionsTab(QWidget* parent = nullptr);

signals:
    void dataChanged();

public slots:
    void refreshFilters();

private slots:
    void addTransaction();
    void deleteTransaction();
    void importFile();
    void exportCsv();
    void applyFilter();

private:
    QTableWidget* m_table;
    QDateEdit*    m_fromDate;
    QDateEdit*    m_toDate;
    QComboBox*    m_typeCombo;
    QComboBox*    m_categoryCombo;
    QComboBox*    m_sourceCombo;
    QLabel*       m_totalLabel;

    void setupUi();
    void loadData();
    int  selectedTxId() const;
};
