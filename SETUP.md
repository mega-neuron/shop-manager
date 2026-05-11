# Shop Manager — Build & Setup Guide

## Requirements

| Tool | Version | Notes |
|------|---------|-------|
| Qt   | 5.15 or 6.x | Must include **Qt Charts** and **Qt SQL** modules |
| CMake | 3.16+ | Bundled with Qt installer |
| Compiler | MSVC 2019/2022 **or** MinGW 11+ | Must match your Qt installation |

---

## Step 1 — Install Qt (if not already installed)

1. Download Qt from **https://www.qt.io/download-qt-installer**
2. In the installer, select your Qt version (e.g. Qt 6.7) and ensure these are checked:
   - `Qt Charts`
   - `Qt SQL` (usually bundled)
   - Your compiler kit (MSVC 2022 64-bit **or** MinGW 64-bit)

---

## Step 2 — Build with Qt Creator (easiest)

1. Open **Qt Creator**
2. `File → Open File or Project` → select `CMakeLists.txt` in this folder
3. Select your Kit (e.g. Desktop Qt 6.7 MSVC2022 64bit)
4. Click **Configure Project**
5. Press **Ctrl+B** to build
6. Press **Ctrl+R** to run

---

## Step 3 — Build from command line (alternative)

Open the **Qt command prompt** (or Developer PowerShell with Qt in PATH):

```bat
cd d:\Work\others\financial-report
mkdir build
cd build
cmake .. -DCMAKE_PREFIX_PATH="C:/Qt/6.7.0/msvc2022_64"
cmake --build . --config Release
```

Replace `C:/Qt/6.7.0/msvc2022_64` with your actual Qt installation path.

---

## Enabling Excel (.xlsx) Import (optional)

By default only **CSV** import is available. To enable native `.xlsx` support:

### 1. Download QXlsx

```bat
git clone https://github.com/QtExcel/QXlsx.git third_party/QXlsx
```

Or download as ZIP from https://github.com/QtExcel/QXlsx and extract to `third_party/QXlsx/`.

### 2. Build with QXlsx enabled

```bat
cmake .. -DCMAKE_PREFIX_PATH="C:/Qt/6.7.0/msvc2022_64" -DUSE_QXLSX=ON
cmake --build . --config Release
```

---

## CSV Import Format

Create a `.csv` file with this column order (first row is the header, which is auto-skipped):

```
date,product,type,quantity,unit_price,notes
2024-01-15,Widget A,sell,10,25.00,Customer order
2024-01-16,Widget A,buy,50,12.50,Restocked from supplier
```

| Column | Format | Example |
|--------|--------|---------|
| date | `yyyy-MM-dd` or `dd/MM/yyyy` or `MM/dd/yyyy` | `2024-01-15` |
| product | Must match a product name exactly (case-insensitive) | `Widget A` |
| type | `sell` or `buy` (or `s` / `b`) | `sell` |
| quantity | Number | `10` |
| unit_price | Number ($ sign optional) | `25.00` |
| notes | Optional text | `Customer order` |

**Tip:** Add all your products first in the Products tab, then import your transactions.

---

## Folder Structure

After building and running `cmake --build . --target deploy`, the layout is:

```
ShopManager/
├── ShopManager.exe          ← the user double-clicks this
├── data/
│   └── shopmanager.db       ← your data, easy to back up
└── dll/                     ← all Qt DLLs hidden in here
    ├── ShopManager-app.exe  ← real Qt app, launcher spawns this
    ├── Qt6Core.dll
    ├── Qt6Widgets.dll
    ├── platforms/
    └── sqldrivers/
```

`ShopManager.exe` is a tiny launcher (~10 KB, no Qt dependency) that immediately launches `dll/ShopManager-app.exe`. The user sees only one icon at the top level and one clean folder for backup data.

This makes the app **fully portable** — copy the entire `ShopManager/` folder to a USB stick or any other Windows PC. No installation required.

The database is a standard SQLite file — you can open it with [DB Browser for SQLite](https://sqlitebrowser.org/) for direct inspection, or just copy `data/shopmanager.db` to back it up.

### Migrating from older versions

If you used an older build that stored the database under `C:\Users\<you>\AppData\Roaming\ShopManager\ShopManager\`, simply move that `shopmanager.db` file into a new `data/` folder next to `ShopManager.exe`.

---

## Project Structure

```
financial-report/
├── CMakeLists.txt          ← build config
├── main.cpp
├── mainwindow.h/cpp        ← main window with tab bar
├── models/
│   ├── product.h           ← Product struct
│   └── transaction.h       ← Transaction struct
├── database/
│   └── databasemanager.h/cpp  ← SQLite layer (all queries)
├── tabs/
│   ├── dashboardtab        ← KPIs + charts
│   ├── productstab         ← Product CRUD
│   ├── transactionstab     ← Buy/sell entries + import
│   ├── inventorytab        ← Stock levels
│   └── reportstab          ← Reports with filters + CSV export
├── dialogs/
│   ├── addproductdialog    ← Add/edit product form
│   └── addtransactiondialog← Add transaction form
└── excel/
    └── excelimporter       ← CSV + optional XLSX import
```
