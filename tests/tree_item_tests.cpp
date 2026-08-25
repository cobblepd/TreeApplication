#include "model/tree_item.h"

#include <QTest>

#include <cstddef>
#include <memory>

class TreeItemTest : public QObject
{
    Q_OBJECT

private slots:
    void nodeHasExpectedInitialState();
    void leafHasExpectedInitialState();
    void nameCanBeChanged();
    void valueCanOnlyBeChangedForLeaf();
    void nodeTakesOwnershipOfChild();
    void leafRejectsChildren();
    void nullChildCannotBeAdded();
    void childLookupChecksIndex();
    void childCanBeRemoved();
};

// QTest assertion macros expand into branches that clang-tidy counts as function complexity.
// NOLINTNEXTLINE(readability-function-size)
void TreeItemTest::nodeHasExpectedInitialState()
{
    // Arrange
    const auto node = TreeItem::createNode(QStringLiteral("Root"));

    // Assert
    QCOMPARE(node->getName(), QStringLiteral("Root"));
    QCOMPARE(node->getType(), TreeItemType::node);
    QVERIFY(node->isNode());
    QVERIFY(!node->isLeaf());
    QVERIFY(!node->getValue().has_value());
    QVERIFY(node->getParent() == nullptr);
    QCOMPARE(node->getChildCount(), std::size_t{0});
}

// NOLINTNEXTLINE(readability-function-size)
void TreeItemTest::leafHasExpectedInitialState()
{
    // Arrange
    const auto leaf = TreeItem::createLeaf(QStringLiteral("Apple"), 2.5);

    // Assert
    QCOMPARE(leaf->getName(), QStringLiteral("Apple"));
    QCOMPARE(leaf->getType(), TreeItemType::leaf);
    QVERIFY(leaf->isLeaf());
    QVERIFY(!leaf->isNode());
    QCOMPARE(leaf->getValue().value_or(0.0), 2.5);
    QVERIFY(leaf->getParent() == nullptr);
    QCOMPARE(leaf->getChildCount(), std::size_t{0});
}

void TreeItemTest::nameCanBeChanged()
{
    // Arrange
    const auto item = TreeItem::createNode(QStringLiteral("Old name"));

    // Act
    item->setName(QStringLiteral("New name"));

    // Assert
    QCOMPARE(item->getName(), QStringLiteral("New name"));
}

void TreeItemTest::valueCanOnlyBeChangedForLeaf()
{
    // Arrange
    const auto leaf = TreeItem::createLeaf(QStringLiteral("Apple"), 2.5);
    const auto node = TreeItem::createNode(QStringLiteral("Root"));

    // Act and assert
    QVERIFY(leaf->setValue(3.75));
    QCOMPARE(leaf->getValue().value_or(0.0), 3.75);

    QVERIFY(!node->setValue(3.75));
    QVERIFY(!node->getValue().has_value());
}

void TreeItemTest::nodeTakesOwnershipOfChild()
{
    // Arrange
    const auto parent = TreeItem::createNode(QStringLiteral("Root"));
    auto child = TreeItem::createLeaf(QStringLiteral("Apple"), 2.5);
    const TreeItem *const childAddress = child.get();

    // Act
    const bool childWasAdded = parent->addChild(std::move(child));

    // Assert
    QVERIFY(childWasAdded);
    QVERIFY(child == nullptr);
    QCOMPARE(parent->getChildCount(), std::size_t{1});
    QVERIFY(parent->getChild(0) == childAddress);
    QVERIFY(childAddress->getParent() == parent.get());
}

void TreeItemTest::leafRejectsChildren()
{
    // Arrange
    const auto leaf = TreeItem::createLeaf(QStringLiteral("Apple"), 2.5);
    auto child = TreeItem::createLeaf(QStringLiteral("Seed"), 0.1);
    const TreeItem *const childAddress = child.get();

    // Act
    const bool childWasAdded = leaf->addChild(std::move(child));

    // Assert
    QVERIFY(!childWasAdded);
    QVERIFY(child.get() == childAddress);
    QVERIFY(childAddress->getParent() == nullptr);
    QCOMPARE(leaf->getChildCount(), std::size_t{0});
}

void TreeItemTest::nullChildCannotBeAdded()
{
    // Arrange
    const auto parent = TreeItem::createNode(QStringLiteral("Root"));
    std::unique_ptr<TreeItem> child;

    // Act and assert
    QVERIFY(!parent->addChild(std::move(child)));
    QCOMPARE(parent->getChildCount(), std::size_t{0});
}

void TreeItemTest::childLookupChecksIndex()
{
    // Arrange
    const auto parent = TreeItem::createNode(QStringLiteral("Root"));
    auto firstChild = TreeItem::createLeaf(QStringLiteral("First"), 1.0);
    auto secondChild = TreeItem::createLeaf(QStringLiteral("Second"), 2.0);
    const TreeItem *const firstAddress = firstChild.get();
    const TreeItem *const secondAddress = secondChild.get();

    // Act
    QVERIFY(parent->addChild(std::move(firstChild)));
    QVERIFY(parent->addChild(std::move(secondChild)));

    // Assert
    QVERIFY(parent->getChild(0) == firstAddress);
    QVERIFY(parent->getChild(1) == secondAddress);
    QVERIFY(parent->getChild(2) == nullptr);
}

// NOLINTNEXTLINE(readability-function-size)
void TreeItemTest::childCanBeRemoved()
{
    // Arrange
    const auto parent = TreeItem::createNode(QStringLiteral("Root"));
    auto firstChild = TreeItem::createLeaf(QStringLiteral("First"), 1.0);
    auto secondChild = TreeItem::createLeaf(QStringLiteral("Second"), 2.0);
    const TreeItem *const secondAddress = secondChild.get();
    QVERIFY(parent->addChild(std::move(firstChild)));
    QVERIFY(parent->addChild(std::move(secondChild)));

    // Act and assert
    QVERIFY(parent->removeChild(0));
    QCOMPARE(parent->getChildCount(), std::size_t{1});
    QVERIFY(parent->getChild(0) == secondAddress);

    QVERIFY(!parent->removeChild(1));
    QCOMPARE(parent->getChildCount(), std::size_t{1});
}

QTEST_APPLESS_MAIN(TreeItemTest)

#include "tree_item_tests.moc"
