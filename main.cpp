#include <QApplication>
#include <QStyleFactory>
#include <QIcon>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Shop Manager");
    app.setOrganizationName("ShopManager");
    app.setApplicationVersion("1.0");
    app.setStyle(QStyleFactory::create("Fusion"));
    app.setWindowIcon(QIcon(":/icon.ico"));

    MainWindow w;
    w.show();
    return app.exec();
}
