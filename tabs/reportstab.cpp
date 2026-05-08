#include "reportstab.h"
#include "database/databasemanager.h"
#include "utils/format.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QPushButton>
#include <QHeaderView>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextStream>
#include <QFile>
#include <algorithm>
#include <QtCharts/QChart>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>
#include <QtCharts/QHorizontalBarSeries>

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
QT_CHARTS_USE_NAMESPACE
#endif

ReportsTab::ReportsTab(QWidget* parent) : QWidget(parent)
{
    setupUi();
    refresh();
}

void ReportsTab::setupUi()
{
    QVBoxLayout* main = new QVBoxLayout(this);
    main->setContentsMargins(12, 12, 12, 12);
    main->setSpacing(8);

    // Filter row 1
    QHBoxLayout* row1 = new QHBoxLayout;
    row1->setSpacing(8);
    row1->addWidget(new QLabel("From:"));
    m_fromDate = new QDateEdit(QDate(QDate::currentDate().year(), 1, 1));
    m_fromDate->setCalendarPopup(true);
    m_fromDate->setDisplayFormat("yyyy-MM-dd");
    row1->addWidget(m_fromDate);
    row1->addWidget(new QLabel("To:"));
    m_toDate = new QDateEdit(QDate::currentDate());
    m_toDate->setCalendarPopup(true);
    m_toDate->setDisplayFormat("yyyy-MM-dd");
    row1->addWidget(m_toDate);
    row1->addWidget(new QLabel("Group by:"));
    m_groupByCombo = new QComboBox;
    m_groupByCombo->addItems({"Product", "Category", "Source", "Type", "Daily"});
    row1->addWidget(m_groupByCombo);
    row1->addWidget(new QLabel("Category:"));
    m_categoryCombo = new QComboBox;
    m_categoryCombo->setMinimumWidth(120);
    row1->addWidget(m_categoryCombo);
    row1->addWidget(new QLabel("Source:"));
    m_sourceCombo = new QComboBox;
    m_sourceCombo->setMinimumWidth(120);
    row1->addWidget(m_sourceCombo);
    row1->addStretch();

    QPushButton* applyBtn  = new QPushButton("Apply");
    QPushButton* exportBtn = new QPushButton("Export CSV");
    connect(applyBtn,  &QPushButton::clicked, this, &ReportsTab::loadData);
    connect(exportBtn, &QPushButton::clicked, this, &ReportsTab::exportCsv);
    row1->addWidget(applyBtn);
    row1->addWidget(exportBtn);
    main->addLayout(row1);

    connect(m_fromDate,    &QDateEdit::dateChanged,         this, &ReportsTab::loadData);
    connect(m_toDate,      &QDateEdit::dateChanged,         this, &ReportsTab::loadData);
    connect(m_groupByCombo,&QComboBox::currentIndexChanged, this, &ReportsTab::onGroupByChanged);
    connect(m_categoryCombo,&QComboBox::currentIndexChanged,this, &ReportsTab::loadData);
    connect(m_sourceCombo, &QComboBox::currentIndexChanged, this, &ReportsTab::loadData);

    // Summary line
    m_summaryLabel = new QLabel;
    m_summaryLabel->setStyleSheet("font-weight:bold; padding:4px;");
    main->addWidget(m_summaryLabel);

    // Splitter: table | chart
    QSplitter* splitter = new QSplitter(Qt::Horizontal);
    splitter->setChildrenCollapsible(false);

    m_table = new QTableWidget;
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setSortingEnabled(true);
    m_table->verticalHeader()->setVisible(false);
    splitter->addWidget(m_table);

    m_chartView = new QChartView;
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setMinimumWidth(320);
    splitter->addWidget(m_chartView);

    splitter->setSizes({600, 400});
    main->addWidget(splitter, 1);
}

void ReportsTab::refresh()
{
    auto& db = DatabaseManager::instance();
    QString prevCat = m_categoryCombo->currentText();
    QString prevSrc = m_sourceCombo->currentText();

    m_categoryCombo->blockSignals(true);
    m_sourceCombo->blockSignals(true);

    m_categoryCombo->clear();
    m_categoryCombo->addItem("All");
    m_categoryCombo->addItems(db.getCategories());
    int ci = m_categoryCombo->findText(prevCat);
    m_categoryCombo->setCurrentIndex(ci >= 0 ? ci : 0);

    m_sourceCombo->clear();
    m_sourceCombo->addItem("All");
    m_sourceCombo->addItems(db.getSources());
    int si = m_sourceCombo->findText(prevSrc);
    m_sourceCombo->setCurrentIndex(si >= 0 ? si : 0);

    m_categoryCombo->blockSignals(false);
    m_sourceCombo->blockSignals(false);

    loadData();
}

