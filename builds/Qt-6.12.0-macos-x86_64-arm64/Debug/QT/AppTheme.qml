pragma Singleton
import QtQuick

// Colors and sizes shared by every screen (matches the mockup)
QtObject {
    readonly property color background: "#1B1E24"
    readonly property color panel: "#23272F"
    readonly property color panelRaised: "#2A2F38"
    readonly property color hover: "#2F3542"
    readonly property color selected: "#3A4150"
    readonly property color border: "#3E4554"
    readonly property color borderSoft: "#343A46"
    readonly property color dashed: "#4A5263"

    readonly property color text: "#E4E7EC"
    readonly property color textMuted: "#9AA3B2"

    readonly property color accent: "#4C8DFF"
    readonly property color accentSoft: "#24324A"
    readonly property color accentText: "#9CC2FF"
    readonly property color agent: "#F0A868"
    readonly property color danger: "#C42B1C"

    readonly property color axisX: "#E5534B"
    readonly property color axisY: "#57AB5A"
    readonly property color axisZ: "#6FA3FF"

    readonly property int radius: 6
    readonly property int fontSize: 13
    readonly property int smallFontSize: 12
}
