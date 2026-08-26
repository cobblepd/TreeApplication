#include "tree_repository.h"

#include <QFile>
#include <QMetaType>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>
#include <QVector>

#include <optional>
#include <utility>

QStringList TreeRepository::getSchemaStatements(QString &errorMessage) const
{
    Q_INIT_RESOURCE(database_schemas);

    const QString driverName = mDatabase.driverName();
    QString resourcePath;
    if (driverName == QStringLiteral("QPSQL"))
    {
        resourcePath = QStringLiteral(":/database/postgresql_schema.sql");
    }
    else if (driverName == QStringLiteral("QMYSQL"))
    {
        resourcePath = QStringLiteral(":/database/mysql_schema.sql");
    }
    else if (driverName == QStringLiteral("QSQLITE"))
    {
        resourcePath = QStringLiteral(":/database/sqlite_schema.sql");
    }
    else
    {
        errorMessage = QStringLiteral("Драйвер %1 не поддерживается.").arg(driverName);
        return {};
    }

    QFile schemaFile(resourcePath);
    if (!schemaFile.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        errorMessage
            = QStringLiteral("Не удалось прочитать схему БД: %1").arg(schemaFile.errorString());
        return {};
    }

    QStringList statements;
    const QString schema = QString::fromUtf8(schemaFile.readAll());
    for (const QString &part : schema.split(';', Qt::SkipEmptyParts))
    {
        const QString statement = part.trimmed();
        if (!statement.isEmpty())
        {
            statements.append(statement);
        }
    }

    if (statements.isEmpty())
    {
        errorMessage = QStringLiteral("Файл схемы БД пуст.");
    }
    return statements;
}

std::optional<qlonglong> TreeRepository::insertItemRow(const TreeItem &item,
                                                       const std::optional<qlonglong> &parentId,
                                                       int sortOrder,
                                                       QString &errorMessage) const
{
    QString statement
        = QStringLiteral("INSERT INTO tree_items (parent_id, item_type, name, value, sort_order) "
                         "VALUES (:parent_id, :item_type, :name, :value, :sort_order)");
    if (mDatabase.driverName() == QStringLiteral("QPSQL"))
    {
        statement += QStringLiteral(" RETURNING id");
    }

    QSqlQuery query(mDatabase);
    if (!query.prepare(statement))
    {
        errorMessage = query.lastError().text();
        return std::nullopt;
    }

    QVariant parentValue(QMetaType::fromType<qlonglong>());
    if (parentId)
    {
        parentValue = *parentId;
    }

    QVariant numberValue(QMetaType::fromType<double>());
    const auto itemValue = item.getValue();
    if (itemValue)
    {
        numberValue = *itemValue;
    }

    query.bindValue(QStringLiteral(":parent_id"), parentValue);
    query.bindValue(QStringLiteral(":item_type"),
                    item.isNode() ? QStringLiteral("node") : QStringLiteral("leaf"));
    query.bindValue(QStringLiteral(":name"), item.getName());
    query.bindValue(QStringLiteral(":value"), numberValue);
    query.bindValue(QStringLiteral(":sort_order"), sortOrder);

    if (!query.exec())
    {
        errorMessage = query.lastError().text();
        return std::nullopt;
    }

    if (mDatabase.driverName() == QStringLiteral("QPSQL"))
    {
        if (!query.next())
        {
            errorMessage = QStringLiteral("PostgreSQL не вернул идентификатор элемента.");
            return std::nullopt;
        }
        return query.value(0).toLongLong();
    }

    const QVariant insertedId = query.lastInsertId();
    if (!insertedId.isValid())
    {
        errorMessage = QStringLiteral("База данных не вернула идентификатор элемента.");
        return std::nullopt;
    }
    return insertedId.toLongLong();
}

bool TreeRepository::insertItem(const TreeItem &item,
                                const std::optional<qlonglong> &parentId,
                                int sortOrder,
                                QString &errorMessage) const
{
    const auto insertedId = insertItemRow(item, parentId, sortOrder, errorMessage);
    if (!insertedId)
    {
        return false;
    }

    for (std::size_t index = 0; index < item.getChildCount(); ++index)
    {
        const TreeItem *child = item.getChild(index);
        if (!child || !insertItem(*child, insertedId, static_cast<int>(index), errorMessage))
        {
            return false;
        }
    }
    return true;
}

