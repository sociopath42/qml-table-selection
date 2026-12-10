// Tests unitaires de SelectionRoleBinder (GoogleTest).
//
// Le binder est testé sans moteur QML : on l'instancie directement en C++
// avec un QItemSelectionModel et
//   - CheckModel : petit modèle de test qui permet de contrôler précisément
//     les signaux émis (dataChanged ciblé, reset, insertion, modifications
//     « silencieuses ») et de compter les appels à setData ;
//   - PersonModel : le vrai modèle du démonstrateur (tests d'intégration).

#include "selectionrolebinder.h"
#include "personmodel.h"

#include <QAbstractTableModel>
#include <QCoreApplication>
#include <QItemSelectionModel>
#include <QStandardItemModel>

#include <gtest/gtest.h>

#include <algorithm>
#include <memory>

namespace {

// ---------------------------------------------------------------------------
// Modèle de test
// ---------------------------------------------------------------------------
class CheckModel : public QAbstractTableModel
{
public:
    enum Roles { CheckedRole = Qt::UserRole + 1, OtherRole };
    static constexpr int Columns = 3;

    explicit CheckModel(QList<bool> rows = {}) : m_rows(std::move(rows)) {}

    int rowCount(const QModelIndex &parent = {}) const override
    { return parent.isValid() ? 0 : int(m_rows.size()); }
    int columnCount(const QModelIndex &parent = {}) const override
    { return parent.isValid() ? 0 : Columns; }

    QVariant data(const QModelIndex &index, int role) const override
    {
        if (!index.isValid())
            return {};
        if (role == CheckedRole)
            return m_rows.at(index.row());
        if (role == Qt::DisplayRole)
            return QStringLiteral("r%1c%2").arg(index.row()).arg(index.column());
        return {};
    }

    bool setData(const QModelIndex &index, const QVariant &value, int role) override
    {
        if (role != CheckedRole || !index.isValid())
            return false;
        ++setDataCalls;
        if (m_rows[index.row()] == value.toBool())
            return false;
        m_rows[index.row()] = value.toBool();
        emit dataChanged(this->index(index.row(), 0),
                         this->index(index.row(), Columns - 1), {CheckedRole});
        return true;
    }

    QHash<int, QByteArray> roleNames() const override
    {
        auto names = QAbstractTableModel::roleNames();
        names.insert(CheckedRole, "checked");
        names.insert(OtherRole, "other");
        return names;
    }

    // Outils de test --------------------------------------------------------
    bool isChecked(int row) const { return m_rows.at(row); }
    void setSilently(int row, bool checked) { m_rows[row] = checked; }
    void notify(int first, int last, const QList<int> &roles)
    {
        emit dataChanged(index(first, 0), index(last, Columns - 1), roles);
    }
    void resetTo(const QList<bool> &rows)
    {
        beginResetModel();
        m_rows = rows;
        endResetModel();
    }
    void insertAt(int pos, const QList<bool> &rows)
    {
        beginInsertRows({}, pos, pos + int(rows.size()) - 1);
        for (int i = 0; i < rows.size(); ++i)
            m_rows.insert(pos + i, rows.at(i));
        endInsertRows();
    }

