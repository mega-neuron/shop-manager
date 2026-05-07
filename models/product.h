#pragma once
#include <QString>

struct Product {
    int     id        = 0;
    QString name;
    QString category;
    QString source;       // supplier / vendor
    double  unitCost  = 0.0;
    double  sellPrice = 0.0;
    QString sku;
    QString createdAt;
};
