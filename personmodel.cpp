#include "personmodel.h"

PersonModel::PersonModel(QObject *parent)
    : SelectableTableModel(parent)
{
    m_rows = {
        {"Alice Martin",   "Développeuse",    "Paris"},
        {"Bruno Petit",    "Architecte",      "Lyon"},
        {"Chloé Bernard",  "Testeuse",        "Nantes"},
        {"David Robert",   "Chef de projet",  "Toulouse"},
        {"Emma Richard",   "Designer UX",     "Bordeaux"},
        {"Félix Durand",   "DevOps",          "Lille"},
        {"Gaëlle Moreau",  "Data scientist",  "Rennes"},
        {"Hugo Laurent",   "Support",         "Grenoble"},
        {"Inès Simon",     "Product owner",   "Marseille"},
        {"Jules Michel",   "Stagiaire",       "Strasbourg"},
        {"Karim Lefebvre", "Développeur",     "Nice"},
        {"Léa Garcia",     "Scrum master",    "Montpellier"},
    };
}

int PersonModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

int PersonModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant PersonModel::data(const QModelIndex &index, int role) const
{
    if (role != Qt::DisplayRole || !index.isValid() || !checkIndex(index))
        return SelectableTableModel::data(index, role); // rôle "checked"

    const Person &p = m_rows.at(index.row());
    switch (index.column()) {
    case NameColumn: return p.name;
    case JobColumn:  return p.job;
    case CityColumn: return p.city;
    default:         return QString(); // colonne case à cocher : pas de texte
    }
}

QVariant PersonModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole)
        return {};
    if (orientation == Qt::Vertical)
        return section + 1;
    switch (section) {
    case CheckColumn: return QStringLiteral("✓");
    case NameColumn:  return tr("Nom");
    case JobColumn:   return tr("Poste");
    case CityColumn:  return tr("Ville");
    }
    return {};
}

Qt::ItemFlags PersonModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags f = SelectableTableModel::flags(index);
    if (index.isValid() && index.column() == CheckColumn)
        f |= Qt::ItemIsUserCheckable;
    return f;
}