bool TreeRepository::selectChildren(const std::optional<qlonglong> &parentId,
                                    QVector<StoredItem> &items,
                                    QString &errorMessage) const
{
    QString statement = QStringLiteral("SELECT id, item_type, name, value FROM tree_items ");
    statement += parentId ? QStringLiteral("WHERE parent_id = :parent_id ")
                          : QStringLiteral("WHERE parent_id IS NULL ");
    statement += QStringLiteral("ORDER BY sort_order, id");

    QSqlQuery query(mDatabase);
    if (!query.prepare(statement))
    {
        errorMessage = query.lastError().text();
        return false;
    }
    if (parentId)
    {
        query.bindValue(QStringLiteral(":parent_id"), *parentId);
    }
    if (!query.exec())
    {
        errorMessage = query.lastError().text();
        return false;
    }

    while (query.next())
    {
        StoredItem item;
        item.id = query.value(0).toLongLong();
        item.type = query.value(1).toString();
        item.name = query.value(2).toString();

        const QVariant value = query.value(3);
        if (item.type == QStringLiteral("leaf") && !value.isNull())
        {
            item.value = value.toDouble();
        }
        else if (item.type != QStringLiteral("node") || !value.isNull())
        {
            errorMessage = QStringLiteral("В базе данных найден некорректный элемент дерева.");
            return false;
        }

        if (item.name.trimmed().isEmpty())
        {
            errorMessage = QStringLiteral("В базе данных найден элемент без названия.");
            return false;
        }
        items.append(std::move(item));
    }
    return true;
}

std::unique_ptr<TreeItem> TreeRepository::buildItem(const StoredItem &storedItem,
                                                    QString &errorMessage) const
{
    QVector<StoredItem> children;
    if (!selectChildren(storedItem.id, children, errorMessage))
    {
        return nullptr;
    }

    if (storedItem.type == QStringLiteral("leaf"))
    {
        if (!storedItem.value || !children.isEmpty())
        {
            errorMessage = QStringLiteral("Лист в базе данных имеет некорректную структуру.");
            return nullptr;
        }
        return TreeItem::createLeaf(storedItem.name, *storedItem.value);
    }

    auto node = TreeItem::createNode(storedItem.name);
    for (const StoredItem &childRecord : children)
    {
        auto child = buildItem(childRecord, errorMessage);
        if (!child)
        {
            return nullptr;
        }
        node->addChild(std::move(child));
    }
    return node;
}

TreeRepository::TreeRepository(const QSqlDatabase &database) : mDatabase(database)
{
}

bool TreeRepository::ensureSchema(QString *errorMessage)
{
    if (errorMessage)
    {
        errorMessage->clear();
    }
    if (!mDatabase.isValid() || !mDatabase.isOpen())
    {
        if (errorMessage)
        {
            *errorMessage = QStringLiteral("Соединение с базой данных не открыто.");
        }
        return false;
    }

    QString schemaError;
    const QStringList statements = getSchemaStatements(schemaError);
    if (statements.isEmpty())
    {
        if (errorMessage)
        {
            *errorMessage = schemaError;
        }
        return false;
    }

    for (const QString &statement : statements)
    {
        QSqlQuery query(mDatabase);
        if (!query.exec(statement))
        {
            if (errorMessage)
            {
                *errorMessage = query.lastError().text();
            }
            return false;
        }
    }
    return true;
}

bool TreeRepository::saveTree(const TreeItem &root, QString *errorMessage)
{
    if (errorMessage)
    {
        errorMessage->clear();
    }
    if (!root.isNode())
    {
        if (errorMessage)
        {
            *errorMessage = QStringLiteral("Корень дерева должен быть узлом.");
        }
        return false;
    }
    if (!ensureSchema(errorMessage))
    {
        return false;
    }
    if (!mDatabase.transaction())
    {
        if (errorMessage)
        {
            *errorMessage = mDatabase.lastError().text();
        }
        return false;
    }

    QSqlQuery clearQuery(mDatabase);
    if (!clearQuery.exec(QStringLiteral("DELETE FROM tree_items")))
    {
        if (errorMessage)
        {
            *errorMessage = clearQuery.lastError().text();
        }
        mDatabase.rollback();
        return false;
    }

    QString insertError;
    if (!insertItem(root, std::nullopt, 0, insertError))
    {
        if (errorMessage)
        {
            *errorMessage = insertError;
        }
        mDatabase.rollback();
        return false;
    }
    if (!mDatabase.commit())
    {
        if (errorMessage)
        {
            *errorMessage = mDatabase.lastError().text();
        }
        mDatabase.rollback();
        return false;
    }
    return true;
}

std::unique_ptr<TreeItem> TreeRepository::loadTree(QString *errorMessage)
{
    if (errorMessage)
    {
        errorMessage->clear();
    }
    if (!ensureSchema(errorMessage))
    {
        return nullptr;
    }

    QVector<StoredItem> roots;
    QString selectError;
    if (!selectChildren(std::nullopt, roots, selectError))
    {
        if (errorMessage)
        {
            *errorMessage = selectError;
        }
        return nullptr;
    }
    if (roots.size() != 1)
    {
        if (errorMessage)
        {
            *errorMessage = roots.isEmpty()
                                ? QStringLiteral("В базе данных ещё нет сохранённого дерева.")
                                : QStringLiteral("В базе данных найдено несколько корней дерева.");
        }
        return nullptr;
    }

    QString buildError;
    auto root = buildItem(roots.constFirst(), buildError);
    if (!root || !root->isNode())
    {
        if (errorMessage)
        {
            *errorMessage = buildError.isEmpty()
                                ? QStringLiteral("Корень дерева должен быть узлом.")
                                : buildError;
        }
        return nullptr;
    }
    return root;
}
