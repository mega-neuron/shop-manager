#pragma once
#include <QString>
#include <QDate>

struct Transaction {
    int     id          = 0;
    QDate   date;
    int     productId   = 0;
    QString productName;
    QString category;
    QString source;
    QString type;         // "buy" | "sell"
    double  quantity      = 0.0;
    double  price         = 0.0;   // unit price at time of transaction
    double  total         = 0.0;   // quantity * price
    double  currencyRate  = 0.0;   // optional note, 0 = not set, no impact on calculations
    QString notes;
    QString createdAt;
};
