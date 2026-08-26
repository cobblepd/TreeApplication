#ifndef TREE_SERIALIZER_H
#define TREE_SERIALIZER_H

#include "model/tree_item.h"

class QJsonObject;
class QJsonValue;

class TreeSerializer final
{
public:
    TreeSerializer() = delete;

    static bool
    saveToFile(const TreeItem &root, const QString &fileName, QString *errorMessage = nullptr);
    static std::unique_ptr<TreeItem> loadFromFile(const QString &fileName,
                                                  QString *errorMessage = nullptr);

private:
    static constexpr int fileFormatVersion = 1;

    static QJsonObject treeItemToJson(const TreeItem &item);
    static std::unique_ptr<TreeItem> treeItemFromJson(const QJsonValue &jsonValue,
                                                      QString &errorMessage);
};

#endif // TREE_SERIALIZER_H