    int setDataCalls = 0;

private:
    QList<bool> m_rows;
};

// ---------------------------------------------------------------------------
// Utilitaires
// ---------------------------------------------------------------------------

// Lignes entièrement sélectionnées (toutes les colonnes), triées.
QList<int> fullySelectedRows(const QItemSelectionModel &sel)
{
    QList<int> rows;
    for (const QModelIndex &idx : sel.selectedRows(0))
        rows << idx.row();
    std::sort(rows.begin(), rows.end());
    return rows;
}

// Lignes ayant au moins une cellule sélectionnée, triées.
QList<int> touchedRows(const QItemSelectionModel &sel)
{
    QList<int> rows;
    const QAbstractItemModel *m = sel.model();
    for (int r = 0; r < m->rowCount(); ++r)
        if (sel.rowIntersectsSelection(r, {}))
            rows << r;
    return rows;
}

QList<int> checkedRows(const QAbstractItemModel &model, int role)
{
    QList<int> rows;
    for (int r = 0; r < model.rowCount(); ++r)
        if (model.index(r, 0).data(role).toBool())
            rows << r;
    return rows;
}

// Capture des qWarning() émis pendant la durée de vie de l'objet.
class WarningCatcher
{
public:
    WarningCatcher() { s_messages.clear(); m_previous = qInstallMessageHandler(&handler); }
    ~WarningCatcher() { qInstallMessageHandler(m_previous); }
    const QStringList &messages() const { return s_messages; }

private:
    static void handler(QtMsgType type, const QMessageLogContext &, const QString &msg)
    {
        if (type == QtWarningMsg)
            s_messages << msg;
    }
    static inline QStringList s_messages;
    QtMessageHandler m_previous = nullptr;
};

constexpr auto SelectRows = QItemSelectionModel::Select | QItemSelectionModel::Rows;
constexpr auto DeselectRows = QItemSelectionModel::Deselect | QItemSelectionModel::Rows;
constexpr auto ToggleRows = QItemSelectionModel::Toggle | QItemSelectionModel::Rows;

// ---------------------------------------------------------------------------
// Fixture : modèle de 6 lignes décochées, binder sur le rôle "checked"
// ---------------------------------------------------------------------------
class SelectionRoleBinderTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        binder.setRoleName(QStringLiteral("checked"));
        binder.setSelectionModel(&selection);
        model.setDataCalls = 0;
    }

    CheckModel model{{false, false, false, false, false, false}};
    QItemSelectionModel selection{&model};
    SelectionRoleBinder binder; // détruit en premier (déclaré en dernier)
};

} // namespace

// ===========================================================================
// Propriétés et signaux de notification
// ===========================================================================

TEST(SelectionRoleBinderProperties, DefaultsAreEmpty)
{
    SelectionRoleBinder binder;
    EXPECT_EQ(binder.selectionModel(), nullptr);
    EXPECT_TRUE(binder.roleName().isEmpty());
}

TEST(SelectionRoleBinderProperties, NotifySignalsEmittedOnlyOnRealChange)
{
    CheckModel model{{false}};
    QItemSelectionModel selection(&model);
    SelectionRoleBinder binder;

    int selectionModelChanged = 0, roleNameChanged = 0;
    QObject::connect(&binder, &SelectionRoleBinder::selectionModelChanged,
                     [&] { ++selectionModelChanged; });
    QObject::connect(&binder, &SelectionRoleBinder::roleNameChanged,
                     [&] { ++roleNameChanged; });

    binder.setSelectionModel(&selection);
    binder.setSelectionModel(&selection);
    binder.setRoleName("checked");
    binder.setRoleName("checked");

    EXPECT_EQ(binder.selectionModel(), &selection);
    EXPECT_EQ(binder.roleName(), "checked");
    EXPECT_EQ(selectionModelChanged, 1);
    EXPECT_EQ(roleNameChanged, 1);
}

TEST(SelectionRoleBinderProperties, WorksWithoutSelectionModel)
{
    SelectionRoleBinder binder;
    binder.setRoleName("checked"); // ne doit pas planter
    binder.setSelectionModel(nullptr);
    SUCCEED();
}

// ===========================================================================
// Synchronisation initiale
// ===========================================================================

TEST(SelectionRoleBinderInitialSync, SelectsCheckedRowsWhenSelectionModelIsSet)
{
    CheckModel model{{true, false, true, true, false}};
    QItemSelectionModel selection(&model);
    SelectionRoleBinder binder;
    binder.setRoleName("checked");
    binder.setSelectionModel(&selection);

    EXPECT_EQ(fullySelectedRows(selection), (QList<int>{0, 2, 3}));
}

TEST(SelectionRoleBinderInitialSync, SelectsCheckedRowsWhenRoleNameIsSetLast)
{
    CheckModel model{{false, true, false, true}};
    QItemSelectionModel selection(&model);
    SelectionRoleBinder binder;
    binder.setSelectionModel(&selection);
    EXPECT_FALSE(selection.hasSelection()); // pas encore de rôle

    binder.setRoleName("checked");
    EXPECT_EQ(fullySelectedRows(selection), (QList<int>{1, 3}));
}

TEST(SelectionRoleBinderInitialSync, DeselectsRowsThatAreNotChecked)
{
    CheckModel model{{false, true, false}};
    QItemSelectionModel selection(&model);
    selection.select(model.index(0, 0), SelectRows); // sélection préexistante
    selection.select(model.index(2, 1), QItemSelectionModel::Select);

    SelectionRoleBinder binder;
    binder.setRoleName("checked");
    binder.setSelectionModel(&selection);

    // C'est le modèle qui fait foi lors de l'attachement
    EXPECT_EQ(touchedRows(selection), (QList<int>{1}));
    EXPECT_EQ(fullySelectedRows(selection), (QList<int>{1}));
}

