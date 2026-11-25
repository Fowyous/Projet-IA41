pragma ComponentBehavior: Bound
import QtQuick

// Vérin (V, décision 14) : corps allongé entre deux chenilles striées. Vue de dessus, avant en haut.
Item {
    id: s

    required property real tailleCase
    required property color teinte
    readonly property real t: tailleCase
    readonly property real trait: Math.max(1.5, t * 0.05)

    objectName: "silhouetteV"
    width: t
    height: t

    // Les deux chenilles, à l'encre, striées de papier.
    Repeater {
        model: [0.09, 0.75]
        delegate: Rectangle {
            id: chenille
            required property real modelData
            x: chenille.modelData * s.t; y: 0.09 * s.t
            width: 0.16 * s.t; height: 0.82 * s.t
            radius: 0.04 * s.t
            color: Theme.encre
            Repeater {
                model: 6
                delegate: Rectangle {
                    id: strie
                    required property int index
                    x: chenille.width * 0.18
                    y: chenille.height * (0.1 + strie.index * 0.155)
                    width: chenille.width * 0.64
                    height: Math.max(1, s.t * 0.025)
                    color: Theme.papier
                }
            }
        }
    }
    // Le corps allongé.
    Rectangle {
        x: 0.27 * s.t; y: 0.14 * s.t
        width: 0.46 * s.t; height: 0.72 * s.t
        radius: 0.06 * s.t
        color: s.teinte
        border.color: Theme.encre
        border.width: s.trait
    }
}
