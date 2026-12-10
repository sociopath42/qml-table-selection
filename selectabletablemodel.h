#pragma once

#include <QAbstractTableModel>
#include <QItemSelectionModel>
#include <QtQml/qqmlregistration.h>

// Classe de base de modèle de table dont l'état « coché » d'une ligne EST sa
// sélection dans un QItemSelectionModel possédé par le modèle.
//
// - Une seule source de vérité : aucune liste de booléens à maintenir, donc
//   rien à resynchroniser. Les insertions/suppressions de lignes sont suivies
//   automatiquement par QItemSelectionModel (index persistants).
// - Le rôle "checked" (CheckedRole) est lu dans la sélection (data) et écrit
//   dans la sélection (setData).
// - Toute modification de la sélection (clic dans la vue, code C++/QML...) est
//   republiée sous forme de dataChanged(CheckedRole) pour les lignes touchées,
//   regroupées en blocs contigus.
//
// Les classes dérivées implémentent leurs propres rôles et appellent la classe
// de base pour les autres (data, setData, roleNames), comme avec n'importe
// quelle classe de base Qt. Leurs rôles commencent à FirstCustomRole.
class SelectableTableModel : public QAbstractTableModel
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(QItemSelectionModel *selectionModel READ selectionModel CONSTANT)
    Q_PROPERTY(int checkedCount READ checkedCount NOTIFY checkedCountChanged)

public:
    enum Roles {
        CheckedRole = Qt::UserRole + 1,
        FirstCustomRole,
    };
    Q_ENUM(Roles)

    explicit SelectableTableModel(QObject *parent = nullptr);

    QItemSelectionModel *selectionModel() const { return m_selection; }

    // Une ligne est cochée si au moins une de ses cellules est sélectionnée.
    bool isRowChecked(int row) const;
    void setRowChecked(int row, bool checked);
    int checkedCount() const;

    // Coche / décoche toutes les lignes en UN SEUL changement de sélection.
    Q_INVOKABLE void setAllChecked(bool checked);
    Q_INVOKABLE void selectAll() { setAllChecked(true); }
    Q_INVOKABLE void clearAll() { setAllChecked(false); }

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    QHash<int, QByteArray> roleNames() const override;

signals:
    void checkedCountChanged();

private:
    void onSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected);

    QItemSelectionModel *m_selection;
};
