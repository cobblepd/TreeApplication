#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include <QSqlDatabase>
#include <QString>

struct DatabaseSettings
{
    QString driver = QStringLiteral("QPSQL");
    QString host = QStringLiteral("localhost");
    int port = 5432;
    QString databaseName = QStringLiteral("tree_application");
    QString userName = QStringLiteral("postgres");
    QString password;
};

class DatabaseManager
{
public:
    DatabaseManager();
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    bool open(const DatabaseSettings &settings, QString *errorMessage = nullptr);
    bool isOpen() const;
    QSqlDatabase getDatabase() const;
    const DatabaseSettings &getSettings() const;

private:
    void close();

    QString mConnectionName;
    QSqlDatabase mDatabase;
    DatabaseSettings mSettings;
};

#endif // DATABASE_MANAGER_H
