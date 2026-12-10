#pragma once

#include <QAbstractTableModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

// Modèle de table classique : seule la donnée métier (dont le rôle "checked")
// vit ici. Il ne connaît PAS la sélection : c'est SelectionRoleBinder qui
// fait le lien avec un ItemSelectionModel.
class PersonModel : public QAbstractTableModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int checkedCount READ checkedCount NOTIFY checkedCountChanged)

public:
    enum Roles {
        CheckedRole = Qt::UserRole + 1,
    };
    Q_ENUM(Roles)

    enum Columns { CheckColumn = 0, NameColumn, JobColumn, CityColumn, ColumnCount };

    explicit PersonModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QHash<int, QByteArray> roleNames() const override;

    int checkedCount() const;

    // Active/désactive le rôle "checked" de toutes les lignes en UN SEUL dataChanged.
    Q_INVOKABLE void setAllChecked(bool checked);
    Q_INVOKABLE void selectAll() { setAllChecked(true); }
    Q_INVOKABLE void clearAll() { setAllChecked(false); }

signals:
    void checkedCountChanged();

private:
    struct Person {
        bool checked = false;
        QString name;
        QString job;
        QString city;
    };
    QList<Person> m_rows;
};
