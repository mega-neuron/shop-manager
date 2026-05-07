#pragma once
#include <QWidget>
#include <QTableWidget>
#include <QDateEdit>
#include <QComboBox>
#include <QLabel>
#include <QtCharts/QChartView>

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
QT_CHARTS_USE_NAMESPACE
#endif

class ReportsTab : public QWidget
{
    Q_OBJECT
public:
    explicit ReportsTab(QWidget* parent = nullptr);

public slots:
    void refresh();

private slots:
    void onGroupByChanged();
    void exportCsv();

private:
    // Filters
    QDateEdit* m_fromDate;
    QDateEdit* m_toDate;
    QComboBox* m_groupByCombo;   // Product / Category / Source / Daily
    QComboBox* m_categoryCombo;
    QComboBox* m_sourceCombo;

    // Summary
    QLabel*       m_summaryLabel;
    QTableWidget* m_table;
    QChartView*   m_chartView;

    void setupUi();
    void loadData();
    void updateChart(const QStringList& labels,
                     const QList<double>& revenue,
                     const QList<double>& profit);
};
