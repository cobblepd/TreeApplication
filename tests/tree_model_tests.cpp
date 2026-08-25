#include "tree_model.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <cstddef>
#include <memory>

namespace
{
std::unique_ptr<TreeItem> createTestTree()
{
    auto root = TreeItem::createNode(QStringLiteral("Root"));
    auto category = TreeItem::createNode(QStringLiteral("Category"));
    category->addChild(TreeItem::createLeaf(QStringLiteral("Minimum"), -10.0));
    category->addChild(TreeItem::createLeaf(QStringLiteral("Maximum"), 42.5));
    root->addChild(std::move(category));
    return root;
}
} // namespace

class TreeModelTest : public QObject
{
    Q_OBJECT

private slots:
    void statisticsAreCalculatedForVisibleItems();
    void statisticsWithoutLeavesHaveNoExtremes();
    void treeCanBeSavedAndLoaded();
    void invalidFileDoesNotReplaceTree();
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

// QTest assertion macros expand into branches that clang-tidy counts as function complexity.
// NOLINTNEXTLINE(readability-function-size)
void TreeModelTest::treeCanBeSavedAndLoaded()
{
    // Arrange
    const QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());
    const QString fileName = temporaryDirectory.filePath(QStringLiteral("tree.json"));
    const TreeModel sourceModel(createTestTree());
    TreeModel loadedModel(TreeItem::createNode(QStringLiteral("Empty root")));
    QString errorMessage;

    // Act
    QVERIFY2(sourceModel.saveToFile(fileName, &errorMessage), qPrintable(errorMessage));
    QVERIFY2(loadedModel.loadFromFile(fileName, &errorMessage), qPrintable(errorMessage));

    // Assert both structure and values after the round trip.
    const QModelIndex categoryIndex = loadedModel.index(0, 0);
    const QModelIndex minimumNameIndex = loadedModel.index(0, 0, categoryIndex);
    const QModelIndex maximumValueIndex = loadedModel.index(1, 1, categoryIndex);
    QCOMPARE(loadedModel.data(categoryIndex).toString(), QStringLiteral("Category"));
    QCOMPARE(loadedModel.data(minimumNameIndex).toString(), QStringLiteral("Minimum"));
    QCOMPARE(loadedModel.data(maximumValueIndex).toDouble(), 42.5);

    const TreeStatistics statistics = loadedModel.getStatistics();
    QCOMPARE(statistics.nodeCount, std::size_t{1});
    QCOMPARE(statistics.leafCount, std::size_t{2});
}

// NOLINTNEXTLINE(readability-function-size)
void TreeModelTest::invalidFileDoesNotReplaceTree()
{
    // Arrange
    const QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());
    const QString fileName = temporaryDirectory.filePath(QStringLiteral("invalid.json"));
    QFile file(fileName);
    QVERIFY(file.open(QIODevice::WriteOnly));
    const QByteArray invalidJson = QByteArrayLiteral("{ this is not valid JSON }");
    QCOMPARE(file.write(invalidJson), invalidJson.size());
    file.close();

    TreeModel model(createTestTree());
    QString errorMessage;

    // Act
    QVERIFY(!model.loadFromFile(fileName, &errorMessage));

    // Assert
    QVERIFY(!errorMessage.isEmpty());
    const TreeStatistics statistics = model.getStatistics();
    QCOMPARE(statistics.nodeCount, std::size_t{1});
    QCOMPARE(statistics.leafCount, std::size_t{2});
}

QTEST_APPLESS_MAIN(TreeModelTest)

#include "tree_model_tests.moc"
