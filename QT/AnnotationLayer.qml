import QtQuick

// Pencil tool: draw on top of the 3D view. Drawings stay until cleared.
//   mode "pen" draws, mode "eraser" rubs out what is under the cursor.
//   purpose "freeform": just a drawing (notes, marks), nothing is classified.
//   purpose "classify": draw clothes on the character (a green top, blue stripes, long sleeves...);
//     press the check mark (submitSketch) and Main.qml sends the drawing to the agent, which
//     turns it into structured JSON and selects the matching clothes.
Item {
    id: layer
    property bool active: false
    property string mode: "pen"
    property string purpose: "freeform"
    property color penColor: "#30A46C"
    property string penColorName: "green"
    property real penWidth: 3
    property real classifyWidth: 6
    property real eraserSize: 24
    // each stroke: { eraser, classify, color, colorName, width, points: [{x, y}] }, painted in order.
    // Always replaced with a new array, so bindings (hasDrawing) see the change.
    property var strokes: []
    readonly property bool hasDrawing: strokes.length > 0
    readonly property bool hasSketch: strokes.some(s => s.classify && !s.eraser)

    // Colors offered for drawing; the names go into the JSON
    readonly property var colors: [
        { name: "red", color: "#E5484D" }, { name: "orange", color: "#F2994A" },
        { name: "yellow", color: "#F5D90A" }, { name: "green", color: "#30A46C" },
        { name: "light blue", color: "#7CC4FA" }, { name: "blue", color: "#3E63DD" },
        { name: "purple", color: "#8E4EC6" }, { name: "pink", color: "#E93D82" },
        { name: "brown", color: "#8B5A2B" }, { name: "black", color: "#111111" },
        { name: "white", color: "#F5F5F5" }, { name: "gray", color: "#8B8D98" },
    ]

    // The user pressed the check mark: the Classify drawing is done
    signal sketchReady()

    function submitSketch() {
        if (hasSketch)
            sketchReady()
    }

    function clear() {
        strokes = []
        canvas.requestPaint()
    }

    // Classify strokes measured against the character's box (rect: { x, y, width, height } in
    // this item's coordinates): x 0..1 left to right, y 0..1 head to feet. Erased parts are left out.
    function sketchStrokes(rect) {
        if (!rect || !(rect.width > 0) || !(rect.height > 0))
            return []
        const result = []
        for (let i = 0; i < strokes.length; i++) {
            const stroke = strokes[i]
            if (!stroke.classify || stroke.eraser)
                continue
            // later eraser strokes rub out points of this one
            const erasers = strokes.slice(i + 1).filter(s => s.eraser)
            const r2 = (eraserSize / 2) * (eraserSize / 2)
            const kept = stroke.points.filter(p => !erasers.some(e => e.points.some(q =>
                (p.x - q.x) * (p.x - q.x) + (p.y - q.y) * (p.y - q.y) <= r2)))
            if (kept.length === 0)
                continue
            const step = Math.max(1, Math.ceil(kept.length / 300))   // keep requests small
            const points = []
            for (let k = 0; k < kept.length; k += step)
                points.push([Number(((kept[k].x - rect.x) / rect.width).toFixed(4)),
                             Number(((kept[k].y - rect.y) / rect.height).toFixed(4))])
            result.push({ color: stroke.color, color_name: stroke.colorName, points: points })
        }
        return result
    }

    Canvas {
        id: canvas
        anchors.fill: parent
        onPaint: {
            const ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)
            ctx.lineCap = "round"
            ctx.lineJoin = "round"
            for (const stroke of layer.strokes) {
                const points = stroke.points
                // Erasing cuts through earlier strokes
                ctx.globalCompositeOperation = stroke.eraser ? "destination-out" : "source-over"
                ctx.lineWidth = stroke.eraser ? layer.eraserSize : stroke.width
                ctx.strokeStyle = stroke.eraser ? "#000000" : stroke.color
                ctx.globalAlpha = stroke.classify && !stroke.eraser ? 0.85 : 1
                ctx.beginPath()
                ctx.moveTo(points[0].x, points[0].y)
                // a single click still leaves a dot
                if (points.length === 1)
                    ctx.lineTo(points[0].x + 0.1, points[0].y)
                for (let i = 1; i < points.length; i++)
                    ctx.lineTo(points[i].x, points[i].y)
                ctx.stroke()
            }
            ctx.globalAlpha = 1
            ctx.globalCompositeOperation = "source-over"
        }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        enabled: layer.active
        hoverEnabled: true
        cursorShape: layer.mode === "eraser" ? Qt.BlankCursor : Qt.CrossCursor
        onPressed: (event) => {
            const classify = layer.purpose === "classify"
            layer.strokes = layer.strokes.concat([{
                eraser: layer.mode === "eraser",
                classify: classify,
                color: layer.penColor.toString(),
                colorName: layer.penColorName,
                width: classify ? layer.classifyWidth : layer.penWidth,
                points: [{ x: event.x, y: event.y }],
            }])
            canvas.requestPaint()
        }
        onPositionChanged: (event) => {
            if (!pressed)
                return
            layer.strokes[layer.strokes.length - 1].points.push({ x: event.x, y: event.y })
            canvas.requestPaint()
        }
    }

    // Eraser outline that follows the mouse
    Rectangle {
        visible: layer.active && layer.mode === "eraser" && mouse.containsMouse
        x: mouse.mouseX - width / 2
        y: mouse.mouseY - height / 2
        width: layer.eraserSize
        height: layer.eraserSize
        radius: width / 2
        color: "transparent"
        border.color: "#FFFFFF"
        border.width: 1.5
    }
}
