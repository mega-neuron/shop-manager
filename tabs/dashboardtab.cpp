#include "dashboardtab.h"
#include "database/databasemanager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QScrollArea>
#include <QGroupBox>
#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QValueAxis>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QBarSeries>
#include <QtCharts/QHorizontalBarSeries>
#include <QDateTime>

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
QT_CHARTS_USE_NAMESPACE
#endif

static QString fmtMoney(double v)
{
    return QString("$%1").arg(v, 0, 'f', 2);
}

DashboardTab::DashboardTab(QWidget* parent) : QWidget(parent)
{
    setupUi();
    refresh();
}

QFrame* DashboardTab::makeKpiCard(const QString& title, QLabel*& valueLabel, const QString& color)
{
    QFrame* card = new QFrame;
    card->setFrameShape(QFrame::StyledPanel);
    card->setStyleSheet(QString(
        "QFrame { background:%1; border-radius:8px; padding:8px; }"
        "QLabel { color:white; }").arg(color));
    card->setMinimumWidth(160);

    QLabel* titleLbl = new QLabel(title, card);
    titleLbl->setStyleSheet("font-size:12px; opacity:0.85;");

    valueLabel = new QLabel("—", card);
    valueLabel->setStyleSheet("font-size:22px; font-weight:bold;");
    valueLabel->setAlignment(Qt::AlignLeft);

    QVBoxLayout* l = new QVBoxLayout(card);
    l->setContentsMargins(12, 10, 12, 10);
    l->addWidget(titleLbl);
    l->addWidget(valueLabel);
    return card;
}

void DashboardTab::setupUi()
{
    QScrollArea* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    QWidget* content = new QWidget;
    QVBoxLayout* main = new QVBoxLayout(content);
    main->setSpacing(16);
    main->setContentsMargins(16, 16, 16, 16);

    // ── Date range bar ───────────────────────────────────────────────────────
    QHBoxLayout* dateRow = new QHBoxLayout;
    dateRow->addWidget(new QLabel("From:"));
    m_fromDate = new QDateEdit(QDate::currentDate().addMonths(-1));
    m_fromDate->setCalendarPopup(true);
    m_fromDate->setDisplayFormat("yyyy-MM-dd");
    dateRow->addWidget(m_fromDate);
    dateRow->addWidget(new QLabel("To:"));
    m_toDate = new QDateEdit(QDate::currentDate());
    m_toDate->setCalendarPopup(true);
    m_toDate->setDisplayFormat("yyyy-MM-dd");
    dateRow->addWidget(m_toDate);

    auto addPreset = [&](const QString& label, int months) {
        QPushButton* btn = new QPushButton(label);
        btn->setFixedHeight(28);
        connect(btn, &QPushButton::clicked, this, [this, months]() {
            m_fromDate->setDate(months == 0
                ? QDate::currentDate()
                : QDate::currentDate().addMonths(-months));
            m_toDate->setDate(QDate::currentDate());
            refresh();
        });
        dateRow->addWidget(btn);
    };
    addPreset("Today",   0);
    addPreset("30d",     1);
    addPreset("3 mo",    3);
    addPreset("This yr", 0);   // override below
    {
        QPushButton* btn = new QPushButton("This yr");
        btn->setFixedHeight(28);
        connect(btn, &QPushButton::clicked, this, [this]() {
            m_fromDate->setDate(QDate(QDate::currentDate().year(), 1, 1));
            m_toDate->setDate(QDate::currentDate());
            refresh();
        });
        dateRow->addWidget(btn);
        // remove the duplicate "This yr" added by addPreset
    }
    dateRow->addStretch();

    QPushButton* refreshBtn = new QPushButton("Refresh");
    connect(refreshBtn, &QPushButton::clicked, this, &DashboardTab::refresh);
    dateRow->addWidget(refreshBtn);
    main->addLayout(dateRow);

    connect(m_fromDate, &QDateEdit::dateChanged, this, &DashboardTab::refresh);
    connect(m_toDate,   &QDateEdit::dateChanged, this, &DashboardTab::refresh);

    // ── KPI cards ────────────────────────────────────────────────────────────
    QHBoxLayout* kpiRow = new QHBoxLayout;
    kpiRow->setSpacing(12);
    kpiRow->addWidget(makeKpiCard("Revenue",      m_lblRevenue,  "#2196F3"));
    kpiRow->addWidget(makeKpiCard("Purchases",    m_lblCost,     "#FF9800"));
    kpiRow->addWidget(makeKpiCard("Gross Profit", m_lblProfit,   "#4CAF50"));
    kpiRow->addWidget(makeKpiCard("Margin %",     m_lblMargin,   "#9C27B0"));
    kpiRow->addWidget(makeKpiCard("Own Use Cost", m_lblOwnUse,   "#8e44ad"));
    kpiRow->addWidget(makeKpiCard("Transactions", m_lblTxCount,  "#607D8B"));
    kpiRow->addStretch();
    main->addLayout(kpiRow);

    // ── Revenue vs Cost trend chart ──────────────────────────────────────────
    QGroupBox* trendBox = new QGroupBox("Revenue & Profit Trend");
    QVBoxLayout* trendLayout = new QVBoxLayout(trendBox);
    m_trendView = new QChartView;
    m_trendView->setRenderHint(QPainter::Antialiasing);
    m_trendView->setMinimumHeight(260);
    trendLayout->addWidget(m_trendView);
    main->addWidget(trendBox);

    // ── Bottom: top products + category breakdown ────────────────────────────
    QHBoxLayout* bottomRow = new QHBoxLayout;
    bottomRow->setSpacing(12);

    QGroupBox* prodBox = new QGroupBox("Top 10 Products by Revenue");
    QVBoxLayout* prodLayout = new QVBoxLayout(prodBox);
    m_topProductsView = new QChartView;
    m_topProductsView->setRenderHint(QPainter::Antialiasing);
    m_topProductsView->setMinimumHeight(300);
    prodLayout->addWidget(m_topProductsView);
    bottomRow->addWidget(prodBox, 2);

    QGroupBox* catBox = new QGroupBox("Revenue by Category");
    QVBoxLayout* catLayout = new QVBoxLayout(catBox);
    m_categoryView = new QChartView;
    m_categoryView->setRenderHint(QPainter::Antialiasing);
    m_categoryView->setMinimumHeight(300);
    catLayout->addWidget(m_categoryView);
    bottomRow->addWidget(catBox, 1);

    main->addLayout(bottomRow);
    main->addStretch();

    scroll->setWidget(content);

    QVBoxLayout* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(scroll);
}

