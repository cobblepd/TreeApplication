#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QLabel;
class TreeModel;

QT_BEGIN_NAMESPACE
namespace Ui
{
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void slotAddLeaf();
    void slotRemoveItem();
    void slotEditLeaf();
    void slotAddNode();
    void slotSaveTree();
    void slotLoadTree();

    void updateStatusBar();

    Ui::MainWindow *ui;
    TreeModel *mTreeModel = nullptr;
    QLabel *mStatisticsLabel = nullptr;
};
#endif // MAINWINDOW_H
