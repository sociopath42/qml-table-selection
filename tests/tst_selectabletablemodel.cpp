// Tests unitaires de SelectableTableModel (GoogleTest).
//
// - TestModel : dérivée minimale (3 colonnes, une chaîne par ligne) qui permet
//   d'insérer, supprimer et réinitialiser des lignes ;
// - PersonModel : le modèle du démonstrateur (tests d'intégration).
//
// Chaque fixture attache un QAbstractItemModelTester (Qt Test) : toute violation
// du contrat QAbstractItemModel produit un qWarning, et le test échoue alors
// dans TearDown().

#include "selectabletablemodel.h"
#include "personmodel.h"

#include <QAbstractItemModelTester>
#include <QGuiApplication>

#include <gtest/gtest.h>

#include <memory>

namespace {

// ---------------------------------------------------------------------------
// Dérivée de test
// ---------------------------------------------------------------------------
class TestModel : public SelectableTableModel
{
public:
    static constexpr int Columns = 3;
    enum { NameRole = FirstCustomRole };

    explicit TestModel(int rows = 0)
    {
        for (int i = 0; i < rows; ++i)
            m_rows << QStringLiteral("row%1").arg(i);
    }

    int rowCount(const QModelIndex &parent = {}) const override
    { return parent.isValid() ? 0 : int(m_rows.size()); }
    int columnCount(const QModelIndex &parent = {}) const override
    { return parent.isValid() ? 0 : Columns; }

    QVariant data(const QModelIndex &index, int role) const override
    {
        if ((role == Qt::DisplayRole || role == NameRole) && index.isValid())
            return m_rows.at(index.row());
        return SelectableTableModel::data(index, role);
    }

    QHash<int, QByteArray> roleNames() const override
    {
        auto names = SelectableTableModel::roleNames();
        names.insert(NameRole, "name");
        return names;
    }

    void insertAt(int pos, const QStringList &rows)
    {
        beginInsertRows({}, pos, pos + int(rows.size()) - 1);
        for (int i = 0; i < rows.size(); ++i)
            m_rows.insert(pos + i, rows.at(i));
        endInsertRows();
    }
    void removeAt(int pos, int count = 1)
    {
        beginRemoveRows({}, pos, pos + count - 1);
        m_rows.remove(pos, count);
        endRemoveRows();
    }
    void resetTo(int rows)
    {
        beginResetModel();
        m_rows.clear();
        for (int i = 0; i < rows; ++i)
            m_rows << QStringLiteral("new%1").arg(i);
        endResetModel();
    }
    QString name(int row) const { return m_rows.at(row); }

private:
    QStringList m_rows;
};

// ---------------------------------------------------------------------------
// Utilitaires
// ---------------------------------------------------------------------------

// Capture des qWarning() (QAbstractItemModelTester les utilise).
class WarningCatcher
{
public:
    WarningCatcher() { s_messages.clear(); m_previous = qInstallMessageHandler(&handler); }
    ~WarningCatcher() { qInstallMessageHandler(m_previous); }
    const QStringList &messages() const { return s_messages; }

private:
    static void handler(QtMsgType type, const QMessageLogContext &, const QString &msg)
    {
        if (type == QtWarningMsg || type == QtCriticalMsg)
            s_messages << msg;
    }
    static inline QStringList s_messages;
    QtMessageHandler m_previous = nullptr;
};

struct DataChange { int first; int last; QList<int> roles; };

// Enregistre dataChanged / checkedCountChanged / selectionChanged.
class SignalRecorder
{
public:
    explicit SignalRecorder(SelectableTableModel &model)
    {
        QObject::connect(&model, &QAbstractItemModel::dataChanged,
                         [this](const QModelIndex &tl, const QModelIndex &br, const QList<int> &r) {
                             dataChanges.push_back({tl.row(), br.row(), r});
                         });
        QObject::connect(&model, &SelectableTableModel::checkedCountChanged,
                         [this] { ++checkedCountChanged; });
        QObject::connect(model.selectionModel(), &QItemSelectionModel::selectionChanged,
                         [this] { ++selectionChanged; });
    }
    void clear() { dataChanges.clear(); checkedCountChanged = selectionChanged = 0; }

