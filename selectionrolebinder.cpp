#include "selectionrolebinder.h"

#include <QScopedValueRollback>
#include <QSet>

SelectionRoleBinder::SelectionRoleBinder(QObject *parent)
    : QObject(parent)
{
}

void SelectionRoleBinder::setSelectionModel(QItemSelectionModel *selectionModel)
{
    if (m_selection == selectionModel)
        return;

    for (const auto &c : std::as_const(m_selectionConnections))
        disconnect(c);
    m_selectionConnections.clear();

    m_selection = selectionModel;
    if (m_selection) {
        m_selectionConnections << connect(m_selection, &QItemSelectionModel::selectionChanged,
                                          this, &SelectionRoleBinder::onSelectionChanged)
                               << connect(m_selection, &QItemSelectionModel::modelChanged,
                                          this, &SelectionRoleBinder::attachModel);
    }
    attachModel();
    emit selectionModelChanged();
}

void SelectionRoleBinder::setRoleName(const QString &roleName)
{
    if (m_roleName == roleName)
        return;
    m_roleName = roleName;
    resolveRole();
    syncAll();
    emit roleNameChanged();
}

void SelectionRoleBinder::attachModel()
{
    for (const auto &c : std::as_const(m_modelConnections))
        disconnect(c);
    m_modelConnections.clear();

    m_model = m_selection ? m_selection->model() : nullptr;
    if (m_model) {
        auto resync = [this] { syncAll(); };
        m_modelConnections
            << connect(m_model, &QAbstractItemModel::dataChanged, this, &SelectionRoleBinder::onDataChanged)
            << connect(m_model, &QAbstractItemModel::modelReset, this, [this] { resolveRole(); syncAll(); })
            << connect(m_model, &QAbstractItemModel::rowsInserted, this, resync)
            << connect(m_model, &QAbstractItemModel::rowsMoved, this, resync)
            << connect(m_model, &QAbstractItemModel::layoutChanged, this, resync);
    }
    resolveRole();
    syncAll();
}

void SelectionRoleBinder::resolveRole()
{
    m_role = (m_model && !m_roleName.isEmpty())
                 ? m_model->roleNames().key(m_roleName.toUtf8(), -1)
                 : -1;
    if (m_model && !m_roleName.isEmpty() && m_role < 0)
        qWarning("SelectionRoleBinder: rôle \"%s\" inconnu du modèle", qPrintable(m_roleName));
}

// Sélection -> modèle
void SelectionRoleBinder::onSelectionChanged(const QItemSelection &selected,
                                             const QItemSelection &deselected)
{
    if (m_updating || !m_model || m_role < 0)
        return;
    QScopedValueRollback guard(m_updating, true);

    auto rowsOf = [](const QItemSelection &sel) {
        QSet<int> rows;
        for (const QItemSelectionRange &r : sel)
            for (int row = r.top(); row <= r.bottom(); ++row)
                rows.insert(row);
        return rows;
    };

    for (int row : rowsOf(deselected)) {
        // la ligne peut rester partiellement sélectionnée (autre colonne)
        if (!m_selection->rowIntersectsSelection(row, {}))
            m_model->setData(m_model->index(row, 0), false, m_role);
    }
    for (int row : rowsOf(selected))
        m_model->setData(m_model->index(row, 0), true, m_role);
}

// Modèle -> sélection
void SelectionRoleBinder::onDataChanged(const QModelIndex &topLeft, const QModelIndex &bottomRight,
                                        const QList<int> &roles)
{
    if (m_updating || topLeft.parent().isValid())
        return;
    if (!roles.isEmpty() && !roles.contains(m_role))
        return;
    syncSelectionFromModel(topLeft.row(), bottomRight.row());
}

void SelectionRoleBinder::syncAll()
{
    if (m_model)
        syncSelectionFromModel(0, m_model->rowCount() - 1);
}

void SelectionRoleBinder::syncSelectionFromModel(int firstRow, int lastRow)
{
    if (!m_selection || !m_model || m_role < 0 || firstRow > lastRow)
        return;

    const int lastColumn = m_model->columnCount() - 1;
    QItemSelection toSelect, toDeselect;

    // Regroupe les lignes consécutives dans le même état en une seule plage.
    auto flush = [&](QItemSelection &target, int from, int to) {
        if (from >= 0)
            target.select(m_model->index(from, 0), m_model->index(to, lastColumn));
    };
    int selStart = -1, deselStart = -1;
    for (int row = firstRow; row <= lastRow; ++row) {
        const bool wanted = m_model->index(row, 0).data(m_role).toBool();
        const bool isSelected = m_selection->isRowSelected(row, {});
        const bool mustSelect = wanted && !isSelected;
        const bool mustDeselect = !wanted && m_selection->rowIntersectsSelection(row, {});

        if (mustSelect && selStart < 0) selStart = row;
        if (!mustSelect && selStart >= 0) { flush(toSelect, selStart, row - 1); selStart = -1; }
        if (mustDeselect && deselStart < 0) deselStart = row;
        if (!mustDeselect && deselStart >= 0) { flush(toDeselect, deselStart, row - 1); deselStart = -1; }
    }
    flush(toSelect, selStart, lastRow);
    flush(toDeselect, deselStart, lastRow);

    QScopedValueRollback guard(m_updating, true);
    if (!toDeselect.isEmpty())
        m_selection->select(toDeselect, QItemSelectionModel::Deselect | QItemSelectionModel::Rows);
    if (!toSelect.isEmpty())
        m_selection->select(toSelect, QItemSelectionModel::Select | QItemSelectionModel::Rows);
}
