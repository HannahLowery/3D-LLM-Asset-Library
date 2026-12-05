import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Top bar: menus on the left, shading toggles and window buttons on the right.
// Drag it to move the window, double-click to maximize.
Rectangle {
    id: bar
    required property ApplicationWindow appWindow
    required property Viewport viewport

    signal uploadRequested()
    signal exportRequested()
    signal settingsRequested()
    signal refreshRequested()
    signal sendToBlenderRequested()

    implicitHeight: 40
    color: AppTheme.panel

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: AppTheme.borderSoft
    }

    DragHandler {
        target: null
        onActiveChanged: if (active) bar.appWindow.startSystemMove()
    }
    TapHandler {
        onDoubleTapped: bar.toggleMaximized()
    }

    // Fills the usable screen area (showMaximized would slide under the macOS menu bar)
    function toggleMaximized() {
        WindowControls.toggleMaximized(appWindow)
    }

    component MenuButton: Button {
        id: menuButton
        flat: true
        hoverEnabled: true
        implicitHeight: 28
        leftPadding: 10
        rightPadding: 10
        font.pixelSize: AppTheme.fontSize
        background: Rectangle {
            radius: 4
            color: menuButton.down || menuButton.hovered || menuButton.highlighted ? AppTheme.hover : "transparent"
        }
        contentItem: Label {
            text: menuButton.text
            color: AppTheme.text
            font: menuButton.font
            verticalAlignment: Text.AlignVCenter
        }
    }

    component ShadingBall: Button {
        id: ball
        required property bool on
        required property color light
        required property color mid
        required property color dark
        hoverEnabled: true
        implicitWidth: 32
        implicitHeight: 28
        ToolTip.visible: hovered
        ToolTip.delay: 400
        background: Rectangle {
            radius: 4
            color: ball.on ? AppTheme.selected : (ball.hovered ? AppTheme.hover : "transparent")
        }
        contentItem: Item {
            Rectangle {
                anchors.centerIn: parent
                width: 16
                height: 16
                radius: 8
                gradient: Gradient {
                    orientation: Gradient.Vertical
                    GradientStop { position: 0.0; color: ball.light }
                    GradientStop { position: 0.55; color: ball.mid }
                    GradientStop { position: 1.0; color: ball.dark }
                }
            }
        }
    }

    component WindowButton: Button {
        id: winButton
        property string iconPath
        property bool danger: false
        hoverEnabled: true
        implicitWidth: 46
        implicitHeight: 40
        background: Rectangle {
            color: winButton.hovered ? (winButton.danger ? AppTheme.danger : AppTheme.hover) : "transparent"
        }
        contentItem: Item {
            Icon {
                anchors.centerIn: parent
                width: 14
                height: 14
                lineWidth: 1.6
                path: winButton.iconPath
                color: winButton.hovered && winButton.danger ? "#FFFFFF" : "#C9CED6"
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        spacing: 4

        Label {
            text: qsTr("Asset Library")
            color: "#FFFFFF"
            font.pixelSize: AppTheme.fontSize
            font.weight: Font.DemiBold
            Layout.rightMargin: 12
        }

        MenuButton {
            id: fileButton
            text: qsTr("File")
            highlighted: fileMenu.visible
            onClicked: fileMenu.open()
            Menu {
                id: fileMenu
                y: fileButton.height + 4
                MenuItem {
                    text: qsTr("Upload Model…")
                    onTriggered: bar.uploadRequested()
                }
                MenuItem {
                    text: qsTr("Export…")
                    onTriggered: bar.exportRequested()
                }
                MenuItem {
                    // Imports the character and the clothes it's wearing into Blender (add-on)
                    text: Qt.platform.os === "osx" ? qsTr("Send to Blender  (⌘B)") : qsTr("Send to Blender  (Ctrl+B)")
                    enabled: !Blender.busy
                    onTriggered: bar.sendToBlenderRequested()
                }
                MenuSeparator {}
                MenuItem {
                    text: qsTr("Exit")
                    onTriggered: Qt.quit()
                }
            }
        }

        MenuButton {
            id: viewButton
            text: qsTr("View")
            highlighted: viewMenu.visible
            onClicked: viewMenu.open()
            Menu {
                id: viewMenu
                y: viewButton.height + 4
                MenuItem {
                    // Reload everything from the database, so changes other people made show up
                    text: Qt.platform.os === "osx" ? qsTr("Refresh  (⌘R)") : qsTr("Refresh  (Ctrl+R)")
                    onTriggered: bar.refreshRequested()
                }
                MenuSeparator {}
                MenuItem {
                    text: qsTr("Gizmos")
                    checkable: true
                    checked: bar.viewport.showGizmos
                    onToggled: bar.viewport.showGizmos = checked
                }
                MenuItem {
                    text: qsTr("Reset Camera")
                    onTriggered: bar.viewport.resetCamera()
                }
            }
        }

        MenuButton {
            text: qsTr("Settings")
            onClicked: bar.settingsRequested()
        }

        Item { Layout.fillWidth: true }

        // Blender-style viewport shading: material preview on / off
        Rectangle {
            color: AppTheme.background
            radius: AppTheme.radius
            border.color: AppTheme.borderSoft
            implicitWidth: shadingRow.implicitWidth + 8
            implicitHeight: 34
            RowLayout {
                id: shadingRow
                anchors.centerIn: parent
                spacing: 4
                ShadingBall {
                    on: bar.viewport.materialPreview
                    light: "#FFE3C4"; mid: "#E07B39"; dark: "#6B2E0E"
                    ToolTip.text: qsTr("Material preview")
                    onClicked: bar.viewport.materialPreview = true
                }
                ShadingBall {
                    on: !bar.viewport.materialPreview
                    light: "#F2F2F2"; mid: "#9A9A9A"; dark: "#4A4A4A"
                    ToolTip.text: qsTr("Solid shading")
                    onClicked: bar.viewport.materialPreview = false
                }
            }
        }

        Item { implicitWidth: 12 }

        WindowButton {
            iconPath: "M3 12h18"
            onClicked: bar.appWindow.showMinimized()
            Accessible.name: qsTr("Minimize")
        }
        WindowButton {
            iconPath: WindowControls.maximized
                      ? "M7 3h14v14M3 7h14v14H3z"
                      : "M3 3h18v18H3z"
            onClicked: bar.toggleMaximized()
            Accessible.name: qsTr("Maximize")
        }
        WindowButton {
            iconPath: "M4 4l16 16M20 4L4 20"
            danger: true
            onClicked: Qt.quit()
            Accessible.name: qsTr("Exit")
        }
    }
}
