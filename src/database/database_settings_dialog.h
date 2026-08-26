#ifndef DATABASE_SETTINGS_DIALOG_H
#define DATABASE_SETTINGS_DIALOG_H

#include "database_manager.h"

#include <QDialog>

class QComboBox;
class QLineEdit;
class QSpinBox;

class DatabaseSettingsDialog : public QDialog
{
public:
    explicit DatabaseSettingsDialog(const DatabaseSettings &settings, QWidget *parent = nullptr);

    DatabaseSettings getSettings() const;

private:
    QComboBox *mDriverComboBox = nullptr;
    QLineEdit *mHostLineEdit = nullptr;
    QSpinBox *mPortSpinBox = nullptr;
    QLineEdit *mDatabaseLineEdit = nullptr;
    QLineEdit *mUserLineEdit = nullptr;
    QLineEdit *mPasswordLineEdit = nullptr;
};

#endif // DATABASE_SETTINGS_DIALOG_H
