pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// Upload Model: model file, name, description, type (character / clothing item),
// closet category + owner for clothing, and textures.
Dialog {
    id: dialog
    required property Viewport viewport

    signal characterAdded(string id)
    signal itemAdded(string category)

    property url modelFile: ""
    property string modelType: "character"     // "character" or "item"

    // Opens the dialog, preset for a character or for an item in a category
    function openFor(type, category) {
        modelFile = ""
        modelType = type === "item" ? "item" : "character"
        nameField.clear()
        descriptionField.clear()
        textureRows.clear()
        textureRows.append({ type: "diffuse", url: "" })
        const categoryIndex = AssetStore.categories.indexOf(category)
        categoryBox.currentIndex = categoryIndex >= 0 ? categoryIndex : 0
        // Owner defaults to the character in the scene; All when only the default mesh is showing
        ownerBox.currentIndex = AssetStore.characters.findIndex(c => c.id === AssetStore.currentCharacterId) + 1
        open()
    }

    function upload() {
        const textures = []
        for (let i = 0; i < textureRows.count; i++) {
            const row = textureRows.get(i)
            if (row.url !== "")
                textures.push({ type: row.type, url: row.url })
        }
        const name = nameField.text.trim()
        const description = descriptionField.text.trim()

        if (modelType === "character") {
            const id = AssetStore.addCharacter(name, description, modelFile, textures)
            AssetStore.currentCharacterId = id      // the store has the viewport load it
            characterAdded(id)
        } else {
            const owner = ownerBox.currentIndex <= 0 ? "" : AssetStore.characters[ownerBox.currentIndex - 1].id
            AssetStore.addItem(name, description, categoryBox.currentText, owner, modelFile, textures)
            itemAdded(categoryBox.currentText)
        }
        close()
    }

    function fileName(url) {
        const text = url.toString()
        return decodeURIComponent(text.substring(text.lastIndexOf("/") + 1))
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(800, parent ? parent.width - 40 : 800)
    modal: true
    padding: 20
    topPadding: 16

    background: Rectangle {
        color: AppTheme.panel
        border.color: AppTheme.border
        radius: 8
    }

    header: Item {
        implicitHeight: 44
        Label {
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Upload Model")
            font.pixelSize: 14
            font.weight: Font.DemiBold
            color: AppTheme.text
        }
        ToolButton {
            anchors.right: parent.right
            anchors.rightMargin: 6
            anchors.verticalCenter: parent.verticalCenter
            text: "✕"
            Accessible.name: qsTr("Close")
            onClicked: dialog.close()
        }
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: AppTheme.borderSoft }
    }

    footer: Item {
        implicitHeight: 60
        Rectangle { anchors.top: parent.top; width: parent.width; height: 1; color: AppTheme.borderSoft }
        RowLayout {
            anchors.right: parent.right
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8
            Button { text: qsTr("Cancel"); onClicked: dialog.close() }
            Button {
                id: uploadButton
                text: qsTr("Upload")
                enabled: dialog.modelFile.toString() !== ""
                highlighted: true
                onClicked: dialog.upload()
            }
        }
    }

    component FieldLabel: Label {
        color: AppTheme.textMuted
        font.pixelSize: AppTheme.smallFontSize
    }

    component Segment: Button {
        id: segment
        property bool on: false
        Layout.fillWidth: true
        implicitHeight: 34
        background: Rectangle {
            radius: AppTheme.radius
            color: segment.on ? AppTheme.accentSoft : AppTheme.background
            border.color: segment.on ? AppTheme.accent : AppTheme.border
        }
    }

    contentItem: RowLayout {
        spacing: 20

        // ---- Model file ----
        ColumnLayout {
            Layout.preferredWidth: 300
            Layout.fillHeight: true
            spacing: 10

            FieldLabel { text: qsTr("Model file") }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 260
                radius: 8
                color: dropArea.containsDrag ? AppTheme.accentSoft : AppTheme.background
                border.color: dropArea.containsDrag ? AppTheme.accent : AppTheme.dashed

                DropArea {
                    id: dropArea
                    anchors.fill: parent
                    onDropped: (drop) => {
                        if (drop.hasUrls)
                            dialog.modelFile = drop.urls[0]
                    }
                }

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 10
                    Icon {
                        Layout.alignment: Qt.AlignHCenter
                        implicitWidth: 40; implicitHeight: 40
                        lineWidth: 1.5
                        color: AppTheme.textMuted
                        path: "M12 2l9 5v10l-9 5-9-5V7zM12 22V12M21 7l-9 5-9-5"
                    }
                    Label { Layout.alignment: Qt.AlignHCenter; text: qsTr("Drag a model here"); color: AppTheme.text }
                    Button {
                        Layout.alignment: Qt.AlignHCenter
                        text: qsTr("Browse…")
                        onClicked: modelDialog.open()
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: ".glb · .gltf · .obj · .fbx · .stl · .ply"
                        color: AppTheme.textMuted
                        font.pixelSize: AppTheme.smallFontSize
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 34
                radius: AppTheme.radius
                color: AppTheme.background
                border.color: AppTheme.border
                Label {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideMiddle
                    text: dialog.modelFile.toString() === "" ? qsTr("No file selected") : dialog.fileName(dialog.modelFile)
                    color: dialog.modelFile.toString() === "" ? AppTheme.textMuted : AppTheme.text
                    font.pixelSize: AppTheme.smallFontSize
                }
            }
        }

        // ---- Details ----
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 14

            ColumnLayout {
                spacing: 6
                FieldLabel { text: qsTr("Model name") }
                TextField {
                    id: nameField
                    Layout.fillWidth: true
                    placeholderText: qsTr("e.g. Denim jacket")
                }
            }

            ColumnLayout {
                spacing: 6
                FieldLabel { text: qsTr("Description") }
                TextArea {
                    id: descriptionField
                    Layout.fillWidth: true
                    Layout.preferredHeight: 60
                    wrapMode: TextArea.Wrap
                    placeholderText: qsTr("What is this model?")
                }
            }

            ColumnLayout {
                spacing: 6
                FieldLabel { text: qsTr("Model type") }
                RowLayout {
                    spacing: 6
                    Segment {
                        text: qsTr("Character")
                        on: dialog.modelType === "character"
                        onClicked: dialog.modelType = "character"
                    }
                    Segment {
                        text: qsTr("Clothing item")
                        on: dialog.modelType === "item"
                        onClicked: dialog.modelType = "item"
                    }
                }
            }

            RowLayout {
                visible: dialog.modelType === "item"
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
                    FieldLabel { text: qsTr("Owner (blank = All)") }
                    ComboBox {
                        id: ownerBox
                        Layout.fillWidth: true
                        model: [qsTr("All")].concat(AssetStore.characters.map(c => c.name))
                    }
                }
            }

            ColumnLayout {
                spacing: 8
                RowLayout {
                    FieldLabel { text: qsTr("Textures (.png, .jpg, .jpeg, .tga, .bmp)"); Layout.fillWidth: true }
                    Button {
                        text: qsTr("+ Add texture")
                        enabled: textureRows.count < 2
                        onClicked: textureRows.append({ type: textureRows.get(0) && textureRows.get(0).type === "diffuse" ? "specular" : "diffuse", url: "" })
                    }
                }

                ListModel { id: textureRows }

                Repeater {
                    model: textureRows
                    delegate: Rectangle {
                        id: textureRow
                        required property int index
                        required property string type
                        required property string url
                        Layout.fillWidth: true
                        implicitHeight: 46
                        radius: AppTheme.radius
                        color: AppTheme.background
                        border.color: AppTheme.border

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            spacing: 8
                            ComboBox {
                                implicitWidth: 130
                                textRole: "label"
                                valueRole: "value"
                                model: [
                                    { label: qsTr("Base color"), value: "diffuse" },
                                    { label: qsTr("Specular"), value: "specular" }
                                ]
                                Component.onCompleted: currentIndex = indexOfValue(textureRow.type)
                                onActivated: textureRows.setProperty(textureRow.index, "type", currentValue)
                                Accessible.name: qsTr("Texture slot")
                            }
                            Label {
                                Layout.fillWidth: true
                                elide: Text.ElideMiddle
                                text: textureRow.url === "" ? qsTr("No file chosen") : dialog.fileName(textureRow.url)
                                color: textureRow.url === "" ? AppTheme.textMuted : AppTheme.text
                                font.pixelSize: AppTheme.smallFontSize
                            }
                            Button {
                                text: qsTr("Choose…")
                                onClicked: {
                                    textureDialog.row = textureRow.index
                                    textureDialog.open()
                                }
                            }
                            ToolButton {
                                text: "✕"
                                Accessible.name: qsTr("Remove texture")
                                onClicked: textureRows.remove(textureRow.index)
                            }
                        }
                    }
                }
            }

            Item { Layout.fillHeight: true }
        }
    }

    FileDialog {
        id: modelDialog
        title: qsTr("Choose a model")
        nameFilters: [qsTr("3D models (*.glb *.gltf *.obj *.fbx *.stl *.ply)"), qsTr("All files (*)")]
        onAccepted: {
            dialog.modelFile = selectedFile
            if (nameField.text.trim() === "") {
                const file = dialog.fileName(selectedFile)
                nameField.text = file.substring(0, file.lastIndexOf(".") > 0 ? file.lastIndexOf(".") : file.length)
            }
        }
    }

    FileDialog {
        id: textureDialog
        property int row: -1
        title: qsTr("Choose a texture")
        nameFilters: [qsTr("Images (*.png *.jpg *.jpeg *.tga *.bmp)"), qsTr("All files (*)")]
        onAccepted: if (row >= 0) textureRows.setProperty(row, "url", selectedFile.toString())
    }
}
