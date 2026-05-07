#pragma once
#include <QString>
#include <QList>
#include "models/transaction.h"

struct ImportResult {
    QList<Transaction> transactions;
    QString error;
    int skipped = 0;
};

class ExcelImporter
{
public:
    // Detects format by file extension.
    // Supported: .csv (always), .xlsx/.xls (requires USE_QXLSX build flag)
    ImportResult import(const QString& filePath);

    // Returns a CSV template string the user can save and fill in
    static QString csvTemplate();

private:
    ImportResult importCsv(const QString& filePath);

#ifdef USE_QXLSX
    ImportResult importXlsx(const QString& filePath);
#endif

    // Parse a row of values into a Transaction.
    // Expected columns (0-based):
    //   0: date (yyyy-MM-dd or dd/MM/yyyy or MM/dd/yyyy)
    //   1: product name (must exist in DB)
    //   2: type  (buy / sell / b / s)
    //   3: quantity
    //   4: unit price
    //   5: notes (optional)
    Transaction parseRow(const QStringList& cols, bool& ok, QString& errorMsg);

    QDate parseDate(const QString& s, bool& ok);
};
