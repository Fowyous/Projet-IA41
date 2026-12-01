pragma ComponentBehavior: Bound
import QtQuick

// Nadir (N, édition 2013, décision 14) : corps plat, deux panneaux solaires quadrillés en ailes.
// Vue de dessus, avant en haut.
Item {
    id: s

    required property real tailleCase
    required property color teinte
    readonly property real t: tailleCase
    readonly property real trait: Math.max(1.5, t * 0.05)

    objectName: "silhouetteN"
    width: t
    height: t

    // Les deux panneaux solaires, au papier, quadrillés à l'encre.
    Repeater {
        model: [0.08, 0.70]
        delegate: Rectangle {
            id: panneau
            required property real modelData
            x: panneau.modelData * s.t; y: 0.22 * s.t
            width: 0.22 * s.t; height: 0.56 * s.t
            color: Theme.papier
            border.color: Theme.encre
            border.width: s.trait
            Rectangle {
                x: parent.width / 2 - width / 2; y: 0
                width: Math.max(1, s.t * 0.02); height: parent.height
                color: Theme.encre
            }
            Repeater {
                model: 2
                delegate: Rectangle {
                    id: ligneGrille
                    required property int index
                    x: 0; y: panneau.height * (ligneGrille.index + 1) / 3
                    width: panneau.width; height: Math.max(1, s.t * 0.02)
                    color: Theme.encre
                }
            }
        }
    }
    // Les attaches des panneaux.
    Rectangle {
        x: 0.28 * s.t; y: 0.48 * s.t
        width: 0.44 * s.t; height: Math.max(1.5, s.t * 0.04)
        color: Theme.encre
    }
    // Le corps plat.
    Rectangle {
        x: 0.30 * s.t; y: 0.28 * s.t
        width: 0.40 * s.t; height: 0.44 * s.t
        radius: 0.04 * s.t
        color: s.teinte
        border.color: Theme.encre
        border.width: s.trait
    }
}