    std::vector<DataChange> dataChanges;
    int checkedCountChanged = 0;
    int selectionChanged = 0;
};

QList<int> checkedRows(const QAbstractItemModel &model)
{
    QList<int> rows;
    for (int r = 0; r < model.rowCount(); ++r)
        if (model.index(r, 0).data(SelectableTableModel::CheckedRole).toBool())
            rows << r;
    return rows;
}

QList<int> fullySelectedRows(const QItemSelectionModel &sel)
{
    QList<int> rows;
    for (int r = 0; r < sel.model()->rowCount(); ++r)
        if (sel.isRowSelected(r, {}))
            rows << r;
    return rows;
}

constexpr auto SelectRows = QItemSelectionModel::Select | QItemSelectionModel::Rows;
constexpr auto DeselectRows = QItemSelectionModel::Deselect | QItemSelectionModel::Rows;
constexpr auto ToggleRows = QItemSelectionModel::Toggle | QItemSelectionModel::Rows;
constexpr int Checked = SelectableTableModel::CheckedRole;

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------
template <typename Model>
class ModelFixture : public ::testing::Test
{
protected:
    void SetUp() override
    {
        tester = std::make_unique<QAbstractItemModelTester>(
            &model, QAbstractItemModelTester::FailureReportingMode::Warning);
        recorder = std::make_unique<SignalRecorder>(model);
    }
    void TearDown() override
    {
        tester.reset();
        EXPECT_TRUE(warnings.messages().isEmpty())
            << "Avertissements : " << warnings.messages().join("\n").toStdString();
    }
    QItemSelectionModel &selection() { return *model.selectionModel(); }

    WarningCatcher warnings;
    Model model;
    std::unique_ptr<QAbstractItemModelTester> tester;
    std::unique_ptr<SignalRecorder> recorder;
};

class SelectableTableModelTest : public ModelFixture<TestModel>
{
protected:
    SelectableTableModelTest() { model.insertAt(0, {"a", "b", "c", "d", "e", "f"}); }
};

class PersonModelIntegration : public ModelFixture<PersonModel> {};

} // namespace

// ===========================================================================
// Bases
// ===========================================================================

TEST_F(SelectableTableModelTest, OwnsASelectionModelOnItself)
{
    ASSERT_NE(model.selectionModel(), nullptr);
    EXPECT_EQ(model.selectionModel()->model(), &model);
    EXPECT_EQ(model.selectionModel()->parent(), &model);
    EXPECT_FALSE(selection().hasSelection());
    EXPECT_EQ(model.checkedCount(), 0);
}

TEST_F(SelectableTableModelTest, RoleNamesContainBaseAndDerivedRoles)
{
    const auto names = model.roleNames();
    EXPECT_EQ(names.value(Checked), "checked");
    EXPECT_EQ(names.value(TestModel::NameRole), "name");
    EXPECT_EQ(names.value(Qt::DisplayRole), "display");
}

TEST_F(SelectableTableModelTest, DerivedRolesStillWork)
{
    EXPECT_EQ(model.index(2, 1).data().toString(), "c");
    EXPECT_EQ(model.index(2, 0).data(TestModel::NameRole).toString(), "c");
    EXPECT_EQ(model.index(2, 0).data(Checked).toBool(), false);
}

TEST_F(SelectableTableModelTest, InvalidIndexesAreRejected)
{
    EXPECT_FALSE(model.data({}, Checked).isValid());
    EXPECT_FALSE(model.setData({}, true, Checked));
    EXPECT_FALSE(model.setData(model.index(0, 0), true, Qt::DisplayRole)); // rôle non modifiable
    EXPECT_FALSE(model.isRowChecked(-1));
    EXPECT_FALSE(model.isRowChecked(99));
    model.setRowChecked(99, true); // ignoré, pas de crash
    EXPECT_FALSE(selection().hasSelection());
}

