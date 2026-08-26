#ifndef TREE_FILTER_PROXY_MODEL_H
#define TREE_FILTER_PROXY_MODEL_H

#include <QSortFilterProxyModel>
#include <QString>

class TreeFilterProxyModel final : public QSortFilterProxyModel
{
public:
    explicit TreeFilterProxyModel(QObject *parent = nullptr);

    void setNameFilter(QString filter);
    void setValueFilter(QString filter);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    static QString normalizeNumberText(QString text);

    QString mNameFilter;
    QString mValueFilter;
};

#endif // TREE_FILTER_PROXY_MODEL_H
