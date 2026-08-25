#include "tree_model.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>

#include <utility>

namespace
{
constexpr int fileFormatVersion = 1;

void setErrorMessage(QString *errorMessage, const QString &message)
{
    if (errorMessage)
    {
        *errorMessage = message;
    }
}

QJsonObject treeItemToJson(const TreeItem &item)
{
    QJsonObject object;
    object.insert(QStringLiteral("name"), item.getName());

    if (item.isLeaf())
    {
        object.insert(QStringLiteral("type"), QStringLiteral("leaf"));
        object.insert(QStringLiteral("value"), item.getValue().value_or(0.0));
        return object;
    }

    QJsonArray children;
    for (std::size_t index = 0; index < item.getChildCount(); ++index)
    {
        const TreeItem *child = item.getChild(index);
        if (child)
        {
            children.append(treeItemToJson(*child));
        }
    }

    object.insert(QStringLiteral("type"), QStringLiteral("node"));
    object.insert(QStringLiteral("children"), children);
    return object;
}

std::unique_ptr<TreeItem> treeItemFromJson(const QJsonValue &jsonValue, QString &errorMessage)
{
    if (!jsonValue.isObject())
    {
        errorMessage = QStringLiteral("Элемент дерева должен быть объектом JSON.");
        return nullptr;
    }

    const QJsonObject object = jsonValue.toObject();
    const QJsonValue nameValue = object.value(QStringLiteral("name"));
    const QJsonValue typeValue = object.value(QStringLiteral("type"));

    if (!nameValue.isString() || nameValue.toString().trimmed().isEmpty())
    {
        errorMessage = QStringLiteral("У элемента дерева отсутствует название.");
        return nullptr;
    }
    if (!typeValue.isString())
    {
        errorMessage = QStringLiteral("У элемента дерева отсутствует тип.");
        return nullptr;
    }

    const QString name = nameValue.toString();
    const QString type = typeValue.toString();
    if (type == QStringLiteral("leaf"))
    {
        const QJsonValue value = object.value(QStringLiteral("value"));
        if (!value.isDouble())
        {
            errorMessage = QStringLiteral("У листа отсутствует числовое значение.");
            return nullptr;
        }
        return TreeItem::createLeaf(name, value.toDouble());
    }

    if (type != QStringLiteral("node"))
    {
        errorMessage = QStringLiteral("Неизвестный тип элемента: %1.").arg(type);
        return nullptr;
    }

    const QJsonValue childrenValue = object.value(QStringLiteral("children"));
    if (!childrenValue.isArray())
    {
        errorMessage = QStringLiteral("У узла отсутствует массив дочерних элементов.");
        return nullptr;
    }

    auto node = TreeItem::createNode(name);
    for (const QJsonValue childValue : childrenValue.toArray())
    {
        auto child = treeItemFromJson(childValue, errorMessage);
        if (!child)
        {
            return nullptr;
        }
        node->addChild(std::move(child));
    }
    return node;
}

void collectStatistics(const TreeItem &item, TreeStatistics &statistics)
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
} // namespace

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
    if (!index.isValid() || role != Qt::DisplayRole)
    {
        return {};
    }

    const TreeItem *item = getItem(index);

    if (!item)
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

    // mRoot is an internal root and is not displayed in QTreeView.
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

bool TreeModel::saveToFile(const QString &fileName, QString *errorMessage) const
{
    setErrorMessage(errorMessage, QString{});

    if (!mRoot)
    {
        setErrorMessage(errorMessage, QStringLiteral("В модели отсутствует корневой узел."));
        return false;
    }

    QJsonObject documentObject;
    documentObject.insert(QStringLiteral("formatVersion"), fileFormatVersion);
    documentObject.insert(QStringLiteral("root"), treeItemToJson(*mRoot));
    const QByteArray json = QJsonDocument(documentObject).toJson(QJsonDocument::Indented);

    QSaveFile file(fileName);
    if (!file.open(QIODevice::WriteOnly))
    {
        setErrorMessage(errorMessage, file.errorString());
        return false;
    }
    if (file.write(json) != json.size() || !file.commit())
    {
        setErrorMessage(errorMessage, file.errorString());
        return false;
    }
    return true;
}

bool TreeModel::loadFromFile(const QString &fileName, QString *errorMessage)
{
    setErrorMessage(errorMessage, QString{});

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly))
    {
        setErrorMessage(errorMessage, file.errorString());
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError)
    {
        setErrorMessage(errorMessage,
                        QStringLiteral("Некорректный JSON: %1").arg(parseError.errorString()));
        return false;
    }
    if (!document.isObject())
    {
        setErrorMessage(errorMessage, QStringLiteral("Документ JSON должен быть объектом."));
        return false;
    }

    const QJsonObject documentObject = document.object();
    if (documentObject.value(QStringLiteral("formatVersion")).toInt() != fileFormatVersion)
    {
        setErrorMessage(errorMessage, QStringLiteral("Версия формата файла не поддерживается."));
        return false;
    }

    QString itemError;
    auto root = treeItemFromJson(documentObject.value(QStringLiteral("root")), itemError);
    if (!root || !root->isNode())
    {
        setErrorMessage(errorMessage,
                        itemError.isEmpty() ? QStringLiteral("Корень дерева должен быть узлом.")
                                            : itemError);
        return false;
    }

    beginResetModel();
    mRoot = std::move(root);
    endResetModel();
    return true;
}
