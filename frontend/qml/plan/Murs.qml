pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes

// Murs en traits d'encre épais, d'après l'octet de chaque case (Nord 1, Est 2, Sud 4, Ouest 8),
// et bloc central hachuré comme une coupe (décision 16).
Item {
    id: murs

    required property list<int> valeurs
    required property real tailleCase
    readonly property real epaisseur: Math.max(3, tailleCase * 0.12)

    Repeater {
        model: murs.valeurs
        delegate: Item {
            id: caseMurs
            required property int index
            required property int modelData
            x: (index % 16) * murs.tailleCase
            y: Math.floor(index / 16) * murs.tailleCase
            width: murs.tailleCase
            height: murs.tailleCase

            Rectangle { visible: caseMurs.modelData & 1; color: Theme.encre; width: caseMurs.width + murs.epaisseur; height: murs.epaisseur; x: -murs.epaisseur / 2; y: -murs.epaisseur / 2 }
            Rectangle { visible: caseMurs.modelData & 2; color: Theme.encre; width: murs.epaisseur; height: caseMurs.height + murs.epaisseur; x: caseMurs.width - murs.epaisseur / 2; y: -murs.epaisseur / 2 }
            Rectangle { visible: caseMurs.modelData & 4; color: Theme.encre; width: caseMurs.width + murs.epaisseur; height: murs.epaisseur; x: -murs.epaisseur / 2; y: caseMurs.height - murs.epaisseur / 2 }
            Rectangle { visible: caseMurs.modelData & 8; color: Theme.encre; width: murs.epaisseur; height: caseMurs.height + murs.epaisseur; x: -murs.epaisseur / 2; y: -murs.epaisseur / 2 }
        }
    }

    Rectangle {
        id: bloc
        objectName: "blocCentral"
        x: 7 * murs.tailleCase
        y: 7 * murs.tailleCase
        width: 2 * murs.tailleCase
        height: width
        color: Theme.papier
        border.color: Theme.encre
        border.width: murs.epaisseur
        clip: true

        // Hachures à 45°, à l'encre, comme la coupe d'un plan.
        Shape {
            anchors.fill: parent
            ShapePath {
                strokeColor: Theme.encre
                strokeWidth: Math.max(1, murs.tailleCase * 0.04)
                fillColor: "transparent"
                PathMultiline {
                    paths: {
                        const pas = Math.max(4, murs.tailleCase * 0.25)
                        const t = bloc.width
                        let l = []
                        for (let d = -t; d < t; d += pas)
                            l.push([Qt.point(d, t), Qt.point(d + t, 0)])
                        return l
                    }
                }
            }
        }
    }
}