void ReportsTab::onGroupByChanged()
{
    // Hide category/source filters for Daily view (not meaningful)
    loadData();
}

void ReportsTab::loadData()
{
    QDate  from     = m_fromDate->date();
    QDate  to       = m_toDate->date();
    QString groupBy = m_groupByCombo->currentText();
    QString cat     = m_categoryCombo->currentIndex() == 0 ? QString() : m_categoryCombo->currentText();
    QString src     = m_sourceCombo->currentIndex()    == 0 ? QString() : m_sourceCombo->currentText();

    auto& db = DatabaseManager::instance();

    if (groupBy == "Product") {
        auto data = db.getProductSummary(from, to, cat, src);
        static const QStringList hdrs =
            {"Product", "Category", "Source", "Revenue", "Qty Sold", "Gross Profit", "Margin%", "Purchases", "Own Use Cost"};
        m_table->setColumnCount(hdrs.size());
        m_table->setHorizontalHeaderLabels(hdrs);
        m_table->setRowCount(data.size());
        m_table->setSortingEnabled(false);

        QStringList labels;
        QList<double> revenues, profits;
        double totRev = 0, totProfit = 0, totQty = 0;

        int row = 0;
        for (const auto& s : data) {
            double margin = s.revenue > 0 ? s.profit / s.revenue * 100 : 0;
            m_table->setItem(row, 0, new QTableWidgetItem(s.name));
            m_table->setItem(row, 1, new QTableWidgetItem(s.category));
            m_table->setItem(row, 2, new QTableWidgetItem(s.source));

            auto mitem = [&](int col, double v, const QString& fmt = "$%1") {
                QString display;
                if      (fmt == "$%1") display = fmtMoney(v);
                else if (fmt == "%1%") display = fmtNum(v) + "%";
                else                   display = fmtNum(v);
                QTableWidgetItem* it = new QTableWidgetItem(display);
                it->setData(Qt::UserRole, v);
                it->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
                m_table->setItem(row, col, it);
            };
            mitem(3, s.revenue);
            mitem(4, s.qtySold,   "%1");
            mitem(5, s.profit);
            mitem(6, margin,      "%1%");
            mitem(7, s.purchases);
            mitem(8, s.ownUseCost);

            if (s.profit < 0) {
                for (int c = 0; c < hdrs.size(); ++c)
                    if (m_table->item(row, c))
                        m_table->item(row, c)->setForeground(QColor("#c0392b"));
            }

            labels << (s.name.length() > 18 ? s.name.left(16)+"…" : s.name);
            revenues << s.revenue;
            profits  << s.profit;
            totRev += s.revenue; totProfit += s.profit; totQty += s.qtySold;
            ++row;
        }
        m_table->setSortingEnabled(true);
        m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        m_summaryLabel->setText(
            QString("Total Revenue: %1  |  Total Profit: %2  |  Total Qty Sold: %3")
                .arg(fmtMoney(totRev)).arg(fmtMoney(totProfit)).arg(fmtNum(totQty)));
        updateChart(labels, revenues, profits);

    } else if (groupBy == "Category") {
        auto data = db.getCategorySummary(from, to);
        static const QStringList hdrs = {"Category", "Revenue", "Purchases", "Gross Profit", "Margin%", "Own Use Cost"};
        m_table->setColumnCount(hdrs.size());
        m_table->setHorizontalHeaderLabels(hdrs);
        m_table->setRowCount(data.size());
        m_table->setSortingEnabled(false);

        QStringList labels; QList<double> revenues, profits;
        double totRev = 0, totProfit = 0;
        int row = 0;
        for (const auto& s : data) {
            double margin = s.revenue > 0 ? s.profit / s.revenue * 100 : 0;
            m_table->setItem(row, 0, new QTableWidgetItem(s.category));
            auto mitem = [&](int col, double v, const QString& fmt = "$%1") {
                QString display;
                if      (fmt == "$%1") display = fmtMoney(v);
                else if (fmt == "%1%") display = fmtNum(v) + "%";
                else                   display = fmtNum(v);
                QTableWidgetItem* it = new QTableWidgetItem(display);
                it->setData(Qt::UserRole, v);
                it->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
                m_table->setItem(row, col, it);
            };
            mitem(1, s.revenue); mitem(2, s.purchases); mitem(3, s.profit);
            mitem(4, margin, "%1%"); mitem(5, s.ownUseCost);
            labels << s.category; revenues << s.revenue; profits << s.profit;
            totRev += s.revenue; totProfit += s.profit;
            ++row;
        }
        m_table->setSortingEnabled(true);
        m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        m_summaryLabel->setText(QString("Total Revenue: %1  |  Total Profit: %2")
            .arg(fmtMoney(totRev)).arg(fmtMoney(totProfit)));
        updateChart(labels, revenues, profits);

    } else if (groupBy == "Source") {
        auto data = db.getSourceSummary(from, to);
        static const QStringList hdrs = {"Source / Supplier", "Revenue", "Purchases", "Gross Profit", "Margin%", "Own Use Cost"};
        m_table->setColumnCount(hdrs.size());
        m_table->setHorizontalHeaderLabels(hdrs);
        m_table->setRowCount(data.size());
        m_table->setSortingEnabled(false);

        QStringList labels; QList<double> revenues, profits;
        double totRev = 0, totProfit = 0;
        int row = 0;
        for (const auto& s : data) {
            double margin = s.revenue > 0 ? s.profit / s.revenue * 100 : 0;
            m_table->setItem(row, 0, new QTableWidgetItem(s.source));
            auto mitem = [&](int col, double v, const QString& fmt = "$%1") {
                QString display;
                if      (fmt == "$%1") display = fmtMoney(v);
                else if (fmt == "%1%") display = fmtNum(v) + "%";
                else                   display = fmtNum(v);
                QTableWidgetItem* it = new QTableWidgetItem(display);
                it->setData(Qt::UserRole, v);
                it->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
                m_table->setItem(row, col, it);
            };
            mitem(1, s.revenue); mitem(2, s.purchases); mitem(3, s.profit);
            mitem(4, margin, "%1%"); mitem(5, s.ownUseCost);
            labels << s.source; revenues << s.revenue; profits << s.profit;
            totRev += s.revenue; totProfit += s.profit;
            ++row;
        }
        m_table->setSortingEnabled(true);
        m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        m_summaryLabel->setText(QString("Total Revenue: %1  |  Total Profit: %2")
            .arg(fmtMoney(totRev)).arg(fmtMoney(totProfit)));
        updateChart(labels, revenues, profits);

    } else if (groupBy == "Type") {
        auto data = db.getTypeSummary(from, to, cat, src);
        static const QStringList hdrs = {"Transaction Type", "# Transactions", "Total Quantity", "Total Amount", "Avg Unit Price"};
        m_table->setColumnCount(hdrs.size());
        m_table->setHorizontalHeaderLabels(hdrs);
        m_table->setRowCount(data.size());
        m_table->setSortingEnabled(false);

        QStringList labels; QList<double> amounts, zeros;
        int    totalTx = 0;
        double totalAmount = 0;

        int row = 0;
        for (const auto& s : data) {
            QTableWidgetItem* typeItem = new QTableWidgetItem(s.type.toUpper());
            QColor c;
            if      (s.type == "sell")        c = QColor("#27ae60");
            else if (s.type == "own-use")     c = QColor("#8e44ad");
            else if (s.type == "special-buy") c = QColor("#e67e22");
            else                              c = QColor("#e74c3c");
            typeItem->setForeground(c);
            m_table->setItem(row, 0, typeItem);

            auto numItem = [&](int col, double v, const QString& fmt) {
                QString display = (fmt == "$%1") ? fmtMoney(v) : fmtNum(v);
                QTableWidgetItem* it = new QTableWidgetItem(display);
                it->setData(Qt::UserRole, v);
                it->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
                m_table->setItem(row, col, it);
            };
            QTableWidgetItem* cntItem = new QTableWidgetItem(QString::number(s.txCount));
            cntItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            m_table->setItem(row, 1, cntItem);
            numItem(2, s.totalQty,    "%1");
            numItem(3, s.totalAmount, "$%1");
            numItem(4, s.avgPrice,    "$%1");

            labels  << s.type;
            amounts << s.totalAmount;
            zeros   << 0.0;
            totalTx     += s.txCount;
            totalAmount += s.totalAmount;
            ++row;
        }
        m_table->setSortingEnabled(true);
        m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        m_summaryLabel->setText(
            QString("Total Transactions: %1  |  Total Amount: %2")
                .arg(totalTx).arg(fmtMoney(totalAmount)));
        updateChart(labels, amounts, zeros);

    } else {  // Daily
        auto data = db.getDailySummary(from, to);
        static const QStringList hdrs = {"Date", "Revenue", "Purchases", "Gross Profit"};
        m_table->setColumnCount(hdrs.size());
        m_table->setHorizontalHeaderLabels(hdrs);
        m_table->setRowCount(data.size());
        m_table->setSortingEnabled(false);

        QStringList labels; QList<double> revenues, profits;
        double totRev = 0, totProfit = 0;
        int row = 0;
        for (const auto& d : data) {
            m_table->setItem(row, 0, new QTableWidgetItem(d.date.toString("yyyy-MM-dd")));
            auto mitem = [&](int col, double v) {
                QTableWidgetItem* it = new QTableWidgetItem(fmtMoney(v));
                it->setData(Qt::UserRole, v);
                it->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
                m_table->setItem(row, col, it);
            };
            mitem(1, d.revenue); mitem(2, d.purchases); mitem(3, d.profit);
            labels << d.date.toString("MM-dd");
            revenues << d.revenue; profits << d.profit;
            totRev += d.revenue; totProfit += d.profit;
            ++row;
        }
        m_table->setSortingEnabled(true);
        m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        m_summaryLabel->setText(QString("Total Revenue: %1  |  Total Profit: %2  |  %3 days")
            .arg(fmtMoney(totRev)).arg(fmtMoney(totProfit)).arg(data.size()));
        updateChart(labels, revenues, profits);
    }

    m_table->resizeColumnsToContents();
    if (m_table->columnCount() > 0)
        m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
}

