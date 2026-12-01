pragma ComponentBehavior: Bound
import QtQuick

// La planche : le plus grand carré possible, repères A–P et 1–16, double trait d'encre.
// Les enfants sont posés dans le plan, en coordonnées de 16 × tailleCase.
Item {
    id: planche

    default property alias contenu: plan.data
    // Une case de repères tout autour : 18 cases en tout.
    readonly property real tailleCase: Math.max(1, Math.floor(Math.min(width, height) / 18))

    Rectangle {
        id: cadre
        anchors.centerIn: parent
        width: planche.tailleCase * 18
        height: width
        color: "transparent"
        border.color: Theme.encre
        border.width: 1

        Rectangle {
            anchors.fill: plan
            anchors.margins: -Math.max(3, planche.tailleCase * 0.08)
            color: "transparent"
            border.color: Theme.encre
            border.width: Math.max(2, planche.tailleCase * 0.05)
        }

        Item {
            id: plan
            x: planche.tailleCase
            y: planche.tailleCase
            width: planche.tailleCase * 16
            height: width

            Rectangle { anchors.fill: parent; color: Theme.papier }

            Repeater {
                model: 15
                delegate: Item {
                    id: filet
                    required property int index
                    Rectangle {
                        x: (filet.index + 1) * planche.tailleCase
                        width: 1; height: plan.height
                        color: Theme.encre; opacity: 0.25
                    }
                    Rectangle {
                        y: (filet.index + 1) * planche.tailleCase
                        height: 1; width: plan.width
                        color: Theme.encre; opacity: 0.25
                    }
                }
            }
        }

        // Repères : lettres en haut et en bas, chiffres à gauche et à droite.
        Repeater {
            model: 16
            delegate: Item {
                id: repere
                required property int index
                readonly property real centre: (index + 1.5) * planche.tailleCase
                Text {
                    text: String.fromCharCode(65 + repere.index)
                    x: repere.centre - width / 2; y: (planche.tailleCase - height) / 2
                    color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: planche.tailleCase * 0.45
                }
                Text {
                    text: String.fromCharCode(65 + repere.index)
                    x: repere.centre - width / 2; y: planche.tailleCase * 17 + (planche.tailleCase - height) / 2
                    color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: planche.tailleCase * 0.45
                }
                Text {
                    text: repere.index + 1
                    y: repere.centre - height / 2; x: (planche.tailleCase - width) / 2
                    color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: planche.tailleCase * 0.45
                }
                Text {
                    text: repere.index + 1
                    y: repere.centre - height / 2; x: planche.tailleCase * 17 + (planche.tailleCase - width) / 2
                    color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: planche.tailleCase * 0.45
                }
            }
        }
    }
}