// ===========================================================================
// Rôle -> sélection
// ===========================================================================

TEST_F(SelectableTableModelTest, CheckingARowSelectsTheWholeRow)
{
    EXPECT_TRUE(model.setData(model.index(3, 0), true, Checked));

    EXPECT_EQ(fullySelectedRows(selection()), (QList<int>{3}));
    EXPECT_TRUE(model.index(3, 2).data(Checked).toBool()); // toutes les colonnes
    EXPECT_EQ(model.checkedCount(), 1);
}

TEST_F(SelectableTableModelTest, CheckingEmitsOneDataChangedForTheRow)
{
    model.setData(model.index(3, 0), true, Checked);

    ASSERT_EQ(recorder->dataChanges.size(), 1u);
    const DataChange &c = recorder->dataChanges.front();
    EXPECT_EQ(c.first, 3);
    EXPECT_EQ(c.last, 3);
    EXPECT_EQ(c.roles, QList<int>{Checked});
    EXPECT_EQ(recorder->checkedCountChanged, 1);
}

TEST_F(SelectableTableModelTest, UncheckingARowDeselectsIt)
{
    model.setData(model.index(3, 0), true, Checked);
    model.setData(model.index(3, 0), false, Checked);

    EXPECT_FALSE(selection().hasSelection());
    EXPECT_EQ(model.checkedCount(), 0);
}

TEST_F(SelectableTableModelTest, SettingTheSameValueEmitsNothing)
{
    model.setData(model.index(1, 0), false, Checked);
    model.setData(model.index(2, 0), true, Checked);
    recorder->clear();

    model.setData(model.index(1, 0), false, Checked);
    model.setData(model.index(2, 0), true, Checked);

    EXPECT_TRUE(recorder->dataChanges.empty());
    EXPECT_EQ(recorder->selectionChanged, 0);
    EXPECT_EQ(recorder->checkedCountChanged, 0);
}

TEST_F(SelectableTableModelTest, CheckingAPartiallySelectedRowCompletesIt)
{
    selection().select(model.index(2, 1), QItemSelectionModel::Select);
    ASSERT_TRUE(model.isRowChecked(2));
    ASSERT_FALSE(selection().isRowSelected(2, {}));

    model.setData(model.index(2, 0), true, Checked);
    EXPECT_TRUE(selection().isRowSelected(2, {}));
}

// ===========================================================================
// Sélection -> rôle
// ===========================================================================

TEST_F(SelectableTableModelTest, SelectingARowChecksItAndNotifies)
{
    selection().select(model.index(4, 0), SelectRows);

    EXPECT_EQ(checkedRows(model), (QList<int>{4}));
    ASSERT_EQ(recorder->dataChanges.size(), 1u);
    EXPECT_EQ(recorder->dataChanges.front().first, 4);
    EXPECT_EQ(recorder->dataChanges.front().roles, QList<int>{Checked});
    EXPECT_EQ(recorder->checkedCountChanged, 1);
}

TEST_F(SelectableTableModelTest, ToggleLikeAClickTogglesTheRole)
{
    // ce que fait le TapHandler du QML
    selection().setCurrentIndex(model.index(1, 2), ToggleRows);
    EXPECT_TRUE(model.isRowChecked(1));
    selection().setCurrentIndex(model.index(1, 2), ToggleRows);
    EXPECT_FALSE(model.isRowChecked(1));
}

TEST_F(SelectableTableModelTest, ARowStaysCheckedWhileOneOfItsCellsIsSelected)
{
    selection().select(model.index(1, 0), QItemSelectionModel::Select);
    selection().select(model.index(1, 2), QItemSelectionModel::Select);
    selection().select(model.index(1, 0), QItemSelectionModel::Deselect);
    EXPECT_TRUE(model.isRowChecked(1));
    EXPECT_EQ(model.checkedCount(), 1);

    selection().select(model.index(1, 2), QItemSelectionModel::Deselect);
    EXPECT_FALSE(model.isRowChecked(1));
}

