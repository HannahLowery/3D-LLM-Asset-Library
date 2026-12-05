import QtQuick
import QtQuick.Shapes

// Line icon drawn from an SVG path in a 24 x 24 box
Item {
    id: icon
    property string path
    property color color: AppTheme.text
    property real lineWidth: 2

    implicitWidth: 20
    implicitHeight: 20

    Shape {
        width: 24
        height: 24
        scale: Math.min(icon.width, icon.height) / 24
        transformOrigin: Item.TopLeft
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: icon.color
            strokeWidth: icon.lineWidth
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: icon.path }
        }
    }
}
