#ifndef TREE_MODEL_H
#define TREE_MODEL_H

#include "model/tree_item.h"

#include <QAbstractItemModel>

struct TreeStatistics
{
    std::size_t nodeCount = 0;
    std::size_t leafCount = 0;
    std::optional<double> maximumValue;
    std::optional<double> minimumValue;
};

class TreeModel : public QAbstractItemModel
{
public:
    static constexpr int numericValueRole = Qt::UserRole + 1;

    explicit TreeModel(std::unique_ptr<TreeItem> root, QObject *parent = nullptr);

    QModelIndex
    index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &index) const override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant
    headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    bool addLeaf(const QModelIndex &parentIndex, const QString &name, double value);
    bool addNode(const QModelIndex &parentIndex, const QString &name);
    bool editLeaf(const QModelIndex &itemIndex, const QString &name, double value);
    bool removeItem(const QModelIndex &itemIndex);

    TreeStatistics getStatistics() const;
    const TreeItem *getRootItem() const;
    bool replaceRoot(std::unique_ptr<TreeItem> root);

private:
    static void collectStatistics(const TreeItem &item, TreeStatistics &statistics);
    TreeItem *getItem(const QModelIndex &index) const;

    std::unique_ptr<TreeItem> mRoot;
};

#endif // TREE_MODEL_H