TEST_F(SelectableTableModelTest, DataChangedIsGroupedByContiguousBlocks)
{
    QItemSelection sel;
    sel.select(model.index(0, 0), model.index(1, TestModel::Columns - 1));
    sel.select(model.index(2, 0), model.index(2, TestModel::Columns - 1)); // contigu à 0-1
    sel.select(model.index(4, 0), model.index(5, TestModel::Columns - 1));
    selection().select(sel, QItemSelectionModel::Select);

    ASSERT_EQ(recorder->dataChanges.size(), 2u);
    EXPECT_EQ(recorder->dataChanges[0].first, 0);
    EXPECT_EQ(recorder->dataChanges[0].last, 2);
    EXPECT_EQ(recorder->dataChanges[1].first, 4);
    EXPECT_EQ(recorder->dataChanges[1].last, 5);
    EXPECT_EQ(recorder->checkedCountChanged, 1);
    EXPECT_EQ(model.checkedCount(), 5);
}

TEST_F(SelectableTableModelTest, ClearSelectionUnchecksEverything)
{
    selection().select(model.index(1, 0), SelectRows);
    selection().select(model.index(4, 0), SelectRows);
    selection().clearSelection();

    EXPECT_TRUE(checkedRows(model).isEmpty());
    EXPECT_EQ(model.checkedCount(), 0);
}

// ===========================================================================
// setAllChecked / selectAll / clearAll
// ===========================================================================

TEST_F(SelectableTableModelTest, SelectAllIsASingleChange)
{
    model.selectAll();

    EXPECT_EQ(fullySelectedRows(selection()), (QList<int>{0, 1, 2, 3, 4, 5}));
    EXPECT_EQ(model.checkedCount(), 6);
    EXPECT_EQ(recorder->selectionChanged, 1);
    ASSERT_EQ(recorder->dataChanges.size(), 1u);
    EXPECT_EQ(recorder->dataChanges.front().first, 0);
    EXPECT_EQ(recorder->dataChanges.front().last, 5);
    EXPECT_EQ(recorder->checkedCountChanged, 1);
}

TEST_F(SelectableTableModelTest, ClearAllIsASingleChange)
{
    selection().select(model.index(1, 0), SelectRows);
    selection().select(model.index(4, 0), SelectRows);
    recorder->clear();

    model.clearAll();

    EXPECT_FALSE(selection().hasSelection());
    EXPECT_EQ(recorder->selectionChanged, 1);
    EXPECT_EQ(recorder->checkedCountChanged, 1);
    EXPECT_EQ(recorder->dataChanges.size(), 2u); // lignes 1 et 4, non contiguës
}

TEST_F(SelectableTableModelTest, UncheckOneRowAfterSelectAll)
{
    model.selectAll();
    model.setData(model.index(2, 0), false, Checked);

    EXPECT_EQ(checkedRows(model), (QList<int>{0, 1, 3, 4, 5}));
    EXPECT_EQ(fullySelectedRows(selection()), (QList<int>{0, 1, 3, 4, 5}));
}

TEST(SelectableTableModelEmpty, SelectAllOnEmptyModelDoesNothing)
{
    TestModel model;
    model.selectAll();
    model.clearAll();
    EXPECT_FALSE(model.selectionModel()->hasSelection());
    EXPECT_EQ(model.checkedCount(), 0);
}

// ===========================================================================
// Changements de structure : la sélection suit les lignes
// ===========================================================================

TEST_F(SelectableTableModelTest, InsertedRowsShiftCheckedRows)
{
    model.setData(model.index(1, 0), true, Checked); // "b"
    model.setData(model.index(4, 0), true, Checked); // "e"

    model.insertAt(0, {"x", "y"});

    EXPECT_EQ(checkedRows(model), (QList<int>{3, 6}));
    EXPECT_EQ(model.name(3), "b");
    EXPECT_EQ(model.name(6), "e");
    EXPECT_EQ(model.checkedCount(), 2);
}

