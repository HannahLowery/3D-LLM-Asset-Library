pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// Settings: Camera, Lighting, Models & Textures, API Key, Users, Plugins.
// Camera and Lighting edits are applied with the Apply button.
ApplicationWindow {
    id: win
    required property Viewport viewport
    signal uploadRequested()

    title: qsTr("Settings")
    width: 640
    height: 720
    minimumWidth: 560
    minimumHeight: 520
    flags: Qt.Dialog
    color: AppTheme.panel

    palette.window: AppTheme.panel
    palette.windowText: AppTheme.text
    palette.base: AppTheme.background
    palette.text: AppTheme.text
    palette.button: AppTheme.panelRaised
    palette.buttonText: AppTheme.text
    palette.highlight: AppTheme.accent
    palette.highlightedText: "#FFFFFF"
    palette.placeholderText: AppTheme.textMuted
    palette.mid: AppTheme.border

    property string section: "Camera"
    readonly property var sections: [qsTr("Camera"), qsTr("Lighting"), qsTr("Models & Textures"),
                                     qsTr("API Key"), qsTr("Users"), qsTr("Plugins")]

    // Values being edited (copied from the viewport when the window opens)
    property int lightType: 1
    property color lightColor: "white"

    function format(value) {
        return Number(value).toFixed(3)
    }

    function openSettings() {
        camX.text = format(viewport.cameraPosition.x)
        camY.text = format(viewport.cameraPosition.y)
        camZ.text = format(viewport.cameraPosition.z)
        fovSlider.value = viewport.fieldOfView
        nearField.text = format(viewport.nearPlane)
        farField.text = format(viewport.farPlane)
        speedSlider.value = viewport.cameraSpeed

        lightType = viewport.lightType
        lightX.text = format(viewport.lightPosition.x)
        lightY.text = format(viewport.lightPosition.y)
        lightZ.text = format(viewport.lightPosition.z)
        lightColor = viewport.lightColor
        intensitySlider.value = viewport.lightIntensity
        ambientSlider.value = viewport.ambientStrength

        apiKeyField.clear()
        apiKeyMessage.text = ""
        Backend.refreshApiKey()
        show()
        raise()
        requestActivate()
    }

    function apply() {
        viewport.cameraPosition = Qt.vector3d(Number(camX.text), Number(camY.text), Number(camZ.text))
        viewport.fieldOfView = fovSlider.value
        viewport.nearPlane = Number(nearField.text)
        viewport.farPlane = Number(farField.text)
        viewport.cameraSpeed = speedSlider.value

        viewport.lightType = lightType
        viewport.lightPosition = Qt.vector3d(Number(lightX.text), Number(lightY.text), Number(lightZ.text))
        viewport.lightColor = lightColor
        viewport.lightIntensity = intensitySlider.value
        viewport.ambientStrength = ambientSlider.value
    }

    component SectionTitle: Label {
        font.pixelSize: 15
        font.weight: Font.DemiBold
        color: AppTheme.text
    }
    component FieldLabel: Label {
        color: AppTheme.textMuted
        font.pixelSize: AppTheme.smallFontSize
    }
    component NumberField: TextField {
        Layout.fillWidth: true
        implicitHeight: 32
        validator: DoubleValidator { notation: DoubleValidator.StandardNotation }
        inputMethodHints: Qt.ImhFormattedNumbersOnly
        selectByMouse: true
    }
    component AxisField: RowLayout {
        id: axis
        property string axisName
        property color axisColor
        property alias text: field.text
        spacing: 6
        Label { text: axis.axisName; color: axis.axisColor; font.weight: Font.DemiBold }
        NumberField { id: field; Accessible.name: axis.axisName }
    }
    component LabeledSlider: ColumnLayout {
        id: labeled
        property string label
        property alias value: slider.value
        property alias from: slider.from
        property alias to: slider.to
        property alias stepSize: slider.stepSize
        property int decimals: 2
        property string unit: ""
        spacing: 6
        FieldLabel { text: labeled.label + " · " + slider.value.toFixed(labeled.decimals) + labeled.unit }
        Slider { id: slider; Layout.fillWidth: true }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // ---- Section list ----
            Rectangle {
                Layout.fillHeight: true
                implicitWidth: 160
                color: AppTheme.panel
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 2
                    Repeater {
                        model: win.sections
                        delegate: Button {
                            id: sectionButton
                            required property string modelData
                            Layout.fillWidth: true
                            implicitHeight: 34
                            flat: true
                            hoverEnabled: true
                            onClicked: win.section = modelData
                            background: Rectangle {
                                radius: 4
                                color: win.section === sectionButton.modelData ? AppTheme.selected
                                       : (sectionButton.hovered ? AppTheme.hover : "transparent")
                            }
                            contentItem: Label {
                                text: sectionButton.modelData
                                color: AppTheme.text
                                leftPadding: 6
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                    }
                    Item { Layout.fillHeight: true }
                }
                Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: AppTheme.borderSoft }
            }

            // ---- Section contents ----
            ScrollView {
                id: scroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: availableWidth
                clip: true

                StackLayout {
                    width: scroll.availableWidth - 40
                    x: 20
                    y: 18
                    currentIndex: win.sections.indexOf(win.section)

                    // Camera
                    ColumnLayout {
                        spacing: 16
                        SectionTitle { text: qsTr("Camera") }
                        ColumnLayout {
                            spacing: 6
                            FieldLabel { text: qsTr("Position") }
                            RowLayout {
                                spacing: 8
                                AxisField { id: camX; axisName: "X"; axisColor: AppTheme.axisX }
                                AxisField { id: camY; axisName: "Y"; axisColor: AppTheme.axisY }
                                AxisField { id: camZ; axisName: "Z"; axisColor: AppTheme.axisZ }
                            }
                        }
                        LabeledSlider { id: fovSlider; Layout.fillWidth: true; label: qsTr("Field of view"); from: 20; to: 120; stepSize: 1; decimals: 0; unit: "°" }
                        RowLayout {
                            spacing: 12
                            ColumnLayout { spacing: 6; FieldLabel { text: qsTr("Near plane") } NumberField { id: nearField } }
                            ColumnLayout { spacing: 6; FieldLabel { text: qsTr("Far plane") } NumberField { id: farField } }
                        }
                        LabeledSlider { id: speedSlider; Layout.fillWidth: true; label: qsTr("Fly speed"); from: 0.01; to: 1.0; stepSize: 0.01 }
                        Button {
                            text: qsTr("Reset camera")
                            onClicked: {
                                win.viewport.resetCamera()
                                resetRefresh.start()
                            }
                            // the renderer reports the new position a frame later
                            Timer { id: resetRefresh; interval: 100; onTriggered: win.openSettings() }
                        }
                    }

                    // Lighting (uniforms in default.frag)
                    ColumnLayout {
                        spacing: 16
                        SectionTitle { text: qsTr("Lighting") }
                        ColumnLayout {
                            spacing: 6
                            FieldLabel { text: qsTr("Light type") }
                            RowLayout {
                                spacing: 6
                                Repeater {
                                    model: [
                                        { name: qsTr("Point"), value: Viewport.PointLight },
                                        { name: qsTr("Directional"), value: Viewport.DirectionalLight },
                                        { name: qsTr("Spot"), value: Viewport.SpotLight }
                                    ]
                                    delegate: Button {
                                        id: typeButton
                                        required property var modelData
                                        readonly property bool on: win.lightType === modelData.value
                                        Layout.fillWidth: true
                                        implicitHeight: 34
                                        text: modelData.name
                                        onClicked: win.lightType = modelData.value
                                        background: Rectangle {
                                            radius: AppTheme.radius
                                            color: typeButton.on ? "#2B4A7E" : AppTheme.background
                                            border.color: typeButton.on ? AppTheme.accent : AppTheme.border
                                        }
                                    }
                                }
                            }
                        }
                        ColumnLayout {
                            spacing: 6
                            FieldLabel {
                                text: win.lightType === Viewport.DirectionalLight
                                      ? qsTr("Direction the light comes from")
                                      : qsTr("Light position")
                            }
                            RowLayout {
                                spacing: 8
                                AxisField { id: lightX; axisName: "X"; axisColor: AppTheme.axisX }
                                AxisField { id: lightY; axisName: "Y"; axisColor: AppTheme.axisY }
                                AxisField { id: lightZ; axisName: "Z"; axisColor: AppTheme.axisZ }
                            }
                        }
                        RowLayout {
                            Label { text: qsTr("Light color"); color: AppTheme.text; Layout.fillWidth: true }
                            Button {
                                id: colorButton
                                implicitWidth: 44
                                implicitHeight: 30
                                Accessible.name: qsTr("Light color")
                                onClicked: colorDialog.open()
                                background: Rectangle { radius: 4; color: win.lightColor; border.color: AppTheme.border }
                            }
                        }
                        LabeledSlider { id: intensitySlider; Layout.fillWidth: true; label: qsTr("Intensity"); from: 0; to: 3; stepSize: 0.05 }
                        LabeledSlider { id: ambientSlider; Layout.fillWidth: true; label: qsTr("Ambient"); from: 0; to: 1; stepSize: 0.01 }
                    }

                    // Models & Textures
                    ColumnLayout {
                        spacing: 16
                        SectionTitle { text: qsTr("Models & Textures") }
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: uploadColumn.implicitHeight + 40
                            radius: 8
                            color: "transparent"
                            border.color: AppTheme.dashed
                            ColumnLayout {
                                id: uploadColumn
                                anchors.centerIn: parent
                                spacing: 8
                                Label { Layout.alignment: Qt.AlignHCenter; text: qsTr("Add a new model with its name, description and textures"); color: AppTheme.text }
                                Button {
                                    Layout.alignment: Qt.AlignHCenter
                                    text: qsTr("Upload Model…")
                                    highlighted: true
                                    onClicked: win.uploadRequested()
                                }
                                Label { Layout.alignment: Qt.AlignHCenter; text: ".glb · .gltf · .obj · .fbx · .stl · .ply"; color: AppTheme.textMuted; font.pixelSize: AppTheme.smallFontSize }
                            }
                        }
                        ColumnLayout {
                            spacing: 8
                            FieldLabel { text: qsTr("Current model") }
                            Rectangle {
                                Layout.fillWidth: true
                                implicitHeight: 40
                                radius: AppTheme.radius
                                color: AppTheme.background
                                border.color: AppTheme.border
                                Label {
                                    anchors.fill: parent
                                    anchors.leftMargin: 12
                                    verticalAlignment: Text.AlignVCenter
                                    text: win.viewport.modelName
                                    color: AppTheme.text
                                }
                            }
                            RowLayout {
                                spacing: 8
                                ComboBox {
                                    id: textureType
                                    implicitWidth: 140
                                    textRole: "label"
                                    valueRole: "value"
                                    model: [
                                        { label: qsTr("Base color"), value: "diffuse" },
                                        { label: qsTr("Specular"), value: "specular" }
                                    ]
                                }
                                Button {
                                    text: qsTr("Add Texture… (.png, .jpg, .tga)")
                                    onClicked: textureDialog.open()
                                }
                            }
                        }
                    }

                    // API Key: sent to the local backend, which encrypts it (AES-256-GCM) in
                    // Backend_py/API_Encyption.py. It never goes to the database.
                    ColumnLayout {
                        spacing: 16
                        SectionTitle { text: qsTr("API Key") }
                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            color: AppTheme.textMuted
                            text: qsTr("Your OpenRouter API key lets the closet agent (GPT-6 Luna) pick clothes from the chat. "
                                       + "It is encrypted with AES-256-GCM and kept only on this computer; "
                                       + "it is never saved in the database.")
                        }
                        RowLayout {
                            spacing: 8
                            Rectangle {
                                implicitWidth: 8
                                implicitHeight: 8
                                radius: 4
                                color: !Backend.online ? AppTheme.danger
                                       : (Backend.apiKeyConfigured ? AppTheme.axisY : AppTheme.textMuted)
                            }
                            Label {
                                Layout.fillWidth: true
                                wrapMode: Text.Wrap
                                color: AppTheme.text
                                text: !Backend.online ? Backend.status
                                      : (Backend.apiKeyConfigured ? qsTr("A key is saved (%1)").arg(Backend.apiKeyHint)
                                                                  : qsTr("No key saved yet"))
                            }
                        }
                        ColumnLayout {
                            spacing: 6
                            FieldLabel { text: Backend.apiKeyConfigured ? qsTr("Replace the key") : qsTr("OpenRouter API key") }
                            RowLayout {
                                spacing: 8
                                TextField {
                                    id: apiKeyField
                                    Layout.fillWidth: true
                                    implicitHeight: 32
                                    placeholderText: "sk-or-v1-…"
                                    echoMode: showKeyButton.checked ? TextInput.Normal : TextInput.Password
                                    inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                                    selectByMouse: true
                                    Accessible.name: qsTr("OpenRouter API key")
                                    onAccepted: if (saveKeyButton.enabled) saveKeyButton.clicked()
                                }
                                Button {
                                    id: showKeyButton
                                    checkable: true
                                    text: checked ? qsTr("Hide") : qsTr("Show")
                                }
                            }
                        }
                        RowLayout {
                            spacing: 8
                            Button {
                                id: saveKeyButton
                                text: qsTr("Save key")
                                highlighted: true
                                enabled: Backend.online && apiKeyField.text.trim().length >= 8
                                onClicked: Backend.saveApiKey(apiKeyField.text)
                            }
                            Button {
                                text: qsTr("Remove key")
                                enabled: Backend.online && Backend.apiKeyConfigured
                                onClicked: Backend.clearApiKey()
                            }
                            Button {
                                text: qsTr("Reconnect")
                                visible: !Backend.online
                                onClicked: Backend.reconnect()
                            }
                        }
                        Label {
                            id: apiKeyMessage
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            visible: text.length > 0
                            font.pixelSize: AppTheme.smallFontSize
                        }
                        Connections {
                            target: Backend
                            function onApiKeySaved(ok, message) {
                                apiKeyMessage.text = message
                                apiKeyMessage.color = ok ? AppTheme.textMuted : AppTheme.danger
                                if (ok) {
                                    apiKeyField.clear()
                                    showKeyButton.checked = false
                                }
                            }
                        }
                    }

                    // Users
                    ColumnLayout {
                        spacing: 16
                        SectionTitle { text: qsTr("Users") }
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 70
                            radius: 8
                            color: "transparent"
                            border.color: AppTheme.dashed
                            Label {
                                anchors.centerIn: parent
                                text: qsTr("User settings will go here.")
                                color: AppTheme.textMuted
                            }
                        }
                    }

                    // Plugins: links to 3D apps (Blender first). Not wired up yet: each row
                    // shows what the bridge will do, and Connect is off until it exists.
                    ColumnLayout {
                        spacing: 16
                        SectionTitle { text: qsTr("Plugins") }
                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            color: AppTheme.textMuted
                            text: qsTr("Connect Asset Library to your 3D software to send the character and the clothes it's wearing straight into a scene, and bring edited models back into the closet.")
                        }
                        // Blender: the Asset Library add-on (AssetLibrary/Backend_py/blender_plugin)
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: blenderColumn.implicitHeight + 28
                            radius: 8
                            color: AppTheme.panel
                            border.color: Blender.connected ? AppTheme.accent : AppTheme.border
                            Component.onCompleted: Blender.check()
                            ColumnLayout {
                                id: blenderColumn
                                anchors.fill: parent
                                anchors.margins: 14
                                spacing: 10
                                RowLayout {
                                    spacing: 12
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2
                                        Label { text: "Blender"; color: AppTheme.text; font.weight: Font.DemiBold }
                                        Label {
                                            Layout.fillWidth: true
                                            wrapMode: Text.Wrap
                                            text: Blender.checking ? qsTr("Checking…") : Blender.status
                                            color: Blender.connected ? AppTheme.text : AppTheme.textMuted
                                            font.pixelSize: AppTheme.smallFontSize
                                        }
                                    }
                                    Button {
                                        text: Blender.connected ? qsTr("Check again") : qsTr("Connect")
                                        enabled: !Blender.checking
                                        onClicked: Blender.check()
                                    }
                                }
                                Label {
                                    Layout.fillWidth: true
                                    wrapMode: Text.Wrap
                                    color: AppTheme.textMuted
                                    font.pixelSize: AppTheme.smallFontSize
                                    text: Blender.connected
                                          ? qsTr("Use File → Send to Blender (%1) to import the character and the clothes it's wearing. In Blender, the Asset Library tab in the 3D view's sidebar (N) lets you pick clothes without this app.")
                                                .arg(Qt.platform.os === "osx" ? "⌘B" : "Ctrl+B")
                                          : qsTr("Install the add-on once: in Blender open Edit → Preferences → Add-ons, choose Install from Disk… and pick %1. Keep Blender open, then press Connect.")
                                                .arg(Blender.addonFile !== "" ? Blender.addonFile.split("/").pop() : "asset_library-1.0.0.zip")
                                }
                                Button {
                                    visible: !Blender.connected
                                    text: qsTr("Show add-on file")
                                    onClicked: Blender.showAddon()
                                }
                            }
                        }
                        Repeater {
                            model: [
                                { name: "Maya", detail: qsTr("Send outfits into a Maya scene"), next: false },
                                { name: "Unreal Engine", detail: qsTr("Bring dressed characters into a level"), next: false },
                                { name: "Unity", detail: qsTr("Bring dressed characters into a scene"), next: false },
                            ]
                            delegate: Rectangle {
                                id: pluginRow
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: 58
                                radius: 8
                                color: AppTheme.panel
                                border.color: AppTheme.border
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 14
                                    anchors.rightMargin: 14
                                    spacing: 12
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2
                                        Label { text: pluginRow.modelData.name; color: AppTheme.text; font.weight: Font.DemiBold }
                                        Label {
                                            Layout.fillWidth: true
                                            text: pluginRow.modelData.detail
                                            elide: Text.ElideRight
                                            color: AppTheme.textMuted
                                            font.pixelSize: AppTheme.smallFontSize
                                        }
                                    }
                                    Label {
                                        text: pluginRow.modelData.next ? qsTr("Coming next") : qsTr("Coming soon")
                                        color: AppTheme.textMuted
                                        font.pixelSize: AppTheme.smallFontSize
                                    }
                                    Button { text: qsTr("Connect"); enabled: false; opacity: 0.45 }
                                }
                            }
                        }
                    }
                }
            }
        }

        // ---- Footer ----
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 54
            color: AppTheme.panel
            Rectangle { width: parent.width; height: 1; color: AppTheme.borderSoft }
            RowLayout {
                anchors.right: parent.right
                anchors.rightMargin: 16
                anchors.verticalCenter: parent.verticalCenter
                spacing: 8
                Button { text: qsTr("Close"); onClicked: win.close() }
                Button { text: qsTr("Apply"); highlighted: true; onClicked: win.apply() }
            }
        }
    }

    ColorDialog {
        id: colorDialog
        selectedColor: win.lightColor
        onAccepted: win.lightColor = selectedColor
    }

    FileDialog {
        id: textureDialog
        title: qsTr("Choose a texture")
        nameFilters: [qsTr("Images (*.png *.jpg *.jpeg *.tga *.bmp)"), qsTr("All files (*)")]
        onAccepted: win.viewport.setTexture(textureType.currentValue, selectedFile)
    }
}