void DashboardTab::refresh()
{
    QDate from = m_fromDate->date();
    QDate to   = m_toDate->date();
    if (from > to) return;

    auto kpi = DatabaseManager::instance().getKpi(from, to);
    m_lblRevenue->setText(fmtMoney(kpi.totalRevenue));
    m_lblCost->setText(fmtMoney(kpi.totalCost));
    m_lblProfit->setText(fmtMoney(kpi.grossProfit));
    m_lblMargin->setText(QString("%1%").arg(kpi.avgMargin, 0, 'f', 1));
    m_lblOwnUse->setText(fmtMoney(kpi.ownUseCost));
    m_lblTxCount->setText(QString::number(kpi.txCount));

    refreshTrend();
    refreshTopProducts();
    refreshCategory();
}

void DashboardTab::refreshTrend()
{
    QDate from = m_fromDate->date();
    QDate to   = m_toDate->date();

    auto data = DatabaseManager::instance().getDailySummary(from, to);

    QLineSeries* revSeries    = new QLineSeries;
    QLineSeries* profitSeries = new QLineSeries;
    revSeries->setName("Revenue");
    profitSeries->setName("Gross Profit");

    QPen revPen(QColor("#2196F3"));   revPen.setWidth(2);   revSeries->setPen(revPen);
    QPen profPen(QColor("#4CAF50"));  profPen.setWidth(2);  profitSeries->setPen(profPen);

    for (const auto& d : data) {
        qint64 ms = QDateTime(d.date, QTime(0,0)).toMSecsSinceEpoch();
        revSeries->append(ms,    d.revenue);
        profitSeries->append(ms, d.profit);
    }

    QChart* chart = new QChart;
    chart->addSeries(revSeries);
    chart->addSeries(profitSeries);
    chart->setTitle("");
    chart->legend()->setVisible(true);
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->setMargins(QMargins(0, 0, 0, 0));

    QDateTimeAxis* axisX = new QDateTimeAxis;
    axisX->setFormat("MM-dd");
    axisX->setTitleText("Date");
    chart->addAxis(axisX, Qt::AlignBottom);
    revSeries->attachAxis(axisX);
    profitSeries->attachAxis(axisX);

    QValueAxis* axisY = new QValueAxis;
    axisY->setLabelFormat("$%.0f");
    chart->addAxis(axisY, Qt::AlignLeft);
    revSeries->attachAxis(axisY);
    profitSeries->attachAxis(axisY);

    m_trendView->setChart(chart);
}

void DashboardTab::refreshTopProducts()
{
    QDate from = m_fromDate->date();
    QDate to   = m_toDate->date();

    auto data = DatabaseManager::instance().getProductSummary(from, to);
    int  cnt  = qMin(data.size(), 10);

    QHorizontalBarSeries* series = new QHorizontalBarSeries;
    QBarSet* revSet    = new QBarSet("Revenue");
    QBarSet* profitSet = new QBarSet("Profit");
    revSet->setColor(QColor("#2196F3"));
    profitSet->setColor(QColor("#4CAF50"));

    // QBarCategoryAxis indexes from bottom (0) to top.
    // To put the highest-revenue product at the top, iterate from lowest to highest
    // so revSet[0] (bottom) = lowest, revSet[last] (top) = highest, with matching labels.
    QStringList categories;
    for (int i = cnt - 1; i >= 0; --i) {
        const auto& p = data[i];
        *revSet    << p.revenue;
        *profitSet << p.profit;
        categories.append(p.name.length() > 20 ? p.name.left(18) + "…" : p.name);
    }

    series->append(revSet);
    series->append(profitSet);

    QChart* chart = new QChart;
    chart->addSeries(series);
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->legend()->setVisible(true);
    chart->setMargins(QMargins(0, 0, 0, 0));

    QBarCategoryAxis* axisY = new QBarCategoryAxis;
    axisY->append(categories);
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    QValueAxis* axisX = new QValueAxis;
    axisX->setLabelFormat("$%.0f");
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    m_topProductsView->setChart(chart);
}

void DashboardTab::refreshCategory()
{
    QDate from = m_fromDate->date();
    QDate to   = m_toDate->date();

    auto data = DatabaseManager::instance().getCategorySummary(from, to);

    QPieSeries* series = new QPieSeries;
    for (const auto& c : data) {
        if (c.revenue > 0)
            series->append(c.category, c.revenue);
    }
    series->setLabelsVisible(true);
    for (auto* slice : series->slices())
        slice->setLabel(QString("%1\n%2%")
            .arg(slice->label())
            .arg(slice->percentage() * 100, 0, 'f', 1));

    QChart* chart = new QChart;
    chart->addSeries(series);
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->legend()->setAlignment(Qt::AlignBottom);
    chart->setMargins(QMargins(0, 0, 0, 0));

    m_categoryView->setChart(chart);
}
