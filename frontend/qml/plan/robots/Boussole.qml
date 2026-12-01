pragma ComponentBehavior: Bound
import QtQuick

// Boussole (B, décision 14) : corps rond sur 3 roues en triangle (une devant, deux derrière).
// Vue de dessus, avant en haut.
Item {
    id: s

    required property real tailleCase
    required property color teinte
    readonly property real t: tailleCase
    readonly property real trait: Math.max(1.5, t * 0.05)

    objectName: "silhouetteB"
    width: t
    height: t

    // Les 3 roues, à l'encre : une à l'avant, deux à l'arrière, de biais.
    Repeater {
        model: [[0.5, 0.15, 0], [0.22, 0.80, -35], [0.78, 0.80, 35]]
        delegate: Rectangle {
            id: element1
            required property var modelData
            width: 0.13 * s.t; height: 0.19 * s.t
            x: element1.modelData[0] * s.t - width / 2; y: element1.modelData[1] * s.t - height / 2
            radius: 0.03 * s.t
            rotation: element1.modelData[2]
            color: Theme.encre
        }
    }
    // Le corps rond.
    Rectangle {
        x: 0.19 * s.t; y: 0.22 * s.t
        width: 0.62 * s.t; height: width
        radius: width / 2
        color: s.teinte
        border.color: Theme.encre
        border.width: s.trait
    }
}
