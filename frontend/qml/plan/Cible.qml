import QtQuick
import QtQuick.Shapes

// Symbole géométrique d'une cible (décision 15) : cercle, triangle, carré ou hexagone.
Item {
    id: cible

    required property string forme
    required property color couleur

    readonly property real r: Math.min(width, height) * 0.32
    readonly property real cx: width / 2
    readonly property real cy: height / 2

    Rectangle {
        visible: cible.forme === "cercle" || cible.forme === "carre"
        anchors.centerIn: parent
        width: cible.r * 2
        height: width
        radius: cible.forme === "cercle" ? width / 2 : 0
        color: cible.couleur
        border.color: Theme.encre
        border.width: 1
    }

    Shape {
        visible: cible.forme === "triangle" || cible.forme === "hexagone"
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            fillColor: cible.couleur
            strokeColor: Theme.encre
            strokeWidth: 1
            PathPolyline {
                path: {
                    const cotes = cible.forme === "triangle" ? 3 : 6
                    const depart = cible.forme === "triangle" ? -Math.PI / 2 : 0
                    let points = []
                    for (let k = 0; k <= cotes; ++k) {
                        const a = depart + 2 * Math.PI * k / cotes
                        points.push(Qt.point(cible.cx + cible.r * 1.1 * Math.cos(a), cible.cy + cible.r * 1.1 * Math.sin(a)))
                    }
                    return points
                }
            }
        }
    }
}
