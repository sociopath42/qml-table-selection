#include "personmodel.h"

PersonModel::PersonModel(QObject *parent)
    : QAbstractTableModel(parent)
{
    m_rows = {
        {false, "Alice Martin",   "Développeuse",    "Paris"},
        {false, "Bruno Petit",    "Architecte",      "Lyon"},
        {false, "Chloé Bernard",  "Testeuse",        "Nantes"},
        {false, "David Robert",   "Chef de projet",  "Toulouse"},
        {false, "Emma Richard",   "Designer UX",     "Bordeaux"},
        {false, "Félix Durand",   "DevOps",          "Lille"},
        {false, "Gaëlle Moreau",  "Data scientist",  "Rennes"},
        {false, "Hugo Laurent",   "Support",         "Grenoble"},
        {false, "Inès Simon",     "Product owner",   "Marseille"},
        {false, "Jules Michel",   "Stagiaire",       "Strasbourg"},
        {false, "Karim Lefebvre", "Développeur",     "Nice"},
        {false, "Léa Garcia",     "Scrum master",    "Montpellier"},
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
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};

    const Person &p = m_rows.at(index.row());
    switch (role) {
    case CheckedRole:
        return p.checked; // rôle "par ligne" : identique pour toutes les colonnes
    case Qt::DisplayRole:
        switch (index.column()) {
        case NameColumn: return p.name;
        case JobColumn:  return p.job;
        case CityColumn: return p.city;
        default:         return QString(); // colonne case à cocher : pas de texte
        }
    }
    return {};
}

bool PersonModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (role != CheckedRole || !checkIndex(index, CheckIndexOption::IndexIsValid))
        return false;

    Person &p = m_rows[index.row()];
    const bool checked = value.toBool();
    if (p.checked == checked)
        return false; // pas de changement => pas de signal => pas de boucle

    p.checked = checked;
    emit dataChanged(this->index(index.row(), 0),
                     this->index(index.row(), ColumnCount - 1), {CheckedRole});
    emit checkedCountChanged();
    return true;
}

void PersonModel::setAllChecked(bool checked)
{
    if (m_rows.isEmpty())
        return;
    bool changed = false;
    for (Person &p : m_rows) {
        changed |= (p.checked != checked);
        p.checked = checked;
    }
    if (!changed)
        return;
    emit dataChanged(index(0, 0), index(rowCount() - 1, ColumnCount - 1), {CheckedRole});
    emit checkedCountChanged();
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
    Qt::ItemFlags f = QAbstractTableModel::flags(index);
    if (index.isValid() && index.column() == CheckColumn)
        f |= Qt::ItemIsUserCheckable;
    return f;
}

QHash<int, QByteArray> PersonModel::roleNames() const
{
    QHash<int, QByteArray> names = QAbstractTableModel::roleNames();
    names.insert(CheckedRole, "checked");
    return names;
}

int PersonModel::checkedCount() const
{
    return int(std::count_if(m_rows.cbegin(), m_rows.cend(),
                             [](const Person &p) { return p.checked; }));
}
