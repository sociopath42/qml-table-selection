#pragma once

#include <QObject>
#include <QItemSelectionModel>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

// Petit objet générique (aucune sous-classe du framework) qui maintient
// synchronisés, dans les deux sens :
//   - les lignes sélectionnées d'un QItemSelectionModel (ItemSelectionModel en QML)
//   - un rôle booléen du modèle (désigné par son nom, ex. "checked")
//
// sélection -> rôle : selectionChanged  => model->setData(row, bool, role)
// rôle -> sélection : dataChanged / modelReset / rowsInserted...
//                     => selectionModel->select(QItemSelection, Select|Rows)
//
// Les mises à jour en masse (ex. selectAll() du modèle) sont regroupées en
// plages contiguës : un seul select() pour N lignes.
class SelectionRoleBinder : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QItemSelectionModel *selectionModel READ selectionModel WRITE setSelectionModel NOTIFY selectionModelChanged)
    Q_PROPERTY(QString roleName READ roleName WRITE setRoleName NOTIFY roleNameChanged)

public:
    explicit SelectionRoleBinder(QObject *parent = nullptr);

    QItemSelectionModel *selectionModel() const { return m_selection; }
    void setSelectionModel(QItemSelectionModel *selectionModel);

    QString roleName() const { return m_roleName; }
    void setRoleName(const QString &roleName);

signals:
    void selectionModelChanged();
    void roleNameChanged();

private:
    void attachModel();
    void resolveRole();
    void onSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected);
    void onDataChanged(const QModelIndex &topLeft, const QModelIndex &bottomRight,
                       const QList<int> &roles);
    void syncSelectionFromModel(int firstRow, int lastRow);
    void syncAll();

    QPointer<QItemSelectionModel> m_selection;
    QPointer<QAbstractItemModel> m_model;
    QString m_roleName;
    int m_role = -1;
    bool m_updating = false;
    QList<QMetaObject::Connection> m_selectionConnections;
    QList<QMetaObject::Connection> m_modelConnections;
};
