pragma ComponentBehavior: Bound
import QtQuick

// Jauge (J, décision 14) : corps compact, long mât de mesure gradué vers l'avant. Vue de dessus, avant en haut.
Item {
    id: s

    required property real tailleCase
    required property color teinte
    readonly property real t: tailleCase
    readonly property real trait: Math.max(1.5, t * 0.05)

    objectName: "silhouetteJ"
    width: t
    height: t

    // Les 4 roues sur les flancs, à l'encre.
    Repeater {
        model: [[0.14, 0.40], [0.74, 0.40], [0.14, 0.68], [0.74, 0.68]]
        delegate: Rectangle {
            id: element1
            required property var modelData
            x: element1.modelData[0] * s.t; y: element1.modelData[1] * s.t
            width: 0.12 * s.t; height: 0.18 * s.t
            radius: 0.03 * s.t
            color: Theme.encre
        }
    }
    // Le mât de mesure, gradué, vers l'avant.
    Rectangle {
        id: mat
        x: 0.46 * s.t; y: 0.08 * s.t
        width: 0.08 * s.t; height: 0.30 * s.t
        color: Theme.encre
    }
    Repeater {
        model: 3
        delegate: Rectangle {
            id: element2
            required property int index
            x: 0.40 * s.t; y: (0.12 + element2.index * 0.08) * s.t
            width: 0.20 * s.t; height: Math.max(1, s.t * 0.025)
            color: Theme.encre
        }
    }
    // Le corps compact.
    Rectangle {
        x: 0.24 * s.t; y: 0.34 * s.t
        width: 0.52 * s.t; height: 0.54 * s.t
        radius: 0.06 * s.t
        color: s.teinte
        border.color: Theme.encre
        border.width: s.trait
    }
}