TEST(SelectionRoleBinderInitialSync, UnknownRoleWarnsAndDoesNothing)
{
    CheckModel model{{true, true}};
    QItemSelectionModel selection(&model);
    SelectionRoleBinder binder;

    WarningCatcher warnings;
    binder.setRoleName("doesNotExist");
    binder.setSelectionModel(&selection);

    ASSERT_FALSE(warnings.messages().isEmpty());
    EXPECT_TRUE(warnings.messages().constFirst().contains("doesNotExist"));
    EXPECT_FALSE(selection.hasSelection());

    // et la sélection ne modifie pas le modèle
    selection.select(model.index(0, 0), DeselectRows);
    selection.select(model.index(0, 0), SelectRows);
    EXPECT_EQ(model.setDataCalls, 0);
}

TEST(SelectionRoleBinderInitialSync, WorksWithQStandardItemModelAndCustomRoleNames)
{
    QStandardItemModel model(3, 2);
    const int role = Qt::UserRole + 42;
    model.setItemRoleNames({{Qt::DisplayRole, "display"}, {role, "selectedFlag"}});
    model.setData(model.index(1, 0), true, role);

    QItemSelectionModel selection(&model);
    SelectionRoleBinder binder;
    binder.setRoleName("selectedFlag");
    binder.setSelectionModel(&selection);
    EXPECT_EQ(fullySelectedRows(selection), (QList<int>{1}));

    selection.select(model.index(2, 1), SelectRows);
    EXPECT_TRUE(model.index(2, 0).data(role).toBool());
}

// ===========================================================================
// Sélection -> rôle
// ===========================================================================

TEST_F(SelectionRoleBinderTest, SelectingARowChecksIt)
{
    selection.select(model.index(2, 0), SelectRows);
    EXPECT_EQ(checkedRows(model, CheckModel::CheckedRole), (QList<int>{2}));
}

TEST_F(SelectionRoleBinderTest, DeselectingARowUnchecksIt)
{
    selection.select(model.index(2, 0), SelectRows);
    selection.select(model.index(2, 0), DeselectRows);
    EXPECT_TRUE(checkedRows(model, CheckModel::CheckedRole).isEmpty());
}

TEST_F(SelectionRoleBinderTest, ToggleLikeAClickTogglesTheRole)
{
    // ce que fait le TapHandler du QML
    selection.setCurrentIndex(model.index(3, 1), ToggleRows);
    EXPECT_TRUE(model.isChecked(3));
    selection.setCurrentIndex(model.index(3, 1), ToggleRows);
    EXPECT_FALSE(model.isChecked(3));
}

TEST_F(SelectionRoleBinderTest, SelectingSeveralRangesChecksEveryRow)
{
    QItemSelection sel;
    sel.select(model.index(0, 0), model.index(1, CheckModel::Columns - 1));
    sel.select(model.index(4, 0), model.index(5, CheckModel::Columns - 1));
    selection.select(sel, QItemSelectionModel::Select);

    EXPECT_EQ(checkedRows(model, CheckModel::CheckedRole), (QList<int>{0, 1, 4, 5}));
}

TEST_F(SelectionRoleBinderTest, ClearSelectionUnchecksEverything)
{
    selection.select(model.index(1, 0), SelectRows);
    selection.select(model.index(4, 0), SelectRows);
    selection.clearSelection();
    EXPECT_TRUE(checkedRows(model, CheckModel::CheckedRole).isEmpty());
}

TEST_F(SelectionRoleBinderTest, SelectingASingleCellChecksTheRow)
{
    selection.select(model.index(1, 2), QItemSelectionModel::Select);
    EXPECT_TRUE(model.isChecked(1));
}

TEST_F(SelectionRoleBinderTest, RowStaysCheckedWhileOneOfItsCellsIsSelected)
{
    selection.select(model.index(1, 0), QItemSelectionModel::Select);
    selection.select(model.index(1, 2), QItemSelectionModel::Select);
    selection.select(model.index(1, 0), QItemSelectionModel::Deselect);
    EXPECT_TRUE(model.isChecked(1)); // la cellule (1,2) est encore sélectionnée

    selection.select(model.index(1, 2), QItemSelectionModel::Deselect);
    EXPECT_FALSE(model.isChecked(1));
}

