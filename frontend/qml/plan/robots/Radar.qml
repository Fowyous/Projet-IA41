pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes

// Radar (R, décision 14) : corps carré sur 4 roues, grande antenne parabolique à l'arrière.
// Vue de dessus, avant en haut.
Item {
    id: s

    required property real tailleCase
    required property color teinte
    readonly property real t: tailleCase
    readonly property real trait: Math.max(1.5, t * 0.05)

    objectName: "silhouetteR"
    width: t
    height: t

    // Les 4 roues, aux coins, à l'encre.
    Repeater {
        model: [[0.10, 0.16], [0.76, 0.16], [0.10, 0.66], [0.76, 0.66]]
        delegate: Rectangle {
            id: element1
            required property var modelData
            x: element1.modelData[0] * s.t; y: element1.modelData[1] * s.t
            width: 0.14 * s.t; height: 0.20 * s.t
            radius: 0.03 * s.t
            color: Theme.encre
        }
    }
    // Le corps carré.
    Rectangle {
        x: 0.18 * s.t; y: 0.20 * s.t
        width: 0.64 * s.t; height: 0.62 * s.t
        radius: 0.05 * s.t
        color: s.teinte
        border.color: Theme.encre
        border.width: s.trait
    }
    // L'antenne parabolique : une coupelle au papier, sa nervure et sa source au centre.
    Rectangle {
        id: coupelle
        x: 0.60 * s.t; y: 0.62 * s.t
        width: 0.26 * s.t; height: width
        radius: width / 2
        color: Theme.papier
        border.color: Theme.encre
        border.width: s.trait
        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeColor: Theme.encre
                strokeWidth: Math.max(1, s.trait * 0.6)
                fillColor: "transparent"
                startX: coupelle.width * 0.22; startY: coupelle.height * 0.5
                PathArc { x: coupelle.width * 0.78; y: coupelle.height * 0.5; radiusX: coupelle.width * 0.28; radiusY: coupelle.height * 0.28 }
            }
        }
        Rectangle {
            anchors.centerIn: parent
            width: parent.width * 0.22; height: width; radius: width / 2
            color: Theme.encre
        }
    }
}
