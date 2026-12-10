pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQml.Models
import SelectionDemo

ApplicationWindow {
    id: window
    width: 760
    height: 520
    visible: true
    title: qsTr("TableView + ItemSelectionModel ↔ rôle « checked »")

    // --- Les trois briques -------------------------------------------------
    PersonModel { id: personModel }                    // modèle C++ (rôle "checked")

    ItemSelectionModel {                                // composant standard Qt
        id: selModel
        model: personModel
    }

    SelectionRoleBinder {                               // synchro sélection <-> rôle
        selectionModel: selModel
        roleName: "checked"
    }

    // Nombre de lignes sélectionnées, recalculé à chaque selectionChanged
    property int selectedRowCount: 0
    Connections {
        target: selModel
        function onSelectionChanged() {
            window.selectedRowCount = selModel.selectedRows(0).length
        }
    }

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            anchors.margins: 4
            Button {
                text: qsTr("Tout sélectionner")
                onClicked: personModel.selectAll()      // Q_INVOKABLE du modèle
            }
            Button {
                text: qsTr("Tout désélectionner")
                onClicked: personModel.clearAll()
            }
            Item { Layout.fillWidth: true }
            Label {
                text: qsTr("Cochées (modèle) : %1   |   Sélectionnées (ItemSelectionModel) : %2")
                        .arg(personModel.checkedCount).arg(window.selectedRowCount)
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 0

        HorizontalHeaderView {
            id: horizontalHeader
            syncView: tableView
            clip: true
            Layout.fillWidth: true
        }

        TableView {
            id: tableView
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            model: personModel
            selectionModel: selModel  // fournit "selected"/"current" aux délégués
            // La navigation pointeur intégrée (Qt >= 6.4) vide la sélection à
            // chaque clic : on la coupe et on gère le clic nous-mêmes (TapHandler)
            // pour obtenir un comportement « clic = bascule de la ligne ».
            pointerNavigationEnabled: false

            columnWidthProvider: function(column) {
                return column === 0 ? 48 : Math.max(120, (tableView.width - 48) / 3)
            }
            onWidthChanged: forceLayout()

            delegate: Rectangle {
                id: cell
                implicitHeight: 36

                // Fournis par TableView (car selectionModel est défini)
                required property bool selected
                required property bool current
                required property int row
                required property int column
                // Rôles du modèle
                required property string display
                required property bool checked
                required property var model     // pour écrire dans le modèle

                color: selected ? tableView.palette.highlight
                                : (row % 2 ? tableView.palette.alternateBase
                                           : tableView.palette.base)

                Label {
                    visible: cell.column !== 0
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    text: cell.display
                    color: cell.selected ? tableView.palette.highlightedText
                                         : tableView.palette.text
                }

                CheckBox {
                    visible: cell.column === 0
                    anchors.centerIn: parent
                    checked: cell.checked
                    // Écrit le rôle -> le binder met à jour la sélection
                    onToggled: cell.model.checked = checked
                }

                // Clic sur la ligne : bascule la sélection de toute la ligne
                // -> le binder met à jour le rôle "checked"
                TapHandler {
                    onTapped: {
                        const idx = personModel.index(cell.row, cell.column)
                        selModel.setCurrentIndex(idx, ItemSelectionModel.Toggle
                                                      | ItemSelectionModel.Rows)
                    }
                }
            }
        }
    }
}
