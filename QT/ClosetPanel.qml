pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Right-hand closet.
//   home       -> Character button + category buttons
//   characters -> pick which character is loaded (filters every drawer)
//   category   -> the "drawer": items of one category for the current character + items for All.
//                 Click items to wear them (5 show at a time, the rest wait in line); right-click to edit or delete.
Rectangle {
    id: closet
    required property Viewport viewport

    // type: "character" or "item"
    signal uploadRequested(string type, string category)
    // Short notice for the user (e.g. "only 5 tops")
    signal message(string text)

    property string page: "home"
    property string category: ""

    readonly property var current: AssetStore.currentCharacter
    readonly property string currentName: current.name !== undefined ? current.name : qsTr("None selected")

    function showCategory(name) {
        category = name
        page = "category"
    }

    // The store tells the viewport to load the character (downloading it first if needed)
    function selectCharacter(character) {
        AssetStore.currentCharacterId = character ? character.id : ""
        page = "home"
    }

    function toggleItem(item) {
        if (AssetStore.toggleSelected(item.id) === 2)
            message(qsTr("%1 %2 are already showing, so \"%3\" waits in line (#%4). Press × on the carousel to bring the next one in.")
                    .arg(AssetStore.visiblePerCategory).arg(item.category).arg(item.name)
                    .arg(AssetStore.selectionNumber(item.id)))
    }

    // Right-click menu for items and characters
    function showMenu(id, isCharacter) {
        assetMenu.assetId = id
        assetMenu.isCharacter = isCharacter
        assetMenu.popup()
    }

    color: AppTheme.panel

    component BackHeader: RowLayout {
        id: header
        property string title
        property string detail
        signal back()
        spacing: 8
        Button {
            id: backButton
            implicitWidth: 36
            implicitHeight: 36
            hoverEnabled: true
            onClicked: header.back()
            Accessible.name: qsTr("Back to closet")
            ToolTip.visible: hovered
            ToolTip.text: qsTr("Back to closet")
            background: Rectangle { radius: AppTheme.radius; color: backButton.hovered ? AppTheme.selected : AppTheme.hover }
            contentItem: Item {
                Icon { anchors.centerIn: parent; width: 18; height: 18; path: "M15 18l-6-6 6-6" }
            }
        }
        Label {
            text: header.title
            font.pixelSize: 15
            font.weight: Font.DemiBold
            color: AppTheme.text
        }
        Item { Layout.fillWidth: true }
        Label {
            text: header.detail
            color: AppTheme.accentText
            font.pixelSize: AppTheme.smallFontSize
        }
    }

    component Tile: Button {
        id: tile
        property bool dashed: false
        property bool selected: false
        hoverEnabled: true
        background: Rectangle {
            radius: 8
            color: tile.selected ? AppTheme.accentSoft : (tile.dashed ? "transparent" : AppTheme.panelRaised)
            border.color: tile.selected || tile.hovered ? AppTheme.accent : (tile.dashed ? AppTheme.dashed : AppTheme.border)
        }
    }

    component CharacterRow: Tile {
        id: row
        property string name
        property string fileName
        Layout.fillWidth: true
        Layout.leftMargin: 16
        Layout.rightMargin: 16
        implicitHeight: 56
        contentItem: RowLayout {
            spacing: 12
            Rectangle { implicitWidth: 36; implicitHeight: 36; radius: AppTheme.radius; color: AppTheme.selected }
            ColumnLayout {
                spacing: 2
                Layout.fillWidth: true
                Label { text: row.name; font.weight: Font.DemiBold; color: AppTheme.text; elide: Text.ElideRight; Layout.fillWidth: true }
                Label { text: row.fileName; color: AppTheme.textMuted; font.pixelSize: AppTheme.smallFontSize; elide: Text.ElideMiddle; Layout.fillWidth: true }
            }
            Label { visible: row.selected; text: qsTr("Selected"); color: AppTheme.accentText; font.pixelSize: AppTheme.smallFontSize }
        }
    }

    ScrollView {
        id: scroll
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: scroll.availableWidth
            spacing: 0

            // ---------------- Home ----------------
            ColumnLayout {
                visible: closet.page === "home"
                Layout.fillWidth: true
                spacing: 14

                Item { implicitHeight: 2 }

                ColumnLayout {
                    Layout.leftMargin: 16
                    Layout.rightMargin: 16
                    spacing: 2
                    Label { text: qsTr("Closet"); font.pixelSize: 15; font.weight: Font.DemiBold; color: AppTheme.text }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        color: AppTheme.textMuted
                        font.pixelSize: AppTheme.smallFontSize
                        text: closet.current.name !== undefined
                              ? qsTr("Showing %1's items + items for All").arg(closet.current.name)
                              : qsTr("No character · showing items for All")
                    }
                }

                Tile {
                    id: characterButton
                    Layout.fillWidth: true
                    Layout.leftMargin: 16
                    Layout.rightMargin: 16
                    implicitHeight: 64
                    selected: true
                    onClicked: closet.page = "characters"
                    contentItem: RowLayout {
                        spacing: 12
                        Icon {
                            Layout.leftMargin: 4
                            implicitWidth: 22; implicitHeight: 22
                            color: AppTheme.accentText
                            path: "M12 11a4 4 0 1 0 0-8 4 4 0 0 0 0 8zM4 21c0-4 4-7 8-7s8 3 8 7"
                        }
                        ColumnLayout {
                            spacing: 2
                            Label { text: qsTr("Character"); font.weight: Font.DemiBold; color: AppTheme.text }
                            Label { text: closet.currentName; color: AppTheme.accentText; font.pixelSize: AppTheme.smallFontSize }
                        }
                        Item { Layout.fillWidth: true }
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 16
                    Layout.rightMargin: 16
                    Layout.bottomMargin: 16
                    columns: 2
                    rowSpacing: 10
                    columnSpacing: 10

                    Repeater {
                        model: AssetStore.categories
                        delegate: Tile {
                            id: categoryTile
                            required property string modelData
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            implicitHeight: 72
                            text: modelData
                            font.weight: Font.Medium
                            onClicked: closet.showCategory(modelData)
                            TapHandler {
                                acceptedButtons: Qt.RightButton
                                onTapped: (eventPoint) => categoryMenu.openFor(categoryTile.modelData, categoryTile, eventPoint.position)
                            }
                        }
                    }
                    Tile {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        implicitHeight: 72
                        dashed: true
                        text: "+"
                        font.pixelSize: 26
                        Accessible.name: qsTr("Add category")
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Add category")
                        onClicked: addCategoryPopup.open()
                    }
                }
            }

            // ---------------- Characters ----------------
            ColumnLayout {
                visible: closet.page === "characters"
                Layout.fillWidth: true
                spacing: 10

                BackHeader {
                    Layout.fillWidth: true
                    Layout.margins: 16
                    Layout.topMargin: 12
                    Layout.bottomMargin: 0
                    title: qsTr("Character")
                    onBack: closet.page = "home"
                }

                Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: 16
                    Layout.rightMargin: 16
                    wrapMode: Text.Wrap
                    color: AppTheme.textMuted
                    font.pixelSize: AppTheme.smallFontSize
                    text: qsTr("Picking a character loads it in the viewport and shows its clothes plus items shared with All.")
                }

                CharacterRow {
                    name: qsTr("None")
                    fileName: qsTr("Default mesh")
                    selected: AssetStore.currentCharacterId === ""
                    onClicked: closet.selectCharacter(null)
                }

                Repeater {
                    model: AssetStore.characters
                    delegate: CharacterRow {
                        id: characterRow
                        required property var modelData
                        name: modelData.name
                        fileName: modelData.fileName
                        selected: AssetStore.currentCharacterId === modelData.id
                        onClicked: closet.selectCharacter(modelData)
                        TapHandler {
                            acceptedButtons: Qt.RightButton
                            onTapped: closet.showMenu(characterRow.modelData.id, true)
                        }
                    }
                }

                Tile {
                    Layout.fillWidth: true
                    Layout.leftMargin: 16
                    Layout.rightMargin: 16
                    Layout.bottomMargin: 16
                    implicitHeight: 44
                    dashed: true
                    text: qsTr("+ Upload character")
                    onClicked: closet.uploadRequested("character", "")
                }
            }

            // ---------------- Category drawer ----------------
            ColumnLayout {
                visible: closet.page === "category"
                Layout.fillWidth: true
                spacing: 12

                BackHeader {
                    Layout.fillWidth: true
                    Layout.margins: 16
                    Layout.topMargin: 12
                    Layout.bottomMargin: 0
                    title: closet.category
                    onBack: closet.page = "home"
                    detail: closet.currentName
                }

                Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: 16
                    Layout.rightMargin: 16
                    wrapMode: Text.Wrap
                    color: AppTheme.textMuted
                    font.pixelSize: AppTheme.smallFontSize
                    text: AssetStore.revision >= 0
                          ? qsTr("%1 selected · %2 show at a time, the rest wait in line · right-click to edit")
                            .arg(AssetStore.selectedCount(closet.category)).arg(AssetStore.visiblePerCategory)
                          : ""
                }

                GridLayout {
                    id: itemGrid
                    Layout.fillWidth: true
                    Layout.leftMargin: 16
                    Layout.rightMargin: 16
                    Layout.bottomMargin: 16
                    columns: 3
                    rowSpacing: 8
                    columnSpacing: 8

                    // sized from the panel (not the grid itself) to avoid a layout loop
                    readonly property real cell: Math.floor((closet.width - 32 - 2 * columnSpacing - 4) / 3)

                    Repeater {
                        // revision makes this refresh when items or the character change
                        model: AssetStore.revision >= 0 ? AssetStore.itemsFor(closet.category) : []
                        delegate: Tile {
                            id: itemTile
                            required property var modelData
                            Layout.preferredWidth: itemGrid.cell
                            Layout.preferredHeight: itemGrid.cell
                            readonly property int number: AssetStore.revision >= 0 ? AssetStore.selectionNumber(modelData.id) : 0
                            readonly property bool worn: AssetStore.revision >= 0 && AssetStore.isWorn(modelData.id)
                            readonly property bool waiting: number > AssetStore.visiblePerCategory
                            selected: number > 0
                            ToolTip.visible: hovered && modelData.description.length > 0
                            ToolTip.text: modelData.description
                            onClicked: closet.toggleItem(modelData)
                            TapHandler {
                                acceptedButtons: Qt.RightButton
                                onTapped: closet.showMenu(itemTile.modelData.id, false)
                            }
                            // Selection number; filled + check mark for the one being worn
                            Rectangle {
                                visible: itemTile.number > 0
                                anchors.top: parent.top
                                anchors.right: parent.right
                                anchors.margins: 6
                                width: 20
                                height: 20
                                radius: 10
                                color: itemTile.worn ? AppTheme.accent : AppTheme.background
                                border.color: itemTile.waiting ? AppTheme.textMuted : AppTheme.accent
                                // waiting in line (past the first 5): muted number
                                Label {
                                    anchors.centerIn: parent
                                    text: itemTile.worn ? "✓" : itemTile.number
                                    font.pixelSize: 11
                                    font.weight: Font.DemiBold
                                    color: itemTile.worn ? "#FFFFFF" : (itemTile.waiting ? AppTheme.textMuted : AppTheme.accentText)
                                }
                            }
                            contentItem: ColumnLayout {
                                spacing: 0
                                Rectangle {
                                    Layout.alignment: Qt.AlignLeft
                                    implicitWidth: ownerLabel.implicitWidth + 12
                                    implicitHeight: ownerLabel.implicitHeight + 4
                                    radius: height / 2
                                    color: itemTile.modelData.owner === "" ? AppTheme.selected : AppTheme.accentSoft
                                    Label {
                                        id: ownerLabel
                                        anchors.centerIn: parent
                                        text: itemTile.modelData.ownerName
                                        font.pixelSize: 10
                                        font.weight: Font.DemiBold
                                        color: itemTile.modelData.owner === "" ? "#C9CED6" : AppTheme.accentText
                                    }
                                }
                                Item { Layout.fillHeight: true }
                                Label {
                                    Layout.fillWidth: true
                                    text: itemTile.modelData.name
                                    elide: Text.ElideRight
                                    font.pixelSize: 11
                                    color: "#C9CED6"
                                }
                            }
                        }
                    }

                    Tile {
                        Layout.preferredWidth: itemGrid.cell
                        Layout.preferredHeight: itemGrid.cell
                        dashed: true
                        text: "+"
                        font.pixelSize: 22
                        Accessible.name: qsTr("Upload item")
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Upload a %1 item").arg(closet.category)
                        onClicked: closet.uploadRequested("item", closet.category)
                    }
                }
            }
        }
    }

    Menu {
        id: assetMenu
        property string assetId
        property bool isCharacter
        MenuItem {
            text: qsTr("Edit…")
            onTriggered: assetMenu.isCharacter ? editDialog.editCharacter(assetMenu.assetId)
                                               : editDialog.editItem(assetMenu.assetId)
        }
        MenuItem {
            text: qsTr("Delete…")
            onTriggered: {
                deleteDialog.assetId = assetMenu.assetId
                deleteDialog.isCharacter = assetMenu.isCharacter
                deleteDialog.open()
            }
        }
    }

    // Right-click on a drawer: delete it (only empty drawers the user added)
    Menu {
        id: categoryMenu
        property string category
        property bool builtIn
        property int itemCount
        // opens where the tile was right-clicked
        function openFor(name, tile, position) {
            category = name
            builtIn = AssetStore.isDefaultCategory(name)
            itemCount = AssetStore.categoryItemCount(name)
            popup(tile, position.x, position.y)
        }
        MenuItem {
            text: categoryMenu.builtIn ? qsTr("Built-in drawer")
                  : categoryMenu.itemCount > 0 ? qsTr("Has %n item(s): empty it first", "", categoryMenu.itemCount)
                  : qsTr("Delete \u201C%1\u201D").arg(categoryMenu.category)
            enabled: !categoryMenu.builtIn && categoryMenu.itemCount === 0
            onTriggered: AssetStore.removeCategory(categoryMenu.category)
        }
    }

    EditAssetDialog { id: editDialog }

    Dialog {
        id: deleteDialog
        property string assetId
        property bool isCharacter
        readonly property var asset: AssetStore.revision >= 0
                                     ? (isCharacter ? AssetStore.character(assetId) : AssetStore.item(assetId)) : ({})
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 380
        modal: true
        title: isCharacter ? qsTr("Delete character?") : qsTr("Delete item?")
        standardButtons: Dialog.Cancel | Dialog.Ok
        background: Rectangle { radius: 8; color: AppTheme.panel; border.color: AppTheme.border }
        Label {
            width: parent.width
            wrapMode: Text.Wrap
            color: AppTheme.text
            text: {
                const name = deleteDialog.asset.name !== undefined ? deleteDialog.asset.name : ""
                if (!deleteDialog.isCharacter)
                    return qsTr("\"%1\" and its files will be deleted from the library. The original file on your computer is kept.").arg(name)
                const owned = AssetStore.ownedItemCount(deleteDialog.assetId)
                return owned > 0
                    ? qsTr("\"%1\" will be deleted from the library. Their %2 item(s) will move to All.").arg(name).arg(owned)
                    : qsTr("\"%1\" and its files will be deleted from the library. The original file on your computer is kept.").arg(name)
            }
        }
        onAccepted: {
            if (isCharacter) {
                AssetStore.removeCharacter(assetId)    // shows the default mesh if it was loaded
            } else {
                AssetStore.removeItem(assetId)
            }
        }
    }

    Popup {
        id: addCategoryPopup
        anchors.centerIn: parent
        width: 260
        modal: true
        focus: true
        onOpened: { categoryName.clear(); categoryName.forceActiveFocus() }
        background: Rectangle { radius: 8; color: AppTheme.panelRaised; border.color: AppTheme.border }
        contentItem: ColumnLayout {
            spacing: 10
            Label { text: qsTr("New category"); font.weight: Font.DemiBold; color: AppTheme.text }
            TextField {
                id: categoryName
                Layout.fillWidth: true
                placeholderText: qsTr("e.g. Jackets")
                onAccepted: addButton.clicked()
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                Button { text: qsTr("Cancel"); onClicked: addCategoryPopup.close() }
                Button {
                    id: addButton
                    text: qsTr("Add")
                    enabled: categoryName.text.trim().length > 0
                    onClicked: {
                        AssetStore.addCategory(categoryName.text)
                        addCategoryPopup.close()
                    }
                }
            }
        }
    }
}
