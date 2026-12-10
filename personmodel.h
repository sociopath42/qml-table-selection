#pragma once

#include "selectabletablemodel.h"

#include <QList>

// Modèle métier : il ne gère que ses données. Le rôle "checked", la sélection
// et selectAll()/clearAll() sont hérités de SelectableTableModel.
class PersonModel : public SelectableTableModel
{
    Q_OBJECT
    QML_ELEMENT

public:
    enum Columns { CheckColumn = 0, NameColumn, JobColumn, CityColumn, ColumnCount };

    explicit PersonModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;

private:
    struct Person {
        QString name;
        QString job;
        QString city;
    };
    QList<Person> m_rows;
};