TEST_F(SelectionRoleBinderTest, OneSetDataPerChangedRowAndNoFeedbackLoop)
{
    QItemSelection sel(model.index(0, 0), model.index(2, CheckModel::Columns - 1));
    selection.select(sel, QItemSelectionModel::Select);

    EXPECT_EQ(model.setDataCalls, 3); // une écriture par ligne, pas de ping-pong
    EXPECT_EQ(fullySelectedRows(selection), (QList<int>{0, 1, 2}));
}

// ===========================================================================
// Rôle -> sélection
// ===========================================================================

TEST_F(SelectionRoleBinderTest, CheckingARowSelectsTheWholeRow)
{
    model.setData(model.index(4, 0), true, CheckModel::CheckedRole);
    EXPECT_EQ(fullySelectedRows(selection), (QList<int>{4}));
}

TEST_F(SelectionRoleBinderTest, UncheckingARowDeselectsIt)
{
    model.setData(model.index(4, 0), true, CheckModel::CheckedRole);
    model.setData(model.index(4, 0), false, CheckModel::CheckedRole);
    EXPECT_FALSE(selection.hasSelection());
}

TEST_F(SelectionRoleBinderTest, CheckingAPartiallySelectedRowSelectsAllItsCells)
{
    // sélection d'une seule cellule => la ligne est cochée mais pas entièrement sélectionnée
    selection.select(model.index(2, 1), QItemSelectionModel::Select); // => coche la ligne
    ASSERT_TRUE(model.isChecked(2));
    ASSERT_FALSE(selection.isRowSelected(2, {}));

    model.notify(2, 2, {CheckModel::CheckedRole});
    EXPECT_TRUE(selection.isRowSelected(2, {}));
}

TEST_F(SelectionRoleBinderTest, ModelChangeDoesNotWriteBackToTheModel)
{
    model.setData(model.index(1, 0), true, CheckModel::CheckedRole);
    EXPECT_EQ(model.setDataCalls, 1); // seulement notre appel, pas celui du binder
}

TEST_F(SelectionRoleBinderTest, BulkChangeIsAppliedWithOneSelectionChangePerContiguousBlock)
{
    for (int r : {0, 1, 2, 4, 5})
        model.setSilently(r, true);

    QList<QItemSelection> emitted;
    QObject::connect(&selection, &QItemSelectionModel::selectionChanged,
                     [&](const QItemSelection &selected, const QItemSelection &) {
                         emitted << selected;
                     });

    model.notify(0, 5, {CheckModel::CheckedRole});

    ASSERT_EQ(emitted.size(), 1);             // un seul select()
    EXPECT_EQ(emitted.first().size(), 2);     // deux plages : 0-2 et 4-5
    EXPECT_EQ(fullySelectedRows(selection), (QList<int>{0, 1, 2, 4, 5}));
}

TEST_F(SelectionRoleBinderTest, DataChangedWithEmptyRoleListIsHandled)
{
    model.setSilently(3, true);
    model.notify(3, 3, {}); // liste vide = « tous les rôles »
    EXPECT_EQ(fullySelectedRows(selection), (QList<int>{3}));
}

TEST_F(SelectionRoleBinderTest, DataChangedForAnotherRoleIsIgnored)
{
    model.setSilently(3, true);
    model.notify(3, 3, {Qt::DisplayRole, CheckModel::OtherRole});
    EXPECT_FALSE(selection.hasSelection());
}

TEST_F(SelectionRoleBinderTest, ModelResetResynchronizes)
{
    selection.select(model.index(0, 0), SelectRows);
    model.resetTo({false, true, false, true});
    // un reset vide la sélection (QItemSelectionModel) puis le binder resynchronise
    EXPECT_EQ(fullySelectedRows(selection), (QList<int>{1, 3}));
}

TEST_F(SelectionRoleBinderTest, InsertedCheckedRowsAreSelected)
{
    selection.select(model.index(0, 0), SelectRows); // ligne 0 cochée
    model.insertAt(1, {true, false, true});

    EXPECT_EQ(checkedRows(model, CheckModel::CheckedRole), (QList<int>{0, 1, 3}));
    EXPECT_EQ(fullySelectedRows(selection), (QList<int>{0, 1, 3}));
}

