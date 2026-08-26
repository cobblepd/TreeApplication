#include "serialization/tree_serializer.h"

#include <QFile>
#include <QTemporaryDir>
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

static void verifyLeaf(const TreeItem *leaf, const QString &name, double value)
{
    QVERIFY(leaf != nullptr);
    QCOMPARE(leaf->getName(), name);
    QCOMPARE(leaf->getValue().value_or(0.0), value);
}

static void verifyCategory(const TreeItem *category)
{
    QVERIFY(category != nullptr);
    QCOMPARE(category->getName(), QStringLiteral("Category"));
    QCOMPARE(category->getChildCount(), std::size_t{2});
    verifyLeaf(category->getChild(0), QStringLiteral("Minimum"), -10.0);
    verifyLeaf(category->getChild(1), QStringLiteral("Maximum"), 42.5);
}

static void verifyTree(const TreeItem &root)
{
    QCOMPARE(root.getName(), QStringLiteral("Root"));
    QCOMPARE(root.getChildCount(), std::size_t{1});
    verifyCategory(root.getChild(0));
}

class TreeSerializerTest : public QObject
{
    Q_OBJECT

private slots:
    void treeCanBeSavedAndLoaded();
    void invalidFileCannotBeLoaded();
};

void TreeSerializerTest::treeCanBeSavedAndLoaded()
{
    // Arrange
    const QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());
    const QString fileName = temporaryDirectory.filePath(QStringLiteral("tree.json"));
    const auto sourceRoot = createTestTree();
    QString errorMessage;

    // Act
    QVERIFY2(TreeSerializer::saveToFile(*sourceRoot, fileName, &errorMessage),
             qPrintable(errorMessage));
    auto loadedRoot = TreeSerializer::loadFromFile(fileName, &errorMessage);

    // Assert
    QVERIFY2(loadedRoot != nullptr, qPrintable(errorMessage));
    verifyTree(*loadedRoot);
}

void TreeSerializerTest::invalidFileCannotBeLoaded()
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
    QString errorMessage;

    // Act
    const auto root = TreeSerializer::loadFromFile(fileName, &errorMessage);

    // Assert
    QVERIFY(root == nullptr);
    QVERIFY(!errorMessage.isEmpty());
}

QTEST_APPLESS_MAIN(TreeSerializerTest)

#include "tree_serializer_tests.moc"
