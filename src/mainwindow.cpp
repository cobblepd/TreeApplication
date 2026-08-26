#include "mainwindow.h"
#include "database/database_manager.h"
#include "database/database_settings_dialog.h"
#include "database/tree_repository.h"
#include "model/tree_filter_proxy_model.h"
#include "model/tree_model.h"
#include "serialization/tree_serializer.h"
#include "ui_mainwindow.h"

#include <QAction>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>

#include <optional>
#include <utility>

QString MainWindow::displayValue(const std::optional<double> &value)
{
    return value ? QLocale().toString(*value, 'g', 10) : QStringLiteral("—");
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow),
      mDatabaseManager(std::make_unique<DatabaseManager>())
{
    ui->setupUi(this);

    auto root = TreeItem::createNode("Root");

    auto moscow = TreeItem::createNode("Москва");
    moscow->addChild(TreeItem::createLeaf("Объект A", 12.5));
    moscow->addChild(TreeItem::createLeaf("Объект B", 25.7));

    auto kazan = TreeItem::createNode("Казань");
    kazan->addChild(TreeItem::createLeaf("Объект C", 70.1));

    root->addChild(std::move(moscow));
    root->addChild(std::move(kazan));

    mTreeModel = new TreeModel(std::move(root), this);
    mFilterModel = new TreeFilterProxyModel(this);
    mFilterModel->setSourceModel(mTreeModel);

    ui->treeView->setModel(mFilterModel);
    ui->treeView->expandAll();
    ui->treeView->resizeColumnToContents(0);

    mStatisticsLabel = new QLabel(this);
    ui->statusbar->addPermanentWidget(mStatisticsLabel, 1);

    connect(ui->removeItemButton, &QPushButton::clicked, this, &MainWindow::slotRemoveItem);
    connect(ui->addLeafButton, &QPushButton::clicked, this, &MainWindow::slotAddLeaf);
    connect(ui->editLeafButton, &QPushButton::clicked, this, &MainWindow::slotEditLeaf);

    connect(ui->nameFilterLineEdit, &QLineEdit::textChanged, this, [this](const QString &text) {
        mFilterModel->setNameFilter(text);
        ui->treeView->expandAll();
    });
    connect(ui->valueFilterLineEdit, &QLineEdit::textChanged, this, [this](const QString &text) {
        mFilterModel->setValueFilter(text);
        ui->treeView->expandAll();
    });

    connect(ui->addNodeButton, &QPushButton::clicked, this, &MainWindow::slotAddNode);

    connect(ui->actionSaveTree, &QAction::triggered, this, &MainWindow::slotSaveTree);
    connect(ui->actionLoadTree, &QAction::triggered, this, &MainWindow::slotLoadTree);
    connect(
        ui->actionConfigureDatabase, &QAction::triggered, this, &MainWindow::slotConfigureDatabase);
    connect(ui->actionSaveTreeToDatabase,
            &QAction::triggered,
            this,
            &MainWindow::slotSaveTreeToDatabase);
    connect(ui->actionLoadTreeFromDatabase,
            &QAction::triggered,
            this,
            &MainWindow::slotLoadTreeFromDatabase);

    connect(mTreeModel, &QAbstractItemModel::rowsInserted, this, &MainWindow::updateStatusBar);
    connect(mTreeModel, &QAbstractItemModel::rowsRemoved, this, &MainWindow::updateStatusBar);
    connect(mTreeModel, &QAbstractItemModel::dataChanged, this, &MainWindow::updateStatusBar);
    connect(mTreeModel, &QAbstractItemModel::modelReset, this, &MainWindow::updateStatusBar);

    updateStatusBar();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::slotAddLeaf()
{
    const QModelIndex selectedIndex = currentSourceIndex();

    if (!selectedIndex.isValid())
    {
        return;
    }
    const QModelIndex parentIndex = selectedIndex.siblingAtColumn(0);

    bool nameAccepted = false;

    const QString name = QInputDialog::getText(
        this, tr("Добавление элемента"), tr("Название:"), QLineEdit::Normal, {}, &nameAccepted);

    if (!nameAccepted || name.trimmed().isEmpty())
    {
        return;
    }

    bool valueAccepted = false;

    const double value = QInputDialog::getDouble(this,
                                                 tr("Добавление элемента"),
                                                 tr("Значение:"),
                                                 0.0,
                                                 -1000000000.0,
                                                 1000000000.0,
                                                 6,
                                                 &valueAccepted);

    if (!valueAccepted)
    {
        return;
    }

    if (!mTreeModel->addLeaf(parentIndex, name.trimmed(), value))
    {
        QMessageBox::warning(this, tr("Добавление листа"), tr("Выберите узел дерева."));
    }
}

void MainWindow::slotRemoveItem()
{
    const QModelIndex selectedIndex = currentSourceIndex();

    if (!selectedIndex.isValid())
    {
        return;
    }

    mTreeModel->removeItem(selectedIndex);
}

void MainWindow::slotEditLeaf()
{
    const QModelIndex selectedIndex = currentSourceIndex();

    if (!selectedIndex.isValid())
    {
        return;
    }
    const QModelIndex parentIndex = selectedIndex.siblingAtColumn(0);

    bool nameAccepted = false;

    const QString currentName = mTreeModel->data(parentIndex, Qt::DisplayRole).toString();
    const double currentValue
        = mTreeModel->data(parentIndex.siblingAtColumn(1), Qt::DisplayRole).toDouble();

    const QString name = QInputDialog::getText(this,
                                               tr("Редактирование листа"),
                                               tr("Название:"),
                                               QLineEdit::Normal,
                                               currentName,
                                               &nameAccepted);

    if (!nameAccepted || name.trimmed().isEmpty())
    {
        return;
    }

    bool valueAccepted = false;

    const double value = QInputDialog::getDouble(this,
                                                 tr("Редактирование листа"),
                                                 tr("Значение:"),
                                                 currentValue,
                                                 -1000000000.0,
                                                 1000000000.0,
                                                 6,
                                                 &valueAccepted);

    if (!valueAccepted)
    {
        return;
    }

    if (!mTreeModel->editLeaf(parentIndex, name.trimmed(), value))
    {
        QMessageBox::warning(this, tr("Редактирование листа"), tr("Выберите лист дерева."));
    }
}

void MainWindow::slotAddNode()
{
    const QModelIndex selectedIndex = currentSourceIndex();

    bool nameAccepted = false;

    const QString name = QInputDialog::getText(
        this, tr("Добавление узла"), tr("Название:"), QLineEdit::Normal, {}, &nameAccepted);

    if (!nameAccepted || name.trimmed().isEmpty())
    {
        return;
    }

    QModelIndex parentIndex{};

    if (selectedIndex.isValid())
    {
        parentIndex = selectedIndex.siblingAtColumn(0);
    }

    if (!mTreeModel->addNode(parentIndex, name.trimmed()))
    {
        QMessageBox::warning(this, tr("Добавление узла"), tr("Выберите узел дерева."));
    }
}

void MainWindow::slotSaveTree()
{
    QString fileName = QFileDialog::getSaveFileName(
        this, tr("Сохранение дерева"), QStringLiteral("tree.json"), tr("JSON-файлы (*.json)"));
    if (fileName.isEmpty())
    {
        return;
    }
    if (QFileInfo(fileName).suffix().isEmpty())
    {
        fileName += QStringLiteral(".json");
    }

    const TreeItem *root = mTreeModel->getRootItem();
    if (!root)
    {
        QMessageBox::critical(this, tr("Ошибка сохранения"), tr("В модели отсутствует дерево."));
        return;
    }

    QString errorMessage;
    if (!TreeSerializer::saveToFile(*root, fileName, &errorMessage))
    {
        QMessageBox::critical(this, tr("Ошибка сохранения"), errorMessage);
        return;
    }
    ui->statusbar->showMessage(tr("Дерево сохранено в файл."), 3000);
}

void MainWindow::slotLoadTree()
{
    const QString fileName
        = QFileDialog::getOpenFileName(this, tr("Загрузка дерева"), {}, tr("JSON-файлы (*.json)"));
    if (fileName.isEmpty())
    {
        return;
    }

    QString errorMessage;
    auto root = TreeSerializer::loadFromFile(fileName, &errorMessage);
    if (!root)
    {
        QMessageBox::critical(this, tr("Ошибка загрузки"), errorMessage);
        return;
    }

    mTreeModel->replaceRoot(std::move(root));
    ui->treeView->expandAll();
    ui->treeView->resizeColumnToContents(0);
    ui->statusbar->showMessage(tr("Дерево загружено из файла."), 3000);
}

void MainWindow::updateStatusBar()
{
    const TreeStatistics statistics = mTreeModel->getStatistics();
    mStatisticsLabel->setText(tr("Узлы: %1 | Листы: %2 | Максимум: %3 | Минимум: %4")
                                  .arg(static_cast<qulonglong>(statistics.nodeCount))
                                  .arg(static_cast<qulonglong>(statistics.leafCount))
                                  .arg(displayValue(statistics.maximumValue))
                                  .arg(displayValue(statistics.minimumValue)));
}

QModelIndex MainWindow::currentSourceIndex() const
{
    return mFilterModel->mapToSource(ui->treeView->currentIndex());
}

void MainWindow::slotConfigureDatabase()
{
    configureDatabase();
}

void MainWindow::slotSaveTreeToDatabase()
{
    if (!ensureDatabaseConnection())
    {
        return;
    }

    const TreeItem *root = mTreeModel->getRootItem();
    if (!root)
    {
        QMessageBox::critical(this, tr("Ошибка сохранения"), tr("В модели отсутствует дерево."));
        return;
    }

    TreeRepository repository(mDatabaseManager->getDatabase());
    QString errorMessage;
    if (!repository.saveTree(*root, &errorMessage))
    {
        QMessageBox::critical(this, tr("Ошибка сохранения в БД"), errorMessage);
        return;
    }
    ui->statusbar->showMessage(tr("Дерево сохранено в базе данных."), 3000);
}

void MainWindow::slotLoadTreeFromDatabase()
{
    if (!ensureDatabaseConnection())
    {
        return;
    }

    TreeRepository repository(mDatabaseManager->getDatabase());
    QString errorMessage;
    auto root = repository.loadTree(&errorMessage);
    if (!root)
    {
        QMessageBox::critical(this, tr("Ошибка загрузки из БД"), errorMessage);
        return;
    }

    mTreeModel->replaceRoot(std::move(root));
    ui->treeView->expandAll();
    ui->treeView->resizeColumnToContents(0);
    ui->statusbar->showMessage(tr("Дерево загружено из базы данных."), 3000);
}

bool MainWindow::configureDatabase()
{
    DatabaseSettingsDialog dialog(mDatabaseManager->getSettings(), this);
    if (dialog.exec() != QDialog::Accepted)
    {
        return false;
    }

    QString errorMessage;
    if (!mDatabaseManager->open(dialog.getSettings(), &errorMessage))
    {
        QMessageBox::critical(this, tr("Ошибка подключения к БД"), errorMessage);
        return false;
    }

    TreeRepository repository(mDatabaseManager->getDatabase());
    if (!repository.ensureSchema(&errorMessage))
    {
        QMessageBox::critical(this, tr("Ошибка создания таблицы"), errorMessage);
        return false;
    }

    ui->statusbar->showMessage(tr("Соединение с базой данных установлено."), 3000);
    return true;
}

bool MainWindow::ensureDatabaseConnection()
{
    return mDatabaseManager->isOpen() || configureDatabase();
}
