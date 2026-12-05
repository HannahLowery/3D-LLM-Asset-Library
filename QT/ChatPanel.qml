pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Bottom panel for talking to the agent. Main.qml sends each message to the backend
// (Backend.sendAgentCommand); the agent only answers when it can't find what was asked for.
Rectangle {
    id: panel
    color: "#1F2329"

    // Emitted for every message the user sends; connect the agent backend here
    signal messageSent(string text)
    // The collapse / expand button on the tab row
    signal toggleRequested()

    // Height of the tab row: the panel can shrink down to just this
    readonly property int headerHeight: 32
    readonly property bool collapsed: height <= headerHeight + 4

    clip: true

    // Lets the backend post the agent's reply
    function addAgentMessage(text) {
        messages.append({ role: "agent", message: text })
        list.positionViewAtEnd()
    }

    // What a Classify drawing was read as, shown as the user's own message
    function addSketchMessage(summary) {
        messages.append({ role: "sketch", message: summary })
        list.positionViewAtEnd()
    }

    function send() {
        const text = input.text.trim()
        if (text.length === 0)
            return
        messages.append({ role: "user", message: text })
        input.clear()
        list.positionViewAtEnd()
        panel.messageSent(text)
    }

    ListModel { id: messages }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Tab row
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 32
            color: "transparent"
            Label {
                id: tabLabel
                x: 14
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("AGENT CHAT")
                color: "#FFFFFF"
                font.pixelSize: 11
                font.letterSpacing: 0.7
            }
            Rectangle {
                x: tabLabel.x
                anchors.bottom: parent.bottom
                width: tabLabel.width
                height: 2
                color: AppTheme.accent
            }
            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 1
                color: "#2E333D"
            }
            // Collapse to the tab row / expand back
            Button {
                id: collapseButton
                anchors.right: parent.right
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                implicitWidth: 26
                implicitHeight: 26
                hoverEnabled: true
                focusPolicy: Qt.NoFocus
                onClicked: panel.toggleRequested()
                Accessible.name: panel.collapsed ? qsTr("Expand chat") : qsTr("Collapse chat")
                ToolTip.visible: hovered
                ToolTip.delay: 400
                ToolTip.text: Accessible.name
                background: Rectangle {
                    radius: 4
                    color: collapseButton.hovered ? AppTheme.hover : "transparent"
                }
                contentItem: Item {
                    Icon {
                        anchors.centerIn: parent
                        width: 16
                        height: 16
                        path: panel.collapsed ? "M6 15l6-6 6 6" : "M6 9l6 6 6-6"
                    }
                }
            }
            // Double-click the tab row to collapse / expand too
            TapHandler {
                onDoubleTapped: panel.toggleRequested()
            }
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 10
            clip: true
            spacing: 8
            model: messages
            ScrollBar.vertical: ScrollBar {}
            delegate: Text {
                required property string role
                required property string message
                width: ListView.view.width
                wrapMode: Text.Wrap
                textFormat: Text.StyledText
                color: AppTheme.text
                font.pixelSize: AppTheme.fontSize
                // StyledText: escape the user's text before adding the colored name
                text: "<b><font color='" + (role === "agent" ? AppTheme.agent : AppTheme.accentText) + "'>"
                      + (role === "user" ? qsTr("You") : (role === "sketch" ? qsTr("Your drawing") : qsTr("Agent")))
                      + "</font></b>&nbsp;&nbsp;"
                      + message.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;")
            }
        }

        // Working… / backend status
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 14
            Layout.rightMargin: 14
            Layout.bottomMargin: 6
            visible: Backend.agentBusy || !Backend.online
            spacing: 8
            BusyIndicator {
                implicitWidth: 16
                implicitHeight: 16
                running: Backend.agentBusy
                visible: Backend.agentBusy
            }
            Label {
                Layout.fillWidth: true
                elide: Text.ElideRight
                color: AppTheme.textMuted
                font.pixelSize: AppTheme.smallFontSize
                text: Backend.agentBusy ? qsTr("Looking through the closet…") : Backend.status
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 14
            Layout.rightMargin: 14
            Layout.bottomMargin: 12
            spacing: 8

            TextField {
                id: input
                Layout.fillWidth: true
                implicitHeight: 36
                placeholderText: qsTr("Ask the agent, e.g. \"select all blue pants\" or \"show all red striped shirts\"")
                onAccepted: if (!Backend.agentBusy) panel.send()
                background: Rectangle {
                    radius: AppTheme.radius
                    color: AppTheme.panelRaised
                    border.color: input.activeFocus ? AppTheme.accent : AppTheme.border
                }
            }
            Button {
                id: sendButton
                text: qsTr("Send")
                implicitHeight: 36
                enabled: input.text.trim().length > 0 && !Backend.agentBusy
                onClicked: panel.send()
                background: Rectangle {
                    radius: AppTheme.radius
                    color: sendButton.enabled ? AppTheme.accent : AppTheme.hover
                }
                contentItem: Label {
                    text: sendButton.text
                    color: "#FFFFFF"
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }
}
