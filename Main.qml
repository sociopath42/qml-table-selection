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

    // Le modèle C++ possède son ItemSelectionModel : le rôle "checked" d'une
    // ligne EST sa sélection (une seule source de vérité, rien à synchroniser).
    PersonModel { id: personModel }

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
                text: qsTr("Lignes cochées / sélectionnées : %1").arg(personModel.checkedCount)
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
            selectionModel: personModel.selectionModel  // fournit "selected"/"current" aux délégués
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
                    // Écrit le rôle -> le modèle met à jour sa sélection
                    onToggled: cell.model.checked = checked
                }

                // Clic sur la ligne : bascule la sélection de toute la ligne
                // -> le modèle republie le rôle "checked" (dataChanged)
                TapHandler {
                    onTapped: {
                        const idx = personModel.index(cell.row, cell.column)
                        personModel.selectionModel.setCurrentIndex(idx, ItemSelectionModel.Toggle
                                                      | ItemSelectionModel.Rows)
                    }
                }
            }
        }
    }
}
