#include "database_manager.h"

#include <QSqlError>
#include <QStringList>

DatabaseManager::DatabaseManager() : mConnectionName(QStringLiteral("treeApplicationDatabase"))
{
}

DatabaseManager::~DatabaseManager()
{
    close();
}

bool DatabaseManager::open(const DatabaseSettings &settings, QString *errorMessage)
{
    if (errorMessage)
    {
        errorMessage->clear();
    }

    if (!QSqlDatabase::isDriverAvailable(settings.driver))
    {
        if (errorMessage)
        {
            *errorMessage
                = QStringLiteral("Драйвер %1 не найден. Доступные драйверы: %2")
                      .arg(settings.driver, QSqlDatabase::drivers().join(QStringLiteral(", ")));
        }
        return false;
    }

    if (mDatabase.isValid() && mDatabase.driverName() != settings.driver)
    {
        close();
    }
    if (!mDatabase.isValid())
    {
        mDatabase = QSqlDatabase::addDatabase(settings.driver, mConnectionName);
    }
    else
    {
        mDatabase.close();
    }

    mDatabase.setHostName(settings.host);
    mDatabase.setPort(settings.port);
    mDatabase.setDatabaseName(settings.databaseName);
    mDatabase.setUserName(settings.userName);
    mDatabase.setPassword(settings.password);
    mSettings = settings;

    if (!mDatabase.open())
    {
        if (errorMessage)
        {
            *errorMessage = mDatabase.lastError().text();
        }
        return false;
    }
    return true;
}

bool DatabaseManager::isOpen() const
{
    return mDatabase.isValid() && mDatabase.isOpen();
}

QSqlDatabase DatabaseManager::getDatabase() const
{
    return mDatabase;
}

const DatabaseSettings &DatabaseManager::getSettings() const
{
    return mSettings;
}

void DatabaseManager::close()
{
    if (!mDatabase.isValid())
    {
        return;
    }

    mDatabase.close();
    mDatabase = QSqlDatabase{};
    QSqlDatabase::removeDatabase(mConnectionName);
}