void ReportsTab::updateChart(const QStringList& labels,
                              const QList<double>& revenue,
                              const QList<double>& profit)
{
    int cnt = std::min({(int)labels.size(), (int)revenue.size(), (int)profit.size(), 20});

    QBarSet* revSet    = new QBarSet("Revenue");
    QBarSet* profitSet = new QBarSet("Profit");
    revSet->setColor(QColor("#2196F3"));
    profitSet->setColor(QColor("#4CAF50"));

    // Input is sorted DESC (highest first). QBarCategoryAxis index 0 is the BOTTOM
    // of the chart, so iterate in reverse: lowest values land at the bottom and the
    // highest end up at the top, with bar values aligned to their correct labels.
    QStringList shownLabels;
    for (int i = cnt - 1; i >= 0; --i) {
        *revSet    << revenue[i];
        *profitSet << profit[i];
        shownLabels << labels[i];
    }

    QHorizontalBarSeries* series = new QHorizontalBarSeries;
    series->append(revSet);
    series->append(profitSet);

    QChart* chart = new QChart;
    chart->addSeries(series);
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->legend()->setAlignment(Qt::AlignBottom);
    chart->setMargins(QMargins(0, 0, 0, 0));

    QBarCategoryAxis* axisY = new QBarCategoryAxis;
    axisY->append(shownLabels);
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    QValueAxis* axisX = new QValueAxis;
    axisX->setLabelFormat("$%.0f");
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    m_chartView->setChart(chart);
}

void ReportsTab::exportCsv()
{
    QString path = QFileDialog::getSaveFileName(this, "Export CSV", {}, "CSV files (*.csv)");
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Export Error", "Cannot write to file: " + path);
        return;
    }

    QTextStream out(&file);

    // Headers
    QStringList headers;
    for (int c = 0; c < m_table->columnCount(); ++c)
        headers << m_table->horizontalHeaderItem(c)->text();
    out << headers.join(",") << "\n";

    // Rows
    for (int r = 0; r < m_table->rowCount(); ++r) {
        QStringList row;
        for (int c = 0; c < m_table->columnCount(); ++c) {
            QTableWidgetItem* item = m_table->item(r, c);
            QString val = item ? item->text() : "";
            if (val.contains(',') || val.contains('"'))
                val = "\"" + val.replace("\"", "\"\"") + "\"";
            row << val;
        }
        out << row.join(",") << "\n";
    }

    QMessageBox::information(this, "Export Complete",
        QString("Exported %1 rows to:\n%2").arg(m_table->rowCount()).arg(path));
}
