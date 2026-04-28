#include <QApplication>
#include <QFont>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    // Enable High-DPI support
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);

    QApplication app(argc, argv);
    app.setApplicationName("DS-CLR 舞蹈房助手");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("DS-CLR");

    // Set a clean system font
    QFont font = app.font();
    font.setFamily("PingFang SC");
    font.setPointSize(12);
    app.setFont(font);

    MainWindow w;
    w.show();

    return app.exec();
}
