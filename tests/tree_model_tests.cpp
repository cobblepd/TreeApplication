#include "model/tree_model.h"

#include <QTest>

#include <cstddef>
#include <memory>

static std::unique_ptr<TreeItem> createTestTree()
{
    auto root = TreeItem::createNode(QStringLiteral("Root"));
    auto category = TreeItem::createNode(QStringLiteral("Category"));
    category->addChild(TreeItem::createLeaf(QStringLiteral("Minimum"), -10.0));
    category->addChild(TreeItem::createLeaf(QStringLiteral("Maximum"), 42.5));
    root->addChild(std::move(category));
    return root;
}

class TreeModelTest : public QObject
{
    Q_OBJECT

private slots:
    void statisticsAreCalculatedForVisibleItems();
    void statisticsWithoutLeavesHaveNoExtremes();
};

void TreeModelTest::statisticsAreCalculatedForVisibleItems()
{
    // Arrange
    const TreeModel model(createTestTree());

    // Act
    const TreeStatistics statistics = model.getStatistics();

    // Assert: the invisible technical root is not counted.
    QCOMPARE(statistics.nodeCount, std::size_t{1});
    QCOMPARE(statistics.leafCount, std::size_t{2});
    QCOMPARE(statistics.minimumValue.value_or(0.0), -10.0);
    QCOMPARE(statistics.maximumValue.value_or(0.0), 42.5);
}

void TreeModelTest::statisticsWithoutLeavesHaveNoExtremes()
{
    // Arrange
    auto root = TreeItem::createNode(QStringLiteral("Root"));
    root->addChild(TreeItem::createNode(QStringLiteral("Empty category")));
    const TreeModel model(std::move(root));

    // Act
    const TreeStatistics statistics = model.getStatistics();

    // Assert
    QCOMPARE(statistics.nodeCount, std::size_t{1});
    QCOMPARE(statistics.leafCount, std::size_t{0});
    QVERIFY(!statistics.minimumValue.has_value());
    QVERIFY(!statistics.maximumValue.has_value());
}

QTEST_APPLESS_MAIN(TreeModelTest)

#include "tree_model_tests.moc"
