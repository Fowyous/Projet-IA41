pragma ComponentBehavior: Bound
import QtQuick

// Bande des phases (décision 19) : RÉFLEXION ▸ SABLIER ▸ DÉMONSTRATION ▸ RÉSULTAT, la phase en cours sur l'aplat d'accent.
Flow {
    id: bande

    required property string phase
    spacing: 4

    Repeater {
        model: [
            { cle: "reflexion", nom: qsTr("RÉFLEXION") },
            { cle: "sablier", nom: qsTr("SABLIER") },
            { cle: "demonstration", nom: qsTr("DÉMONSTRATION") },
            { cle: "resultat", nom: qsTr("RÉSULTAT") }
        ]
        delegate: Row {
            id: etape
            required property var modelData
            required property int index
            spacing: 4
            Text {
                visible: etape.index > 0
                text: "▸"
                color: Theme.encre; opacity: Theme.voile; font.pixelSize: 13
                anchors.verticalCenter: parent.verticalCenter
            }
            Rectangle {
                readonly property bool active: etape.modelData.cle === bande.phase
                color: active ? Theme.accent : "transparent"
                implicitWidth: nom.implicitWidth + 10
                implicitHeight: nom.implicitHeight + 6
                Text {
                    id: nom
                    anchors.centerIn: parent
                    text: etape.modelData.nom
                    color: parent.active ? Theme.encreSurAccent : Theme.encre
                    opacity: parent.active ? 1 : Theme.voile
                    font.family: Theme.lettrage; font.pixelSize: 13; font.letterSpacing: 1
                }
            }
        }
    }
}
