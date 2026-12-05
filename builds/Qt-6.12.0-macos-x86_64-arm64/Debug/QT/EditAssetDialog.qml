pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Edit a closet item (name, description, category, owner) or a character (name, description)
Dialog {
    id: dialog

    property string assetId: ""
    property bool isCharacter: false

    function editItem(id) {
        const item = AssetStore.item(id)
        assetId = id
        isCharacter = false
        nameField.text = item.name
        descriptionField.text = item.description
        categoryBox.currentIndex = Math.max(0, AssetStore.categories.indexOf(item.category))
        const ownerIndex = AssetStore.characters.findIndex(c => c.id === item.owner)
        ownerBox.currentIndex = ownerIndex + 1      // 0 = All
        open()
    }

    function editCharacter(id) {
        const character = AssetStore.character(id)
        assetId = id
        isCharacter = true
        nameField.text = character.name
        descriptionField.text = character.description
        open()
    }

    function save() {
        if (isCharacter) {
            AssetStore.updateCharacter(assetId, nameField.text, descriptionField.text)
        } else {
            const owner = ownerBox.currentIndex <= 0 ? "" : AssetStore.characters[ownerBox.currentIndex - 1].id
            AssetStore.updateItem(assetId, nameField.text, descriptionField.text, categoryBox.currentText, owner)
        }
        close()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 440
    modal: true
    padding: 20
    title: isCharacter ? qsTr("Edit character") : qsTr("Edit item")

    background: Rectangle {
        color: AppTheme.panel
        border.color: AppTheme.border
        radius: 8
    }

    footer: DialogButtonBox {
        background: Rectangle { color: "transparent" }
        Button { text: qsTr("Cancel"); DialogButtonBox.buttonRole: DialogButtonBox.RejectRole }
        Button {
            text: qsTr("Save")
            highlighted: true
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
        onAccepted: dialog.save()
        onRejected: dialog.close()
    }

    component FieldLabel: Label {
        color: AppTheme.textMuted
        font.pixelSize: AppTheme.smallFontSize
    }

    contentItem: ColumnLayout {
        spacing: 14

        ColumnLayout {
            spacing: 6
            FieldLabel { text: qsTr("Name") }
            TextField { id: nameField; Layout.fillWidth: true }
        }

        ColumnLayout {
            spacing: 6
            FieldLabel { text: qsTr("Description") }
            TextArea {
                id: descriptionField
                Layout.fillWidth: true
                Layout.preferredHeight: 70
                wrapMode: TextArea.Wrap
            }
        }

        RowLayout {
            visible: !dialog.isCharacter
            spacing: 12
            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                spacing: 6
                FieldLabel { text: qsTr("Closet category") }
                ComboBox {
                    id: categoryBox
                    Layout.fillWidth: true
                    model: AssetStore.categories
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                spacing: 6
                FieldLabel { text: qsTr("Owner") }
                ComboBox {
                    id: ownerBox
                    Layout.fillWidth: true
                    model: [qsTr("All")].concat(AssetStore.characters.map(c => c.name))
                }
            }
        }
    }
}
