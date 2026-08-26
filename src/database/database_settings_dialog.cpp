#include "database_settings_dialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QVBoxLayout>

DatabaseSettingsDialog::DatabaseSettingsDialog(const DatabaseSettings &settings, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Подключение к базе данных"));
    setModal(true);

    mDriverComboBox = new QComboBox(this);
    mDriverComboBox->addItem(tr("PostgreSQL"), QStringLiteral("QPSQL"));
    mDriverComboBox->addItem(tr("MySQL / MariaDB"), QStringLiteral("QMYSQL"));

    const int driverIndex = mDriverComboBox->findData(settings.driver);
    if (driverIndex >= 0)
    {
        mDriverComboBox->setCurrentIndex(driverIndex);
    }

    mHostLineEdit = new QLineEdit(settings.host, this);
    mPortSpinBox = new QSpinBox(this);
    mPortSpinBox->setRange(1, 65535);
    mPortSpinBox->setValue(settings.port);
    mDatabaseLineEdit = new QLineEdit(settings.databaseName, this);
    mUserLineEdit = new QLineEdit(settings.userName, this);
    mPasswordLineEdit = new QLineEdit(settings.password, this);
    mPasswordLineEdit->setEchoMode(QLineEdit::Password);

    auto *formLayout = new QFormLayout;
    formLayout->addRow(tr("СУБД:"), mDriverComboBox);
    formLayout->addRow(tr("Сервер:"), mHostLineEdit);
    formLayout->addRow(tr("Порт:"), mPortSpinBox);
    formLayout->addRow(tr("База данных:"), mDatabaseLineEdit);
    formLayout->addRow(tr("Пользователь:"), mUserLineEdit);
    formLayout->addRow(tr("Пароль:"), mPasswordLineEdit);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(buttons);
}

DatabaseSettings DatabaseSettingsDialog::getSettings() const
{
    DatabaseSettings settings;
    settings.driver = mDriverComboBox->currentData().toString();
    settings.host = mHostLineEdit->text().trimmed();
    settings.port = mPortSpinBox->value();
    settings.databaseName = mDatabaseLineEdit->text().trimmed();
    settings.userName = mUserLineEdit->text().trimmed();
    settings.password = mPasswordLineEdit->text();
    return settings;
}
