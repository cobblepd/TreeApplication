#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QModelIndex>

#include <memory>
#include <optional>

class DatabaseManager;
class QLabel;
class TreeFilterProxyModel;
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
    void slotConfigureDatabase();
    void slotSaveTreeToDatabase();
    void slotLoadTreeFromDatabase();

    void updateStatusBar();
    QModelIndex currentSourceIndex() const;
    static QString displayValue(const std::optional<double> &value);
    bool configureDatabase();
    bool ensureDatabaseConnection();

    Ui::MainWindow *ui;
    TreeModel *mTreeModel = nullptr;
    TreeFilterProxyModel *mFilterModel = nullptr;
    QLabel *mStatisticsLabel = nullptr;
    std::unique_ptr<DatabaseManager> mDatabaseManager;
};
#endif // MAINWINDOW_H
