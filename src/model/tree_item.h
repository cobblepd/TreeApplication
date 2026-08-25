#ifndef TREE_ITEM_H
#define TREE_ITEM_H

#include <QString>

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

enum class TreeItemType : std::uint8_t
{
    node,
    leaf
};

class TreeItem
{
public:
    static std::unique_ptr<TreeItem> createNode(const QString &name);
    static std::unique_ptr<TreeItem> createLeaf(const QString &name, double value);

    QString getName() const;
    void setName(const QString &name);

    std::optional<double> getValue() const;
    bool setValue(double value);

    TreeItemType getType() const;

    TreeItem *getParent() const;
    TreeItem *getChild(std::size_t index) const;
    std::size_t getChildCount() const;
    bool removeChild(std::size_t index);
    bool isNode() const;
    bool isLeaf() const;
    int getRow() const;
    bool addChild(std::unique_ptr<TreeItem> &&child);

private:
    TreeItem(QString name, TreeItemType type, std::optional<double> value = std::nullopt);

    QString mName;
    TreeItemType mType = TreeItemType::node;
    std::optional<double> mValue;
    TreeItem *mParent = nullptr;
    std::vector<std::unique_ptr<TreeItem>> mChildren;
};

#endif // TREE_ITEM_H
