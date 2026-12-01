pragma ComponentBehavior: Bound
import QtQuick

// L'escalier de la recherche (décision 19) : une marche par profondeur, hauteur en échelle logarithmique
// des positions explorées, une coche par profondeur finie sans solution ; la marche de la solution en accent.
// Partagé par le panneau de l'IA (partie) et l'Atelier.
Row {
    id: escalier

    required property var marches               // [{profondeur, explorees, terminee}]

    readonly property real hauteurMax: 56
    readonly property real largeurMarche: 22
    readonly property real plusGrande: {
        let m = 1
        for (const marche of marches)
            m = Math.max(m, marche.explorees)
        return m
    }

    spacing: 4

    Repeater {
        model: escalier.marches
        delegate: Column {
            id: marche
            required property var modelData
            required property int index
            objectName: "marche" + index
            spacing: 2

            Item {
                width: escalier.largeurMarche
                height: escalier.hauteurMax
                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: Math.max(3, escalier.hauteurMax * Math.log10(marche.modelData.explorees + 1)
                                        / Math.log10(escalier.plusGrande + 1))
                    color: marche.modelData.terminee ? Theme.papier : Theme.accent
                    border.color: Theme.encre
                    border.width: 1.5
                }
            }
            Text {
                width: escalier.largeurMarche
                horizontalAlignment: Text.AlignHCenter
                text: marche.modelData.profondeur
                color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 12
            }
            Text {
                width: escalier.largeurMarche
                horizontalAlignment: Text.AlignHCenter
                text: marche.modelData.terminee ? "✓" : ""
                color: Theme.encre; font.pixelSize: 12
            }
        }
    }
}
