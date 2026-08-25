#include "mainwindow.h"
#include "model/tree_item.h"
#include <QApplication>
#include <QDebug>

int main(int argc, char *argv[])
{
    const QApplication application(argc, argv);

    auto group = TreeItem::createNode("Каталог");
    auto leaf = TreeItem::createLeaf("Фрукт", 2.5);

    group->addChild(leaf);

    const TreeItem *addedLeaf = group->getChild(0);

    if (addedLeaf)
    {
        qDebug() << addedLeaf->getName() << addedLeaf->getValue()
                 << addedLeaf->getParent()->getName();
    }

    MainWindow mainWindow;
    mainWindow.show();

    return QApplication::exec();
}
