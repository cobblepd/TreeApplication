#ifndef TREE_REPOSITORY_H
#define TREE_REPOSITORY_H

#include "model/tree_item.h"

#include <QSqlDatabase>
#include <QString>
#include <QStringList>
#include <QVector>

#include <memory>
#include <optional>

class TreeRepository
{
public:
    explicit TreeRepository(const QSqlDatabase &database);

    bool ensureSchema(QString *errorMessage = nullptr);
    bool saveTree(const TreeItem &root, QString *errorMessage = nullptr);
    std::unique_ptr<TreeItem> loadTree(QString *errorMessage = nullptr);

private:
    struct StoredItem
    {
        qlonglong id = 0;
        QString type;
        QString name;
        std::optional<double> value;
    };

    QStringList getSchemaStatements(QString &errorMessage) const;
    std::optional<qlonglong> insertItemRow(const TreeItem &item,
                                           const std::optional<qlonglong> &parentId,
                                           int sortOrder,
                                           QString &errorMessage) const;
    bool insertItem(const TreeItem &item,
                    const std::optional<qlonglong> &parentId,
                    int sortOrder,
                    QString &errorMessage) const;
    bool selectChildren(const std::optional<qlonglong> &parentId,
                        QVector<StoredItem> &items,
                        QString &errorMessage) const;
    std::unique_ptr<TreeItem> buildItem(const StoredItem &storedItem, QString &errorMessage) const;

    QSqlDatabase mDatabase;
};

#endif // TREE_REPOSITORY_H
