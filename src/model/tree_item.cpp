#include <model/tree_item.h>

#include <utility>

TreeItem::TreeItem(QString name, TreeItemType type, std::optional<double> value)
    : mName(std::move(name)), mType(type), mValue(value)
{
}

std::unique_ptr<TreeItem> TreeItem::createNode(const QString &name)
{
    return std::unique_ptr<TreeItem>(new TreeItem(name, TreeItemType::node, std::nullopt));
}

std::unique_ptr<TreeItem> TreeItem::createLeaf(const QString &name, double value)
{
    return std::unique_ptr<TreeItem>(new TreeItem(name, TreeItemType::leaf, value));
}

QString TreeItem::getName() const
{
    return mName;
}

void TreeItem::setName(const QString &name)
{
    mName = name;
}

std::optional<double> TreeItem::getValue() const
{
    return mValue;
}

bool TreeItem::setValue(double value)
{
    if (!isLeaf())
    {
        return false;
    }

    mValue = value;

    return true;
}

TreeItemType TreeItem::getType() const
{
    return mType;
}

TreeItem *TreeItem::getParent() const
{
    return mParent;
}

bool TreeItem::isNode() const
{
    return mType == TreeItemType::node;
}

bool TreeItem::isLeaf() const
{
    return mType == TreeItemType::leaf;
}

bool TreeItem::addChild(std::unique_ptr<TreeItem> &&child)
{
    if (!isNode() || !child)
    {
        return false;
    }
    child->mParent = this;
    mChildren.push_back(std::move(child));
    return true;
}

TreeItem *TreeItem::getChild(std::size_t index) const
{
    if (index >= mChildren.size())
    {
        return nullptr;
    }

    return mChildren[index].get();
}

std::size_t TreeItem::getChildCount() const
{
    return mChildren.size();
}

bool TreeItem::removeChild(std::size_t index)
{
    if (index >= mChildren.size())
    {
        return false;
    }

    mChildren.erase(mChildren.begin() + static_cast<std::ptrdiff_t>(index));

    return true;
}

int TreeItem::getRow() const
{
    if (!mParent)
    {
        return 0;
    }

    for (std::size_t index = 0; index < mParent->getChildCount(); ++index)
    {
        if (mParent->getChild(index) == this)
        {
            return static_cast<int>(index);
        }
    }

    return -1;
}
