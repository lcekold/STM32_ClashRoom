#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName("ClashRoom");
    a.setApplicationDisplayName("智慧教室管理系统");

    MainWindow w;
    w.show();

    return a.exec();
}
