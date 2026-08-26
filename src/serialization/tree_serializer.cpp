#include "tree_serializer.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>

#include <utility>

QJsonObject TreeSerializer::treeItemToJson(const TreeItem &item)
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

std::unique_ptr<TreeItem> TreeSerializer::treeItemFromJson(const QJsonValue &jsonValue,
                                                           QString &errorMessage)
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

bool TreeSerializer::saveToFile(const TreeItem &root,
                                const QString &fileName,
                                QString *errorMessage)
{
    if (errorMessage)
    {
        errorMessage->clear();
    }

    QJsonObject documentObject;
    documentObject.insert(QStringLiteral("formatVersion"), fileFormatVersion);
    documentObject.insert(QStringLiteral("root"), treeItemToJson(root));
    const QByteArray json = QJsonDocument(documentObject).toJson(QJsonDocument::Indented);

    QSaveFile file(fileName);
    if (!file.open(QIODevice::WriteOnly))
    {
        if (errorMessage)
        {
            *errorMessage = file.errorString();
        }
        return false;
    }
    if (file.write(json) != json.size() || !file.commit())
    {
        if (errorMessage)
        {
            *errorMessage = file.errorString();
        }
        return false;
    }
    return true;
}

std::unique_ptr<TreeItem> TreeSerializer::loadFromFile(const QString &fileName,
                                                       QString *errorMessage)
{
    if (errorMessage)
    {
        errorMessage->clear();
    }

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (errorMessage)
        {
            *errorMessage = file.errorString();
        }
        return nullptr;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError)
    {
        if (errorMessage)
        {
            *errorMessage = QStringLiteral("Некорректный JSON: %1").arg(parseError.errorString());
        }
        return nullptr;
    }
    if (!document.isObject())
    {
        if (errorMessage)
        {
            *errorMessage = QStringLiteral("Документ JSON должен быть объектом.");
        }
        return nullptr;
    }

    const QJsonObject documentObject = document.object();
    if (documentObject.value(QStringLiteral("formatVersion")).toInt() != fileFormatVersion)
    {
        if (errorMessage)
        {
            *errorMessage = QStringLiteral("Версия формата файла не поддерживается.");
        }
        return nullptr;
    }

    QString itemError;
    auto root = treeItemFromJson(documentObject.value(QStringLiteral("root")), itemError);
    if (!root || !root->isNode())
    {
        if (errorMessage)
        {
            *errorMessage = itemError.isEmpty() ? QStringLiteral("Корень дерева должен быть узлом.")
                                                : itemError;
        }
        return nullptr;
    }

    return root;
}
