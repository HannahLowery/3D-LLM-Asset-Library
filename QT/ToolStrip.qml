pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Floating tool buttons on the left of the viewport
Rectangle {
    id: strip
    required property Viewport viewport
    required property AnnotationLayer annotation

    implicitWidth: column.implicitWidth + 12
    implicitHeight: column.implicitHeight + 12
    radius: 10
    color: Qt.rgba(0.137, 0.153, 0.184, 0.92)
    border.color: AppTheme.border

    readonly property var tools: [
        { tool: Viewport.Rotate, label: qsTr("Rotate (drag to orbit)"),
          path: "M21 12a9 9 0 1 1-3-6.7M21 4v5h-5" },
        { tool: Viewport.Move, label: qsTr("Move (drag to pan)"),
          path: "M12 2v20M2 12h20M12 2l-3 3M12 2l3 3M12 22l-3-3M12 22l3-3M2 12l3-3M2 12l3 3M22 12l-3-3M22 12l-3 3" },
        { tool: Viewport.Annotate, label: qsTr("Annotate (draw on the view)"),
          path: "M12 20h9M16.5 3.5a2.1 2.1 0 0 1 3 3L7 19l-4 1 1-4z" },
        { tool: Viewport.Fly, label: qsTr("Camera (drag to look, WASD to fly)"),
          path: "M23 19a2 2 0 0 1-2 2H3a2 2 0 0 1-2-2V8a2 2 0 0 1 2-2h4l2-3h6l2 3h4a2 2 0 0 1 2 2zM12 17a4 4 0 1 0 0-8 4 4 0 0 0 0 8z" }
    ]

    component ToolButtonIcon: Button {
        id: iconButton
        property string iconPath
        property string label
        property bool active: false
        implicitWidth: 44
        implicitHeight: 44
        hoverEnabled: true
        focusPolicy: Qt.NoFocus
        ToolTip.visible: hovered
        ToolTip.delay: 300
        ToolTip.text: label
        Accessible.name: label
        background: Rectangle {
            radius: 8
            color: iconButton.active ? AppTheme.accent : (iconButton.hovered ? "#3A4150" : "transparent")
            opacity: iconButton.enabled ? 1 : 0.4
        }
        contentItem: Item {
            Icon {
                anchors.centerIn: parent
                width: 20
                height: 20
                path: iconButton.iconPath
                color: iconButton.active ? "#FFFFFF" : AppTheme.text
                opacity: iconButton.enabled ? 1 : 0.4
            }
        }
    }

    // Annotate options, shown next to the pencil while it is selected:
    // pen / eraser / clear, Freeform vs Classify, and the pen colors
    Rectangle {
        id: drawPanel
        readonly property bool classify: strip.annotation.purpose === "classify"
        visible: strip.viewport.tool === Viewport.Annotate
        x: strip.width + 8
        y: 6 + 2 * (44 + 4) - 22
        implicitWidth: drawColumn.implicitWidth + 16
        implicitHeight: drawColumn.implicitHeight + 16
        radius: 10
        color: strip.color
        border.color: AppTheme.border

        ColumnLayout {
            id: drawColumn
            anchors.centerIn: parent
            spacing: 8

            RowLayout {
                spacing: 4
                ToolButtonIcon {
                    label: qsTr("Pen")
                    iconPath: "M12 20h9M16.5 3.5a2.1 2.1 0 0 1 3 3L7 19l-4 1 1-4z"
                    active: strip.annotation.mode === "pen"
                    onClicked: strip.annotation.mode = "pen"
                }
                ToolButtonIcon {
                    label: qsTr("Eraser")
                    iconPath: "M7 21h13M5.4 13.6l8.2-8.2a2 2 0 0 1 2.8 0l3.2 3.2a2 2 0 0 1 0 2.8L12 19H8.8l-3.4-3.4a1.4 1.4 0 0 1 0-2zM9.5 9.5l5 5"
                    active: strip.annotation.mode === "eraser"
                    onClicked: strip.annotation.mode = "eraser"
                }
                ToolButtonIcon {
                    label: qsTr("Clear drawing")
                    iconPath: "M3 6h18M8 6V4h8v2M6 6l1 14h10l1-14M10 11v6M14 11v6"
                    enabled: strip.annotation.hasDrawing
                    onClicked: strip.annotation.clear()
                }
                // Classify: done drawing, find the matching clothes
                ToolButtonIcon {
                    visible: drawPanel.classify
                    label: qsTr("Done: select the clothes I drew")
                    iconPath: "M4 12.5l5 5L20 6.5"
                    active: enabled
                    enabled: strip.annotation.hasSketch && !Backend.agentBusy
                    onClicked: strip.annotation.submitSketch()
                }
                Rectangle { implicitWidth: 1; implicitHeight: 28; color: AppTheme.border }

                // Freeform: just draw. Classify: the drawing picks clothes
                Repeater {
                    model: [
                        { purpose: "freeform", text: qsTr("Freeform"), tip: qsTr("Just draw; nothing is classified") },
                        { purpose: "classify", text: qsTr("Classify"),
                          tip: qsTr("Draw clothes on the character (colors, stripes, sleeve and leg length) and the matching items are selected") },
                    ]
                    delegate: Button {
                        id: purposeButton
                        required property var modelData
                        readonly property bool current: strip.annotation.purpose === modelData.purpose
                        implicitHeight: 32
                        hoverEnabled: true
                        focusPolicy: Qt.NoFocus
                        text: modelData.text
                        onClicked: strip.annotation.purpose = modelData.purpose
                        ToolTip.visible: hovered
                        ToolTip.delay: 300
                        ToolTip.text: modelData.tip
                        background: Rectangle {
                            radius: 6
                            color: purposeButton.current ? AppTheme.accent
                                                         : (purposeButton.hovered ? "#3A4150" : "transparent")
                            border.color: purposeButton.current ? AppTheme.accent : AppTheme.border
                        }
                        contentItem: Label {
                            text: purposeButton.text
                            color: purposeButton.current ? "#FFFFFF" : AppTheme.text
                            font.pixelSize: AppTheme.smallFontSize
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            leftPadding: 6
                            rightPadding: 6
                        }
                    }
                }
            }

            // Pen colors (their names go into the Classify JSON)
            Flow {
                Layout.preferredWidth: 6 * 26
                spacing: 6
                Repeater {
                    model: strip.annotation.colors
                    delegate: Rectangle {
                        id: swatch
                        required property var modelData
                        readonly property bool current: strip.annotation.penColorName === modelData.name
                        width: 20
                        height: 20
                        radius: 10
                        color: modelData.color
                        border.width: current ? 2 : 1
                        border.color: current ? "#FFFFFF" : AppTheme.border
                        Accessible.name: modelData.name
                        MouseArea {
                            id: swatchMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                strip.annotation.penColor = swatch.modelData.color
                                strip.annotation.penColorName = swatch.modelData.name
                                strip.annotation.mode = "pen"
                            }
                        }
                        ToolTip.visible: swatchMouse.containsMouse
                        ToolTip.delay: 300
                        ToolTip.text: modelData.name
                    }
                }
            }

            Label {
                visible: drawPanel.classify
                Layout.preferredWidth: 6 * 26 + 140
                wrapMode: Text.Wrap
                color: AppTheme.textMuted
                font.pixelSize: 11
                text: Backend.agentBusy ? qsTr("Matching your drawing…")
                                        : qsTr("Draw on the character from the front (View → Reset Camera), then press ✓. "
                                               + "Use a second color for stripes; draw sleeves as far down the arm as they go.")
            }
        }
    }

    ColumnLayout {
        id: column
        anchors.centerIn: parent
        spacing: 4

        Repeater {
            model: strip.tools
            delegate: Button {
                id: toolButton
                required property var modelData
                readonly property bool active: strip.viewport.tool === modelData.tool
                implicitWidth: 44
                implicitHeight: 44
                hoverEnabled: true
                focusPolicy: Qt.NoFocus
                onClicked: strip.viewport.tool = modelData.tool
                ToolTip.visible: hovered
                ToolTip.delay: 300
                ToolTip.text: modelData.label
                Accessible.name: modelData.label
                background: Rectangle {
                    radius: 8
                    color: toolButton.active ? AppTheme.accent : (toolButton.hovered ? "#3A4150" : "transparent")
                }
                contentItem: Item {
                    Icon {
                        anchors.centerIn: parent
                        width: 20
                        height: 20
                        path: toolButton.modelData.path
                        color: toolButton.active ? "#FFFFFF" : AppTheme.text
                    }
                }
            }
        }

        // Divider, then the character visibility toggle (not a tool)
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: 28
            implicitHeight: 1
            color: AppTheme.border
        }
        ToolButtonIcon {
            readonly property bool shown: strip.viewport.showCharacter
            label: shown ? qsTr("Hide character (show only the clothes)") : qsTr("Show character")
            iconPath: shown
                      ? "M1 12s4-7 11-7 11 7 11 7-4 7-11 7S1 12 1 12zM12 15a3 3 0 1 0 0-6 3 3 0 0 0 0 6z"
                      : "M1 12s4-7 11-7c2 0 3.8.6 5.3 1.4M23 12s-4 7-11 7c-2 0-3.8-.6-5.3-1.4M9.9 9.9a3 3 0 0 0 4.2 4.2M3 3l18 18"
            onClicked: strip.viewport.showCharacter = !shown
        }
    }
}
