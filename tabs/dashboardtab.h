#pragma once
#include <QWidget>
#include <QLabel>
#include <QDateEdit>
#include <QComboBox>
#include <QFrame>
#include <QtCharts/QChartView>

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
QT_CHARTS_USE_NAMESPACE
#endif

class DashboardTab : public QWidget
{
    Q_OBJECT
public:
    explicit DashboardTab(QWidget* parent = nullptr);

public slots:
    void refresh();

private:
    // Date range
    QDateEdit*  m_fromDate;
    QDateEdit*  m_toDate;

    // KPI cards
    QLabel* m_lblRevenue;
    QLabel* m_lblCost;
    QLabel* m_lblProfit;
    QLabel* m_lblMargin;
    QLabel* m_lblOwnUse;
    QLabel* m_lblTxCount;

    // Charts
    QChartView* m_trendView;
    QChartView* m_topProductsView;
    QChartView* m_categoryView;

    void setupUi();
    QFrame* makeKpiCard(const QString& title, QLabel*& valueLabel, const QString& color);
    void refreshTrend();
    void refreshTopProducts();
    void refreshCategory();
};
