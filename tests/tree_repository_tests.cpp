#include "database/tree_repository.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QTest>

#include <memory>
#include <utility>

static std::unique_ptr<TreeItem> createRepositoryTestTree()
{
    auto root = TreeItem::createNode(QStringLiteral("Root"));
    auto group = TreeItem::createNode(QStringLiteral("Group"));
    group->addChild(TreeItem::createLeaf(QStringLiteral("First"), -5.5));
    group->addChild(TreeItem::createLeaf(QStringLiteral("Second"), 18.25));
    root->addChild(std::move(group));
    return root;
}

class TreeRepositoryTest : public QObject
{
    Q_OBJECT

public slots:
    void initTestCase();
    void cleanupTestCase();
    void schemaIsCreatedAutomatically();
    void savedTreeCanBeLoaded();
    void secondSaveReplacesPreviousTree();

private:
    QString mConnectionName;
    QSqlDatabase mDatabase;
};

void TreeRepositoryTest::initTestCase()
{
    QVERIFY(QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE")));

    mConnectionName = QStringLiteral("treeRepositoryTestDatabase");
    mDatabase = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), mConnectionName);
    mDatabase.setDatabaseName(QStringLiteral(":memory:"));
    QVERIFY2(mDatabase.open(), qPrintable(mDatabase.lastError().text()));
}

void TreeRepositoryTest::cleanupTestCase()
{
    mDatabase.close();
    mDatabase = QSqlDatabase{};
    QSqlDatabase::removeDatabase(mConnectionName);
}

void TreeRepositoryTest::schemaIsCreatedAutomatically()
{
    // Arrange
    TreeRepository repository(mDatabase);
    QString errorMessage;

    // Act
    QVERIFY2(repository.ensureSchema(&errorMessage), qPrintable(errorMessage));

    // Assert
    QVERIFY(mDatabase.tables().contains(QStringLiteral("tree_items")));
}

void TreeRepositoryTest::savedTreeCanBeLoaded()
{
    // Arrange
    TreeRepository repository(mDatabase);
    const auto sourceRoot = createRepositoryTestTree();
    QString errorMessage;

    // Act
    QVERIFY2(repository.saveTree(*sourceRoot, &errorMessage), qPrintable(errorMessage));
    auto loadedRoot = repository.loadTree(&errorMessage);
    QVERIFY2(loadedRoot != nullptr, qPrintable(errorMessage));

    // Assert
    QCOMPARE(loadedRoot->getName(), QStringLiteral("Root"));
    QCOMPARE(loadedRoot->getChildCount(), std::size_t{1});

    const TreeItem *group = loadedRoot->getChild(0);
    QVERIFY(group != nullptr);
    QCOMPARE(group->getName(), QStringLiteral("Group"));
    QCOMPARE(group->getChildCount(), std::size_t{2});
    QCOMPARE(group->getChild(0)->getName(), QStringLiteral("First"));
    QCOMPARE(group->getChild(0)->getValue().value_or(0.0), -5.5);
    QCOMPARE(group->getChild(1)->getName(), QStringLiteral("Second"));
    QCOMPARE(group->getChild(1)->getValue().value_or(0.0), 18.25);
}

void TreeRepositoryTest::secondSaveReplacesPreviousTree()
{
    // Arrange
    TreeRepository repository(mDatabase);
    const auto firstRoot = createRepositoryTestTree();
    auto secondRoot = TreeItem::createNode(QStringLiteral("New root"));
    secondRoot->addChild(TreeItem::createLeaf(QStringLiteral("Only leaf"), 7.0));
    QString errorMessage;
    QVERIFY2(repository.saveTree(*firstRoot, &errorMessage), qPrintable(errorMessage));

    // Act
    QVERIFY2(repository.saveTree(*secondRoot, &errorMessage), qPrintable(errorMessage));
    auto loadedRoot = repository.loadTree(&errorMessage);
    QVERIFY2(loadedRoot != nullptr, qPrintable(errorMessage));

    // Assert
    QCOMPARE(loadedRoot->getName(), QStringLiteral("New root"));
    QCOMPARE(loadedRoot->getChildCount(), std::size_t{1});
    QCOMPARE(loadedRoot->getChild(0)->getName(), QStringLiteral("Only leaf"));
    QCOMPARE(loadedRoot->getChild(0)->getValue().value_or(0.0), 7.0);
}

QTEST_GUILESS_MAIN(TreeRepositoryTest)

#include "tree_repository_tests.moc"