// ===========================================================================
// Changement / destruction des objets liés
// ===========================================================================

TEST_F(SelectionRoleBinderTest, OldSelectionModelIsDisconnected)
{
    QItemSelectionModel other(&model);
    binder.setSelectionModel(&other);

    selection.select(model.index(5, 0), SelectRows); // ancienne sélection
    EXPECT_FALSE(model.isChecked(5));

    other.select(model.index(5, 0), SelectRows);     // nouvelle sélection
    EXPECT_TRUE(model.isChecked(5));
}

TEST_F(SelectionRoleBinderTest, FollowsTheSelectionModelWhenItsModelChanges)
{
    CheckModel second{{false, true}};
    selection.setModel(&second);

    EXPECT_EQ(fullySelectedRows(selection), (QList<int>{1}));

    selection.select(second.index(0, 0), SelectRows);
    EXPECT_TRUE(second.isChecked(0));

    model.setData(model.index(2, 0), true, CheckModel::CheckedRole); // ancien modèle
    EXPECT_EQ(fullySelectedRows(selection), (QList<int>{0, 1}));
    selection.setModel(nullptr); // avant destruction de "second"
}

TEST(SelectionRoleBinderLifetime, SelectionModelDestroyedFirst)
{
    CheckModel model{{false, false}};
    auto selection = std::make_unique<QItemSelectionModel>(&model);
    SelectionRoleBinder binder;
    binder.setRoleName("checked");
    binder.setSelectionModel(selection.get());

    selection.reset();
    EXPECT_EQ(binder.selectionModel(), nullptr);
    model.setData(model.index(0, 0), true, CheckModel::CheckedRole); // pas de crash
    model.resetTo({true});
    SUCCEED();
}

// ===========================================================================
// Intégration avec le vrai modèle du démonstrateur
// ===========================================================================

class PersonModelIntegration : public ::testing::Test
{
protected:
    void SetUp() override
    {
        binder.setRoleName("checked");
        binder.setSelectionModel(&selection);
        QObject::connect(&selection, &QItemSelectionModel::selectionChanged,
                         [this](const QItemSelection &s, const QItemSelection &d) {
                             ++selectionChangedCount;
                             lastSelected = s;
                             lastDeselected = d;
                         });
    }

    PersonModel model;
    QItemSelectionModel selection{&model};
    SelectionRoleBinder binder;
    int selectionChangedCount = 0;
    QItemSelection lastSelected, lastDeselected;
};

TEST_F(PersonModelIntegration, SelectAllSelectsEveryRowInOneRange)
{
    model.selectAll();

    EXPECT_EQ(model.checkedCount(), model.rowCount());
    EXPECT_EQ(selection.selectedRows(0).size(), model.rowCount());
    EXPECT_EQ(selectionChangedCount, 1);
    EXPECT_EQ(lastSelected.size(), 1); // une seule plage pour toutes les lignes
}

TEST_F(PersonModelIntegration, ClearAllDeselectsEverything)
{
    model.selectAll();
    model.clearAll();

    EXPECT_EQ(model.checkedCount(), 0);
    EXPECT_FALSE(selection.hasSelection());
    EXPECT_EQ(selectionChangedCount, 2);
}

TEST_F(PersonModelIntegration, UncheckOneRowAfterSelectAll)
{
    model.selectAll();
    model.setData(model.index(2, PersonModel::CheckColumn), false, PersonModel::CheckedRole);

    EXPECT_EQ(model.checkedCount(), model.rowCount() - 1);
    EXPECT_FALSE(selection.rowIntersectsSelection(2, {}));
    EXPECT_EQ(selection.selectedRows(0).size(), model.rowCount() - 1);
}

TEST_F(PersonModelIntegration, ClickOnRowUpdatesCheckedCount)
{
    int countChanged = 0;
    QObject::connect(&model, &PersonModel::checkedCountChanged, [&] { ++countChanged; });

    selection.setCurrentIndex(model.index(5, PersonModel::CityColumn), ToggleRows);

    EXPECT_TRUE(model.index(5, 0).data(PersonModel::CheckedRole).toBool());
    EXPECT_EQ(model.checkedCount(), 1);
    EXPECT_EQ(countChanged, 1);
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
