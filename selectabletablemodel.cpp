#include "selectabletablemodel.h"

#include <QSet>

#include <algorithm>

SelectableTableModel::SelectableTableModel(QObject *parent)
    : QAbstractTableModel(parent)
    , m_selection(new QItemSelectionModel(this, this))
{
    connect(m_selection, &QItemSelectionModel::selectionChanged,
            this, &SelectableTableModel::onSelectionChanged);
    // Sur un reset, QItemSelectionModel se vide sans émettre selectionChanged :
    // il faut notifier nous-mêmes. (La suppression d'une ligne cochée, elle,
    // passe par selectionChanged.)
    connect(this, &QAbstractItemModel::modelReset, this, &SelectableTableModel::checkedCountChanged);
}

bool SelectableTableModel::isRowChecked(int row) const
{
    return row >= 0 && row < rowCount() && m_selection->rowIntersectsSelection(row, {});
}

void SelectableTableModel::setRowChecked(int row, bool checked)
{
    if (row < 0 || row >= rowCount())
        return;
    // Si la ligne est déjà dans l'état demandé, QItemSelectionModel n'émet rien.
    m_selection->select(index(row, 0), (checked ? QItemSelectionModel::Select
                                                : QItemSelectionModel::Deselect)
                                           | QItemSelectionModel::Rows);
}

int SelectableTableModel::checkedCount() const
{
    QSet<int> rows;
    for (const QItemSelectionRange &range : m_selection->selection())
        for (int row = range.top(); row <= range.bottom(); ++row)
            rows.insert(row);
    return int(rows.size());
}

void SelectableTableModel::setAllChecked(bool checked)
{
    if (!checked) {
        m_selection->clearSelection();
        return;
    }
    if (rowCount() == 0 || columnCount() == 0)
        return;
    m_selection->select(QItemSelection(index(0, 0), index(rowCount() - 1, columnCount() - 1)),
                        QItemSelectionModel::Select);
}

QVariant SelectableTableModel::data(const QModelIndex &index, int role) const
{
    if (role == CheckedRole && index.isValid() && checkIndex(index))
        return isRowChecked(index.row());
    return {};
}

bool SelectableTableModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (role != CheckedRole || !index.isValid() || !checkIndex(index))
        return false;
    setRowChecked(index.row(), value.toBool());
    return true;
}

QHash<int, QByteArray> SelectableTableModel::roleNames() const
{
    QHash<int, QByteArray> names = QAbstractTableModel::roleNames();
    names.insert(CheckedRole, "checked");
    return names;
}

void SelectableTableModel::onSelectionChanged(const QItemSelection &selected,
                                              const QItemSelection &deselected)
{
    // Lignes touchées, triées puis regroupées en blocs contigus :
    // un selectAll() produit un seul dataChanged.
    QList<int> rows;
    for (const QItemSelection *sel : {&selected, &deselected})
        for (const QItemSelectionRange &range : *sel)
            if (range.isValid())
                for (int row = range.top(); row <= range.bottom(); ++row)
                    rows << row;
    if (rows.isEmpty())
        return;
    std::sort(rows.begin(), rows.end());
    rows.erase(std::unique(rows.begin(), rows.end()), rows.end());

    const int lastColumn = columnCount() - 1;
    int first = rows.first();
    for (int i = 1; i <= rows.size(); ++i) {
        if (i < rows.size() && rows[i] == rows[i - 1] + 1)
            continue;
        emit dataChanged(index(first, 0), index(rows[i - 1], lastColumn), {CheckedRole});
        if (i < rows.size())
            first = rows[i];
    }
    emit checkedCountChanged();
}
