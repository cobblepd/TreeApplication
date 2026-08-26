#include "tree_filter_proxy_model.h"

#include "model/tree_model.h"

#include <utility>

TreeFilterProxyModel::TreeFilterProxyModel(QObject *parent) : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
    setRecursiveFilteringEnabled(true);
}

void TreeFilterProxyModel::setNameFilter(QString filter)
{
    if (mNameFilter == filter)
    {
        return;
    }

#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
#endif
    mNameFilter = std::move(filter);
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    endFilterChange(Direction::Rows);
#else
    invalidateFilter();
#endif
}

void TreeFilterProxyModel::setValueFilter(QString filter)
{
    filter = normalizeNumberText(std::move(filter));
    if (mValueFilter == filter)
    {
        return;
    }

#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
#endif
    mValueFilter = std::move(filter);
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    endFilterChange(Direction::Rows);
#else
    invalidateFilter();
#endif
}

bool TreeFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    if (mNameFilter.isEmpty() && mValueFilter.isEmpty())
    {
        return true;
    }

    const QModelIndex nameIndex = sourceModel()->index(sourceRow, 0, sourceParent);
    const QVariant numericValue = sourceModel()->data(nameIndex, TreeModel::numericValueRole);
    if (!numericValue.isValid())
    {
        return false;
    }

    const QString name = sourceModel()->data(nameIndex, Qt::DisplayRole).toString();
    const bool nameMatches
        = mNameFilter.isEmpty() || name.contains(mNameFilter, Qt::CaseInsensitive);
    const QString value = QString::number(numericValue.toDouble(), 'g', 15);
    const bool valueMatches = mValueFilter.isEmpty() || value.contains(mValueFilter);
    return nameMatches && valueMatches;
}

QString TreeFilterProxyModel::normalizeNumberText(QString text)
{
    text = text.trimmed();
    text.replace(',', '.');
    text.remove(' ');
    text.remove(QChar::Nbsp);
    return text;
}
