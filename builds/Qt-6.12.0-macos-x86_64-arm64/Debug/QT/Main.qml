pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    width: 1440
    height: 900
    minimumWidth: 960
    minimumHeight: 600
    visible: true
    title: qsTr("Asset Library")
    color: AppTheme.background

    // We draw our own title bar (with minimize / maximize / exit on the right)
    flags: Qt.Window | Qt.FramelessWindowHint

    palette.window: AppTheme.panel
    palette.windowText: AppTheme.text
    palette.base: AppTheme.background
    palette.alternateBase: AppTheme.panelRaised
    palette.text: AppTheme.text
    palette.button: AppTheme.panelRaised
    palette.buttonText: AppTheme.text
    palette.highlight: AppTheme.accent
    palette.highlightedText: "#FFFFFF"
    palette.placeholderText: AppTheme.textMuted
    palette.light: AppTheme.selected
    palette.midlight: AppTheme.hover
    palette.mid: AppTheme.border
    palette.dark: AppTheme.background
    palette.shadow: "#000000"
    palette.toolTipBase: AppTheme.panelRaised
    palette.toolTipText: AppTheme.text

    property bool closetOpen: true

    // Keep the window inside the usable screen area (below the macOS menu bar)
    Component.onCompleted: WindowControls.fitToScreen(root)

    function showError(message) {
        showMessage(message, true)
    }

    function showMessage(message, isError) {
        errorToast.isError = isError
        errorText.text = message
        errorToast.visible = true
        errorTimer.restart()
    }

    // The closet decides which character and clothes are shown; the viewport loads them
    Connections {
        target: AssetStore
        function onOutfitChanged() { view3d.setOutfit(AssetStore.outfit) }
        function onLoadCharacterRequested(file, textures) {
            if (file.toString() === "")
                view3d.loadDefaultMesh()
            else
                view3d.loadModel(file, textures)
        }
        function onSyncMessage(text, isError) { root.showMessage(text, isError) }
    }

    // The agent picks clothes; it only says something when it found nothing
    Connections {
        target: Backend
        function onAgentFinished(action, ids, reply, sendToBlender) {
            if (action !== "none")
                AssetStore.applyAgentResult(action, ids)
            if (reply.length > 0)
                chat.addAgentMessage(reply)
            // "send this to Blender" in the chat presses File → Send to Blender
            if (sendToBlender)
                root.sendToBlender(true)
        }
        function onAgentFailed(message) { chat.addAgentMessage(message) }
        // What a Classify drawing was understood as (the full JSON is in the console)
        function onSketchDescribed(summary, json) { chat.addSketchMessage(summary) }
        function onAgentBusyChanged() {
            if (!Backend.agentBusy && root.sketchPending) {
                root.sketchPending = false
                root.sendSketch()
            }
        }
    }

    // Classify drawings: sent once the user pauses; if the agent is still busy, sent after it
    property bool sketchPending: false
    function sendSketch() {
        if (Backend.agentBusy) {
            sketchPending = true
            return
        }
        const strokes = drawing.sketchStrokes(view3d.characterRect)
        if (strokes.length > 0)
            Backend.sendSketch(strokes, AssetStore.currentCharacterId, AssetStore.selectedIds())
    }

    component CarouselArrow: Button {
        id: arrow
        property string iconPath
        implicitWidth: 44
        implicitHeight: 44
        hoverEnabled: true
        focusPolicy: Qt.NoFocus
        background: Rectangle {
            radius: height / 2
            color: arrow.down ? AppTheme.accent : (arrow.hovered ? "#3A4150" : Qt.rgba(0.137, 0.153, 0.184, 0.9))
            border.color: AppTheme.border
        }
        contentItem: Item {
            Icon { anchors.centerIn: parent; width: arrow.width * 0.45; height: width; path: arrow.iconPath }
        }
    }

    Shortcut {
        sequence: "Ctrl+U"
        onActivated: uploadDialog.openFor("character", "")
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TitleBar {
            Layout.fillWidth: true
            appWindow: root
            viewport: view3d
            onUploadRequested: uploadDialog.openFor("character", "")
            onExportRequested: exportDialog.openDialog()
            onSettingsRequested: settingsWindow.openSettings()
            onRefreshRequested: root.refreshAll()
            onSendToBlenderRequested: root.sendToBlender()
        }

        SplitView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            orientation: Qt.Vertical

            handle: Rectangle {
                implicitHeight: 4
                color: SplitHandle.pressed || SplitHandle.hovered ? AppTheme.accent : AppTheme.borderSoft
            }

            SplitView {
                SplitView.fillHeight: true
                SplitView.minimumHeight: 240
                orientation: Qt.Horizontal

                handle: Rectangle {
                    implicitWidth: 4
                    color: SplitHandle.pressed || SplitHandle.hovered ? AppTheme.accent : AppTheme.borderSoft
                }

                // ---- 3D viewport ----
                Item {
                    id: viewportArea
                    SplitView.fillWidth: true
                    SplitView.minimumWidth: 320
                    clip: true

                    Viewport {
                        id: view3d
                        anchors.fill: parent
                        onLoadFailed: (message) => root.showError(message)
                    }

                    AnnotationLayer {
                        id: drawing
                        anchors.fill: parent
                        active: view3d.tool === Viewport.Annotate
                        onSketchReady: root.sendSketch()
                    }

                    Label {
                        anchors.top: parent.top
                        anchors.topMargin: 12
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: view3d.loading ? qsTr("Loading…") : view3d.modelName
                        color: AppTheme.textMuted
                        font.pixelSize: AppTheme.smallFontSize
                    }

                    // Carousel: arrows beside a worn item when several of its category are selected
                    Repeater {
                        model: view3d.attireRects
                        delegate: Item {
                            id: carousel
                            required property var modelData
                            readonly property string category: modelData.category
                            // selected: all picked; count: the ones in the carousel (5 at most); the rest wait in line
                            readonly property int selected: AssetStore.revision >= 0 ? AssetStore.selectedCount(category) : 0
                            readonly property int count: AssetStore.revision >= 0 ? AssetStore.showingCount(category) : 0
                            readonly property int waiting: selected - count
                            readonly property int number: AssetStore.revision >= 0 ? AssetStore.activeNumber(category) : 0
                            // keep the arrows on screen, clear of the tool strip and the closet tab
                            readonly property real centerY: Math.max(60, Math.min(viewportArea.height - 80,
                                                                 modelData.y + modelData.height / 2 - 22))
                            readonly property real leftX: Math.max(84, modelData.x - 56)
                            readonly property real rightX: Math.min(viewportArea.width - 44 - 40, modelData.x + modelData.width + 12)

                            anchors.fill: parent
                            visible: selected > 0 && view3d.tool !== Viewport.Annotate

                            CarouselArrow {
                                visible: carousel.selected > 1
                                x: carousel.leftX
                                y: carousel.centerY
                                iconPath: "M15 18l-6-6 6-6"
                                Accessible.name: qsTr("Previous %1").arg(carousel.category)
                                onClicked: AssetStore.cycle(carousel.category, -1)
                            }
                            CarouselArrow {
                                visible: carousel.selected > 1
                                x: carousel.rightX
                                y: carousel.centerY
                                iconPath: "M9 18l6-6-6-6"
                                Accessible.name: qsTr("Next %1").arg(carousel.category)
                                onClicked: AssetStore.cycle(carousel.category, 1)
                            }
                            // X: take off the worn one; the next in line (e.g. #6) moves into the carousel
                            CarouselArrow {
                                // under the left arrow, or in its place when this is the only one
                                x: carousel.leftX + 22 - width / 2
                                y: carousel.selected > 1 ? carousel.centerY + 50 : carousel.centerY + 6
                                implicitWidth: 32
                                implicitHeight: 32
                                iconPath: "M7 7l10 10M17 7L7 17"
                                Accessible.name: qsTr("Take off this %1").arg(carousel.category)
                                ToolTip.visible: hovered
                                ToolTip.delay: 400
                                ToolTip.text: carousel.waiting > 0 ? qsTr("Take off · the next one in line comes in")
                                                                   : qsTr("Take off")
                                onClicked: AssetStore.removeWorn(carousel.category)
                            }
                            Rectangle {
                                visible: carousel.selected > 1
                                x: carousel.rightX + 22 - width / 2
                                y: carousel.centerY + 50
                                width: countLabel.implicitWidth + 16
                                height: countLabel.implicitHeight + 6
                                radius: height / 2
                                color: Qt.rgba(0.137, 0.153, 0.184, 0.9)
                                border.color: AppTheme.border
                                Label {
                                    id: countLabel
                                    anchors.centerIn: parent
                                    text: carousel.category + " " + carousel.number + "/" + carousel.count
                                          + (carousel.waiting > 0 ? qsTr(" · %1 waiting").arg(carousel.waiting) : "")
                                    font.pixelSize: 11
                                    color: AppTheme.text
                                }
                            }
                        }
                    }

                    ToolStrip {
                        anchors.left: parent.left
                        anchors.leftMargin: 14
                        anchors.verticalCenter: parent.verticalCenter
                        viewport: view3d
                        annotation: drawing
                    }

                    // "Closet" tab on the divider: opens / closes the closet panel
                    Button {
                        id: closetHandle
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        width: 28
                        height: 110
                        hoverEnabled: true
                        onClicked: root.closetOpen = !root.closetOpen
                        ToolTip.visible: hovered
                        ToolTip.text: root.closetOpen ? qsTr("Close closet") : qsTr("Open closet")
                        background: Rectangle {
                            color: closetHandle.down ? "#3B7BEA" : AppTheme.accent
                            radius: 8
                            // square off the right side so it sits flush with the divider
                            Rectangle {
                                width: 8
                                height: parent.height
                                anchors.right: parent.right
                                color: parent.color
                            }
                        }
                        contentItem: Item {
                            Text {
                                anchors.centerIn: parent
                                rotation: -90
                                text: qsTr("CLOSET")
                                color: "#FFFFFF"
                                font.pixelSize: AppTheme.smallFontSize
                                font.bold: true
                                font.letterSpacing: 1.5
                            }
                        }
                    }

                    // Error message (bad model file, missing texture...)
                    Rectangle {
                        id: errorToast
                        property bool isError: true
                        visible: false
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 16
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: Math.min(parent.width - 120, errorText.implicitWidth + 32)
                        height: errorText.implicitHeight + 20
                        radius: AppTheme.radius
                        color: isError ? "#4A1E1A" : AppTheme.panelRaised
                        border.color: isError ? AppTheme.danger : AppTheme.accent
                        Label {
                            id: errorText
                            anchors.fill: parent
                            anchors.margins: 10
                            wrapMode: Text.Wrap
                            color: AppTheme.text
                        }
                        Timer {
                            id: errorTimer
                            interval: 6000
                            onTriggered: errorToast.visible = false
                        }
                    }
                }

                // ---- Closet ----
                ClosetPanel {
                    id: closet
                    visible: root.closetOpen
                    SplitView.preferredWidth: 330
                    SplitView.minimumWidth: 260
                    viewport: view3d
                    onUploadRequested: (type, category) => uploadDialog.openFor(type, category)
                    onMessage: (text) => root.showMessage(text, false)
                }
            }

            // ---- Agent chat ----
            // Drags down to just its tab row, and no taller than its default height
            ChatPanel {
                id: chat
                readonly property int defaultHeight: 220
                SplitView.preferredHeight: defaultHeight
                SplitView.minimumHeight: headerHeight
                SplitView.maximumHeight: defaultHeight
                onMessageSent: (text) => Backend.sendAgentCommand(text, AssetStore.currentCharacterId,
                                                                  AssetStore.selectedIds())
                onToggleRequested: SplitView.preferredHeight = collapsed ? defaultHeight : headerHeight
            }
        }
    }

    UploadModelDialog {
        id: uploadDialog
        viewport: view3d
        onItemAdded: (category) => {
            root.closetOpen = true
            closet.showCategory(category)
        }
        onCharacterAdded: root.closetOpen = true
    }

    ExportDialog {
        id: exportDialog
        viewport: view3d
        onMessage: (text, isError) => root.showMessage(text, isError)
    }

    // File → Send to Blender: the character (if shown) and the clothes being worn. Only items
    // already saved in the database can go (Blender downloads them from the backend).
    // fromChat: Blender's answer ("Sent to Blender…" or what went wrong) also goes in the chat
    property bool blenderReplyToChat: false
    function sendToBlender(fromChat) {
        root.blenderReplyToChat = fromChat === true
        const saved = /^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/i
        const character = view3d.showCharacter ? AssetStore.currentCharacterId : ""
        // what is worn, even if a file is still downloading (Blender gets it from the backend)
        const worn = AssetStore.wornIds()
        const items = worn.filter(id => saved.test(id))
        if ((character !== "" && !saved.test(character)) || items.length < worn.length)
            root.showMessage(qsTr("Some models aren't saved to the database yet, so they were left out."), true)
        Blender.sendOutfit(saved.test(character) ? character : "", items)
    }
    Shortcut {
        sequence: "Ctrl+B"
        onActivated: root.sendToBlender()
    }
    Connections {
        target: Blender
        function onMessage(text, isError) {
            root.showMessage(text, isError)
            if (root.blenderReplyToChat) {
                root.blenderReplyToChat = false
                chat.addAgentMessage(text)
            }
        }
    }

    // View → Refresh: drawers, characters, clothes and the API key status, from the backend.
    // Selected clothes stay selected (if they still exist) and the camera stays where it is.
    function refreshAll() {
        AssetStore.refresh()
        Backend.refreshApiKey()
    }
    Shortcut {
        sequences: ["Ctrl+R", "F5"]
        onActivated: root.refreshAll()
    }

    Shortcut {
        sequence: "Ctrl+E"
        onActivated: exportDialog.openDialog()
    }

    SettingsWindow {
        id: settingsWindow
        transientParent: root
        viewport: view3d
        onUploadRequested: uploadDialog.openFor("character", "")
    }

    // ---- Resizing the frameless window from its edges ----
    component ResizeArea: MouseArea {
        id: area
        required property int edges
        required property ApplicationWindow win
        property point pressPoint
        property rect startGeometry
        property bool systemResize: false

        enabled: !WindowControls.maximized && area.win.visibility !== Window.FullScreen
        hoverEnabled: true
        cursorShape: {
            const horizontal = edges & (Qt.LeftEdge | Qt.RightEdge)
            const vertical = edges & (Qt.TopEdge | Qt.BottomEdge)
            if (horizontal && vertical)
                return ((edges & Qt.LeftEdge) && (edges & Qt.TopEdge)) || ((edges & Qt.RightEdge) && (edges & Qt.BottomEdge))
                        ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor
            return horizontal ? Qt.SizeHorCursor : Qt.SizeVerCursor
        }

        onPressed: (mouse) => {
            systemResize = area.win.startSystemResize(edges)
            if (!systemResize) {
                pressPoint = area.mapToGlobal(mouse.x, mouse.y)
                startGeometry = Qt.rect(area.win.x, area.win.y, area.win.width, area.win.height)
            }
        }
        onPositionChanged: (mouse) => {
            if (!pressed || systemResize)
                return
            const p = area.mapToGlobal(mouse.x, mouse.y)
            const dx = p.x - pressPoint.x
            const dy = p.y - pressPoint.y
            let x = startGeometry.x, y = startGeometry.y
            let w = startGeometry.width, h = startGeometry.height
            if (edges & Qt.RightEdge) w = Math.max(area.win.minimumWidth, startGeometry.width + dx)
            if (edges & Qt.BottomEdge) h = Math.max(area.win.minimumHeight, startGeometry.height + dy)
            if (edges & Qt.LeftEdge) {
                w = Math.max(area.win.minimumWidth, startGeometry.width - dx)
                x = startGeometry.x + startGeometry.width - w
            }
            if (edges & Qt.TopEdge) {
                h = Math.max(area.win.minimumHeight, startGeometry.height - dy)
                y = startGeometry.y + startGeometry.height - h
            }
            area.win.setGeometry(x, y, w, h)
        }
    }

    readonly property int grip: 5
    ResizeArea { win: root; edges: Qt.LeftEdge; x: 0; y: root.grip; width: root.grip; height: root.height - 2 * root.grip }
    ResizeArea { win: root; edges: Qt.RightEdge; x: root.width - root.grip; y: root.grip; width: root.grip; height: root.height - 2 * root.grip }
    ResizeArea { win: root; edges: Qt.TopEdge; x: root.grip; y: 0; width: root.width - 2 * root.grip; height: root.grip }
    ResizeArea { win: root; edges: Qt.BottomEdge; x: root.grip; y: root.height - root.grip; width: root.width - 2 * root.grip; height: root.grip }
    ResizeArea { win: root; edges: Qt.LeftEdge | Qt.TopEdge; x: 0; y: 0; width: root.grip * 2; height: root.grip * 2 }
    ResizeArea { win: root; edges: Qt.RightEdge | Qt.TopEdge; x: root.width - root.grip * 2; y: 0; width: root.grip * 2; height: root.grip * 2 }
    ResizeArea { win: root; edges: Qt.LeftEdge | Qt.BottomEdge; x: 0; y: root.height - root.grip * 2; width: root.grip * 2; height: root.grip * 2 }
    ResizeArea { win: root; edges: Qt.RightEdge | Qt.BottomEdge; x: root.width - root.grip * 2; y: root.height - root.grip * 2; width: root.grip * 2; height: root.grip * 2 }
}
