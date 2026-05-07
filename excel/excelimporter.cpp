#include "excelimporter.h"
#include "database/databasemanager.h"
#include <QFile>
#include <QTextStream>
#include <QFileInfo>
#include <QDebug>

#ifdef USE_QXLSX
#include <xlsxdocument.h>
#endif

// ─── Public ──────────────────────────────────────────────────────────────────

ImportResult ExcelImporter::import(const QString& filePath)
{
    QString ext = QFileInfo(filePath).suffix().toLower();

#ifdef USE_QXLSX
    if (ext == "xlsx" || ext == "xls")
        return importXlsx(filePath);
#else
    if (ext == "xlsx" || ext == "xls") {
        ImportResult r;
        r.error = "Excel (.xlsx) support is not built in.\n\n"
                  "Please save your file as CSV (.csv) and import again,\n"
                  "or rebuild with USE_QXLSX=ON (see SETUP.md).";
        return r;
    }
#endif

    return importCsv(filePath);
}

QString ExcelImporter::csvTemplate()
{
    return "date,product,type,quantity,unit_price,notes\n"
           "2024-01-15,Product Name,sell,10,25.00,optional note\n"
           "2024-01-15,Product Name,buy,50,12.50,\n";
}

// ─── CSV ─────────────────────────────────────────────────────────────────────

static QStringList parseCsvRow(const QString& line)
{
    QStringList fields;
    QString field;
    bool inQuotes = false;

    for (int i = 0; i < line.size(); ++i) {
        QChar c = line[i];
        if (c == '"') {
            if (inQuotes && i + 1 < line.size() && line[i+1] == '"') {
                field += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == ',' && !inQuotes) {
            fields << field.trimmed();
            field.clear();
        } else {
            field += c;
        }
    }
    fields << field.trimmed();
    return fields;
}

ImportResult ExcelImporter::importCsv(const QString& filePath)
{
    ImportResult result;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        result.error = "Cannot open file: " + filePath;
        return result;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);

    int lineNo = 0;
    bool headerSkipped = false;

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        ++lineNo;
        if (line.isEmpty()) continue;

        // Skip header row
        if (!headerSkipped) {
            headerSkipped = true;
            QString lower = line.toLower();
            if (lower.startsWith("date") || lower.startsWith("#"))
                continue;
        }

        QStringList cols = parseCsvRow(line);
        if (cols.size() < 5) { ++result.skipped; continue; }

        bool ok = false;
        QString errMsg;
        Transaction t = parseRow(cols, ok, errMsg);
        if (ok)
            result.transactions.append(t);
        else {
            qWarning() << "Line" << lineNo << "skipped:" << errMsg;
            ++result.skipped;
        }
    }

    return result;
}

// ─── XLSX (optional) ─────────────────────────────────────────────────────────

#ifdef USE_QXLSX
ImportResult ExcelImporter::importXlsx(const QString& filePath)
{
    ImportResult result;
    QXlsx::Document doc(filePath);

    if (!doc.isLoadPackage()) {
        result.error = "Failed to open Excel file: " + filePath;
        return result;
    }

    int rows = doc.dimension().lastRow();
    bool headerSkipped = false;

    for (int r = 1; r <= rows; ++r) {
        QStringList cols;
        for (int c = 1; c <= 6; ++c) {
            QXlsx::Cell* cell = doc.cellAt(r, c);
            cols << (cell ? cell->value().toString().trimmed() : "");
        }

        if (cols.join("").isEmpty()) continue;

        if (!headerSkipped) {
            headerSkipped = true;
            if (cols[0].toLower() == "date") continue;
        }

        if (cols.size() < 5) { ++result.skipped; continue; }

        bool ok = false;
        QString errMsg;
        Transaction t = parseRow(cols, ok, errMsg);
        if (ok)
            result.transactions.append(t);
        else {
            qWarning() << "Row" << r << "skipped:" << errMsg;
            ++result.skipped;
        }
    }

    return result;
}
#endif

// ─── Row parser ───────────────────────────────────────────────────────────────

Transaction ExcelImporter::parseRow(const QStringList& cols, bool& ok, QString& errorMsg)
{
    ok = false;
    Transaction t;

    // Date
    bool dateOk = false;
    t.date = parseDate(cols[0], dateOk);
    if (!dateOk) { errorMsg = "Invalid date: " + cols[0]; return t; }

    // Product (must exist in DB)
    QString productName = cols[1].trimmed();
    if (productName.isEmpty()) { errorMsg = "Empty product name"; return t; }

    auto products = DatabaseManager::instance().getProducts(productName);
    int pid = -1;
    for (const auto& p : products)
        if (p.name.compare(productName, Qt::CaseInsensitive) == 0) { pid = p.id; break; }

    if (pid < 0) { errorMsg = "Product not found: " + productName; return t; }
    t.productId   = pid;
    t.productName = productName;

    // Type
    QString typeStr = cols[2].toLower().trimmed();
    if (typeStr == "sell" || typeStr == "s" || typeStr == "sale")
        t.type = "sell";
    else if (typeStr == "special-sell" || typeStr == "special_sell" || typeStr == "ss")
        t.type = "special-sell";
    else if (typeStr == "usage" || typeStr == "use" || typeStr == "u")
        t.type = "usage";
    else if (typeStr == "buy" || typeStr == "b" || typeStr == "purchase" || typeStr == "in")
        t.type = "buy";
    else { errorMsg = "Unknown type: " + cols[2]; return t; }

    // Quantity
    bool qOk = false;
    t.quantity = cols[3].toDouble(&qOk);
    if (!qOk || t.quantity <= 0) { errorMsg = "Invalid quantity: " + cols[3]; return t; }

    // Price
    QString priceStr = cols[4];
    priceStr.remove('$').remove(',');
    bool pOk = false;
    t.price = priceStr.toDouble(&pOk);
    if (!pOk || t.price < 0) { errorMsg = "Invalid price: " + cols[4]; return t; }

    t.total = t.quantity * t.price;
    t.notes = cols.size() > 5 ? cols[5] : "";

    ok = true;
    return t;
}

QDate ExcelImporter::parseDate(const QString& s, bool& ok)
{
    ok = false;
    if (s.isEmpty()) return {};

    // Try common formats
    static const QStringList formats = {
        "yyyy-MM-dd", "yyyy/MM/dd",
        "dd/MM/yyyy", "MM/dd/yyyy",
        "dd-MM-yyyy", "MM-dd-yyyy",
        "d/M/yyyy",   "M/d/yyyy"
    };

    for (const auto& fmt : formats) {
        QDate d = QDate::fromString(s, fmt);
        if (d.isValid()) { ok = true; return d; }
    }

    // Excel stores dates as integers (days since 1900-01-01)
    bool numOk = false;
    int serial = s.toInt(&numOk);
    if (numOk && serial > 0) {
        QDate d = QDate(1899, 12, 30).addDays(serial);
        if (d.isValid()) { ok = true; return d; }
    }

    return {};
}
