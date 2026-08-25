#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    const QApplication application(argc, argv);

    MainWindow mainWindow;
    mainWindow.show();

    return QApplication::exec();
}