TEST_F(SelectableTableModelTest, InsertedRowsAreUnchecked)
{
    model.selectAll();
    model.insertAt(6, {"x"});
    EXPECT_FALSE(model.isRowChecked(6));
    EXPECT_EQ(model.checkedCount(), 6);
}

TEST_F(SelectableTableModelTest, RemovingACheckedRowUpdatesTheCount)
{
    model.setData(model.index(1, 0), true, Checked); // "b"
    model.setData(model.index(4, 0), true, Checked); // "e"
    int lastNotifiedCount = -1; // ce que lirait un binding QML
    QObject::connect(&model, &SelectableTableModel::checkedCountChanged,
                     [&] { lastNotifiedCount = model.checkedCount(); });

    model.removeAt(1);

    EXPECT_EQ(checkedRows(model), (QList<int>{3}));
    EXPECT_EQ(model.name(3), "e");
    EXPECT_EQ(model.checkedCount(), 1);
    EXPECT_EQ(lastNotifiedCount, 1);
}

TEST_F(SelectableTableModelTest, RemovingAnUncheckedRowKeepsTheOthers)
{
    model.setData(model.index(4, 0), true, Checked); // "e"
    model.removeAt(0, 2);

    EXPECT_EQ(checkedRows(model), (QList<int>{2}));
    EXPECT_EQ(model.name(2), "e");
}

TEST_F(SelectableTableModelTest, ResetUnchecksEverythingAndNotifies)
{
    model.selectAll();
    int lastNotifiedCount = -1;
    QObject::connect(&model, &SelectableTableModel::checkedCountChanged,
                     [&] { lastNotifiedCount = model.checkedCount(); });

    model.resetTo(3);

    EXPECT_TRUE(checkedRows(model).isEmpty());
    EXPECT_EQ(model.checkedCount(), 0);
    EXPECT_EQ(lastNotifiedCount, 0);

    model.selectAll(); // toujours fonctionnel après un reset
    EXPECT_EQ(model.checkedCount(), 3);
}

// ===========================================================================
// Intégration avec PersonModel
// ===========================================================================

TEST_F(PersonModelIntegration, DisplayAndCheckedRolesAreAvailable)
{
    EXPECT_EQ(model.index(0, PersonModel::NameColumn).data().toString(), "Alice Martin");
    EXPECT_EQ(model.index(0, PersonModel::CheckColumn).data().toString(), "");
    EXPECT_EQ(model.roleNames().value(Checked), "checked");
    EXPECT_TRUE(model.flags(model.index(0, PersonModel::CheckColumn)) & Qt::ItemIsUserCheckable);
}

TEST_F(PersonModelIntegration, SelectAllThenClearAll)
{
    model.selectAll();
    EXPECT_EQ(model.checkedCount(), model.rowCount());
    EXPECT_EQ(int(selection().selectedRows(0).size()), model.rowCount());
    EXPECT_EQ(recorder->dataChanges.size(), 1u);

    model.clearAll();
    EXPECT_EQ(model.checkedCount(), 0);
    EXPECT_FALSE(selection().hasSelection());
}

TEST_F(PersonModelIntegration, ClickOnRowChecksIt)
{
    selection().setCurrentIndex(model.index(5, PersonModel::CityColumn), ToggleRows);

    EXPECT_TRUE(model.index(5, PersonModel::CheckColumn).data(Checked).toBool());
    EXPECT_EQ(model.checkedCount(), 1);
    EXPECT_EQ(recorder->checkedCountChanged, 1);
}

int main(int argc, char *argv[])
{
    // QGuiApplication (et pas QCoreApplication) : QAbstractItemModelTester
    // manipule des types graphiques (QPixmap, QIcon...) depuis Qt 6.12.
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
