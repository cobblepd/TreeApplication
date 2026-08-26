#include "tree_model.h"

#include <utility>

void TreeModel::collectStatistics(const TreeItem &item, TreeStatistics &statistics)
{
    if (item.isNode())
    {
        ++statistics.nodeCount;
    }
    else
    {
        ++statistics.leafCount;
        const double value = item.getValue().value_or(0.0);
        if (!statistics.maximumValue || value > *statistics.maximumValue)
        {
            statistics.maximumValue = value;
        }
        if (!statistics.minimumValue || value < *statistics.minimumValue)
        {
            statistics.minimumValue = value;
        }
    }

    for (std::size_t index = 0; index < item.getChildCount(); ++index)
    {
        const TreeItem *child = item.getChild(index);
        if (child)
        {
            collectStatistics(*child, statistics);
        }
    }
}

TreeModel::TreeModel(std::unique_ptr<TreeItem> root, QObject *parent)
    : QAbstractItemModel(parent), mRoot(std::move(root))
{
}

QModelIndex TreeModel::index(int row, int column, const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent))
    {
        return {};
    }

    const TreeItem *parentItem = getItem(parent);

    if (!parentItem)
    {
        return {};
    }

    const TreeItem *childItem = parentItem->getChild(static_cast<std::size_t>(row));

    if (!childItem)
    {
        return {};
    }

    return createIndex(row, column, childItem);
}

QModelIndex TreeModel::parent(const QModelIndex &index) const
{
    if (!index.isValid())
    {
        return {};
    }

    const TreeItem *childItem = getItem(index);

    if (!childItem)
    {
        return {};
    }

    const TreeItem *parentItem = childItem->getParent();

    if (!parentItem || parentItem == mRoot.get())
    {
        return {};
    }

    const int row = parentItem->getRow();

    if (row < 0)
    {
        return {};
    }

    return createIndex(row, 0, parentItem);
}

int TreeModel::rowCount(const QModelIndex &parent) const
{
    if (parent.column() > 0)
    {
        return 0;
    }

    const TreeItem *parentItem = getItem(parent);

    if (!parentItem)
    {
        return 0;
    }

    return static_cast<int>(parentItem->getChildCount());
}

int TreeModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);

    return 2;
}

QVariant TreeModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
    {
        return {};
    }

    const TreeItem *item = getItem(index);

    if (!item)
    {
        return {};
    }

    if (role == numericValueRole)
    {
        const std::optional<double> value = item->getValue();
        return value.has_value() ? QVariant(*value) : QVariant{};
    }

    if (role != Qt::DisplayRole)
    {
        return {};
    }

    switch (index.column())
    {
    case 0: return item->getName();

    case 1:
    {
        const std::optional<double> value = item->getValue();

        if (!value.has_value())
        {
            return {};
        }

        return value.value();
    }

    default: return {};
    }
}

QVariant TreeModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
    {
        return {};
    }

    switch (section)
    {
    case 0: return QStringLiteral("Название");

    case 1: return QStringLiteral("Значение");

    default: return {};
    }
}

bool TreeModel::addLeaf(const QModelIndex &parentIndex, const QString &name, double value)
{
    TreeItem *parentItem = getItem(parentIndex);

    if (!parentItem || !parentItem->isNode())
    {
        return false;
    }
    const int row = static_cast<int>(parentItem->getChildCount());
    auto node = TreeItem::createLeaf(name, value);
    beginInsertRows(parentIndex, row, row);

    const bool childWasAdded = parentItem->addChild(std::move(node));

    endInsertRows();
    return childWasAdded;
}

bool TreeModel::editLeaf(const QModelIndex &itemIndex, const QString &name, double value)
{
    if (!itemIndex.isValid())
    {
        return false;
    }

    TreeItem *item = getItem(itemIndex);

    if (!item || !item->isLeaf())
    {
        return false;
    }

    item->setName(name);

    if (!item->setValue(value))
    {
        return false;
    }

    const QModelIndex nameIndex = itemIndex.siblingAtColumn(0);

    const QModelIndex valueIndex = itemIndex.siblingAtColumn(1);

    emit dataChanged(nameIndex, valueIndex, {Qt::DisplayRole});

    return true;
}

bool TreeModel::removeItem(const QModelIndex &itemIndex)
{
    if (!itemIndex.isValid())
    {
        return false;
    }
    const TreeItem *item = getItem(itemIndex);
    if (!item)
    {
        return false;
    }
    TreeItem *parentItem = item->getParent();
    if (!parentItem)
    {
        return false;
    }
    const int row = item->getRow();
    if (row < 0)
    {
        return false;
    }
    const QModelIndex parentIndex = parent(itemIndex);
    beginRemoveRows(parentIndex, row, row);

    const bool childWasRemoved = parentItem->removeChild(static_cast<std::size_t>(row));

    endRemoveRows();
    return childWasRemoved;
}

bool TreeModel::addNode(const QModelIndex &parentIndex, const QString &name)
{
    TreeItem *parentItem = getItem(parentIndex);

    if (!parentItem || !parentItem->isNode())
    {
        return false;
    }

    const int row = static_cast<int>(parentItem->getChildCount());

    auto node = TreeItem::createNode(name);

    beginInsertRows(parentIndex, row, row);

    const bool childWasAdded = parentItem->addChild(std::move(node));

    endInsertRows();

    Q_ASSERT(childWasAdded);

    return childWasAdded;
}

TreeItem *TreeModel::getItem(const QModelIndex &index) const
{
    if (!index.isValid())
    {
        return mRoot.get();
    }

    return static_cast<TreeItem *>(index.internalPointer());
}

TreeStatistics TreeModel::getStatistics() const
{
    TreeStatistics statistics;
    if (!mRoot)
    {
        return statistics;
    }

    for (std::size_t index = 0; index < mRoot->getChildCount(); ++index)
    {
        const TreeItem *child = mRoot->getChild(index);
        if (child)
        {
            collectStatistics(*child, statistics);
        }
    }
    return statistics;
}

const TreeItem *TreeModel::getRootItem() const
{
    return mRoot.get();
}

bool TreeModel::replaceRoot(std::unique_ptr<TreeItem> root)
{
    if (!root || !root->isNode())
    {
        return false;
    }

    beginResetModel();
    mRoot = std::move(root);
    endResetModel();
    return true;
}
