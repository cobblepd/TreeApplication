#include "model/tree_filter_proxy_model.h"
#include "model/tree_model.h"

#include <QTest>

#include <cstddef>
#include <memory>
#include <utility>

static std::unique_ptr<TreeItem> createTestTree()
{
    auto root = TreeItem::createNode(QStringLiteral("Root"));
    auto category = TreeItem::createNode(QStringLiteral("Category"));
    category->addChild(TreeItem::createLeaf(QStringLiteral("Minimum"), -10.0));
    category->addChild(TreeItem::createLeaf(QStringLiteral("Maximum"), 42.5));
    root->addChild(std::move(category));
    return root;
}

static std::unique_ptr<TreeItem> createFilterTestTree()
{
    auto root = TreeItem::createNode(QStringLiteral("Root"));

    auto firstGroup = TreeItem::createNode(QStringLiteral("First group"));
    firstGroup->addChild(TreeItem::createLeaf(QStringLiteral("Apple"), 12.5));
    firstGroup->addChild(TreeItem::createLeaf(QStringLiteral("Banana"), 25.7));
    root->addChild(std::move(firstGroup));

    auto secondGroup = TreeItem::createNode(QStringLiteral("Second group"));
    secondGroup->addChild(TreeItem::createLeaf(QStringLiteral("Pineapple"), 70.1));
    root->addChild(std::move(secondGroup));
    root->addChild(TreeItem::createNode(QStringLiteral("Empty group")));
    return root;
}

static void verifyVisibleGroup(const TreeFilterProxyModel &filterModel,
                               int row,
                               const QString &groupName,
                               const QString &leafName)
{
    const QModelIndex groupIndex = filterModel.index(row, 0);
    QVERIFY(groupIndex.isValid());
    QCOMPARE(filterModel.data(groupIndex).toString(), groupName);
    QCOMPARE(filterModel.rowCount(groupIndex), 1);
    QCOMPARE(filterModel.data(filterModel.index(0, 0, groupIndex)).toString(), leafName);
}

class TreeModelTest : public QObject
{
    Q_OBJECT

private slots:
    void statisticsAreCalculatedForVisibleItems();
    void statisticsWithoutLeavesHaveNoExtremes();
    void nameFilterIsCaseInsensitive();
    void valueFilterAcceptsDecimalComma();
    void filtersAreCombined();
    void clearingFiltersRestoresTree();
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

void TreeModelTest::nameFilterIsCaseInsensitive()
{
    TreeModel treeModel(createFilterTestTree());
    TreeFilterProxyModel filterModel;
    filterModel.setSourceModel(&treeModel);

    filterModel.setNameFilter(QStringLiteral("APP"));

    QCOMPARE(filterModel.rowCount(), 2);
    verifyVisibleGroup(filterModel, 0, QStringLiteral("First group"), QStringLiteral("Apple"));
    verifyVisibleGroup(filterModel, 1, QStringLiteral("Second group"), QStringLiteral("Pineapple"));
}

void TreeModelTest::valueFilterAcceptsDecimalComma()
{
    TreeModel treeModel(createFilterTestTree());
    TreeFilterProxyModel filterModel;
    filterModel.setSourceModel(&treeModel);

    filterModel.setValueFilter(QStringLiteral("25,7"));

    QCOMPARE(filterModel.rowCount(), 1);
    verifyVisibleGroup(filterModel, 0, QStringLiteral("First group"), QStringLiteral("Banana"));
}

void TreeModelTest::filtersAreCombined()
{
    TreeModel treeModel(createFilterTestTree());
    TreeFilterProxyModel filterModel;
    filterModel.setSourceModel(&treeModel);
    filterModel.setNameFilter(QStringLiteral("banana"));

    filterModel.setValueFilter(QStringLiteral("70"));
    QCOMPARE(filterModel.rowCount(), 0);

    filterModel.setValueFilter(QStringLiteral("25"));
    QCOMPARE(filterModel.rowCount(), 1);
}

void TreeModelTest::clearingFiltersRestoresTree()
{
    TreeModel treeModel(createFilterTestTree());
    TreeFilterProxyModel filterModel;
    filterModel.setSourceModel(&treeModel);

    filterModel.setNameFilter(QStringLiteral("missing"));
    QCOMPARE(filterModel.rowCount(), 0);

    filterModel.setNameFilter({});
    QCOMPARE(filterModel.rowCount(), 3);
}

QTEST_APPLESS_MAIN(TreeModelTest)

#include "tree_model_tests.moc"
