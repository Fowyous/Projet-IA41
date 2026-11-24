pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

// Panneau de l'IA (décisions 19, 20, 36) : l'escalier de sa recherche, une marche par profondeur
// (hauteur en échelle logarithmique des positions explorées, une coche par profondeur finie sans solution),
// caché jusqu'à son annonce ; la preuve d'optimalité au résultat.
ColumnLayout {
    id: panneau

    required property ModeleIA ia

    objectName: "panneauIA"
    visible: ia.actif
    spacing: 6

    readonly property real hauteurMax: 56
    readonly property real largeurMarche: 22
    readonly property real plusGrande: {
        let m = 1
        for (const marche of ia.escalier)
            m = Math.max(m, marche.explorees)
        return m
    }

    Text {
        text: qsTr("RECHERCHE DE L'IA")
        color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 14; font.letterSpacing: 1; opacity: 0.7
    }
    Text {
        visible: !panneau.ia.escalierVisible
        text: panneau.ia.horsTemps ? qsTr("Pas de solution trouvée à temps.")
                                   : qsTr("L'escalier de sa recherche s'affichera quand l'IA aura annoncé.")
        color: Theme.encre; font.pixelSize: 13
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
    Row {
        objectName: "escalier"
        visible: panneau.ia.escalierVisible
        spacing: 4

        Repeater {
            model: panneau.ia.escalier
            delegate: Column {
                id: marche
                required property var modelData
                required property int index
                objectName: "marche" + index
                spacing: 2

                Item {
                    width: panneau.largeurMarche
                    height: panneau.hauteurMax
                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: Math.max(3, panneau.hauteurMax * Math.log10(marche.modelData.explorees + 1)
                                            / Math.log10(panneau.plusGrande + 1))
                        // La marche où la solution est trouvée est en aplat d'accent.
                        color: marche.modelData.terminee ? Theme.papier : Theme.accent
                        border.color: Theme.encre
                        border.width: 1.5
                    }
                }
                Text {
                    width: panneau.largeurMarche
                    horizontalAlignment: Text.AlignHCenter
                    text: marche.modelData.profondeur
                    color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 12
                }
                Text {
                    width: panneau.largeurMarche
                    horizontalAlignment: Text.AlignHCenter
                    text: marche.modelData.terminee ? "✓" : ""
                    color: Theme.encre; font.pixelSize: 12
                }
            }
        }
    }
    Text {
        objectName: "preuve"
        visible: panneau.ia.preuve !== ""
        text: panneau.ia.preuve
        color: Theme.encre; font.pixelSize: 13
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
}
