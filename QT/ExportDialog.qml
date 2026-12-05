pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// File → Export: tick what to export (the character and/or the clothes being worn), pick a
// format, then "Export selected" or "Export all". Everything goes into one file.
Dialog {
    id: dialog
    required property Viewport viewport

    // Result for the toast: "Exported girl_outfit.glb" or an error
    signal message(string text, bool isError)

    // [{ name, kind, file, textures }] in the scene right now
    property var parts: []
    property var exporting: []
    property int checkedCount: 0

    function recount() {
        let count = 0
        for (let i = 0; i < partsModel.count; i++)
            if (partsModel.get(i).picked)
                ++count
        checkedCount = count
    }

    function openDialog() {
        const list = []
        const character = AssetStore.currentCharacter
        if (character.file !== undefined && character.file.toString() !== "")
            list.push({ name: character.name, kind: qsTr("Character"), file: character.file,
                        textures: character.textures, checked: viewport.showCharacter })
        for (const item of AssetStore.outfit)
            list.push({ name: item.name, kind: item.category, file: item.file,
                        textures: item.textures, checked: true })
        partsModel.clear()
        for (const part of list)
            partsModel.append({ name: part.name, kind: part.kind, picked: part.checked })
        parts = list
        recount()
        open()
    }

    function selectedParts() {
        const chosen = []
        for (let i = 0; i < partsModel.count; i++)
            if (partsModel.get(i).picked)
                chosen.push(parts[i])
        return chosen
    }

    function startExport(chosen) {
        if (chosen.length === 0)
            return
        exporting = chosen
        const format = Exporter.formats[formatBox.currentIndex]
        const base = chosen.length === 1 ? chosen[0].name
                                         : (AssetStore.currentCharacter.name !== undefined
                                            ? AssetStore.currentCharacter.name + "_outfit" : "outfit")
        saveDialog.nameFilters = [format.name + " (*." + format.extension + ")"]
        saveDialog.defaultSuffix = format.extension
        saveDialog.selectedFile = saveDialog.currentFolder + "/" + base.replace(/[\\/:*?"<>|]/g, "_") + "." + format.extension
        saveDialog.open()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 440
    modal: true
    padding: 20
    title: qsTr("Export")

    background: Rectangle {
        color: AppTheme.panel
        border.color: AppTheme.border
        radius: 8
    }

    ListModel { id: partsModel }

    contentItem: ColumnLayout {
        spacing: 14

        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: AppTheme.textMuted
            font.pixelSize: AppTheme.smallFontSize
            text: partsModel.count > 0
                  ? qsTr("Pick what to export. The clothes keep the character's fit, so they line up when you open the file in Blender.")
                  : qsTr("There's nothing to export yet: load a character or put on some clothes first.")
        }

        // What's in the scene
        Rectangle {
            visible: partsModel.count > 0
            Layout.fillWidth: true
            implicitHeight: partsColumn.implicitHeight + 8
            radius: 6
            color: AppTheme.background
            border.color: AppTheme.border
            ColumnLayout {
                id: partsColumn
                anchors.fill: parent
                anchors.margins: 4
                spacing: 0
                Repeater {
                    model: partsModel
                    delegate: CheckDelegate {
                        id: partRow
                        required property int index
                        required property string name
                        required property string kind
                        required property bool picked
                        Layout.fillWidth: true
                        checkState: picked ? Qt.Checked : Qt.Unchecked
                        onToggled: {
                            partsModel.setProperty(index, "picked", checkState === Qt.Checked)
                            dialog.recount()
                        }
                        contentItem: RowLayout {
                            spacing: 8
                            Label {
                                Layout.fillWidth: true
                                text: partRow.name
                                elide: Text.ElideRight
                                color: AppTheme.text
                            }
                            Label {
                                text: partRow.kind
                                color: AppTheme.textMuted
                                font.pixelSize: AppTheme.smallFontSize
                                rightPadding: 28
                            }
                        }
                    }
                }
            }
        }

        RowLayout {
            visible: partsModel.count > 0
            spacing: 10
            Label { text: qsTr("Format"); color: AppTheme.textMuted }
            ComboBox {
                id: formatBox
                Layout.fillWidth: true
                model: Exporter.formats
                textRole: "name"
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            BusyIndicator {
                visible: Exporter.busy
                running: Exporter.busy
                implicitWidth: 20
                implicitHeight: 20
            }
            Item { Layout.fillWidth: true }
            Button { text: qsTr("Cancel"); onClicked: dialog.close() }
            Button {
                text: qsTr("Export selected")
                enabled: !Exporter.busy && dialog.checkedCount > 0
                onClicked: dialog.startExport(dialog.selectedParts())
            }
            Button {
                text: qsTr("Export all")
                highlighted: true
                enabled: !Exporter.busy && partsModel.count > 0
                onClicked: dialog.startExport(dialog.parts)
            }
        }
    }

    FileDialog {
        id: saveDialog
        title: qsTr("Export as")
        fileMode: FileDialog.SaveFile
        onAccepted: {
            Exporter.exportModels(dialog.exporting, Exporter.formats[formatBox.currentIndex].id, selectedFile)
            dialog.close()
        }
    }

    Connections {
        target: Exporter
        function onFinished(ok, text) { dialog.message(text, !ok) }
    }
}
