import QtQuick
import QtQuick.Layouts

// Pause (décisions 25 et 28) : par-dessus le plan voilé, pour que personne ne gagne de temps de réflexion.
// Échap reprend la même manche (géré par le routage du clavier de l'écran de partie).
Rectangle {
    id: pause

    required property ModelePartie partie
    property bool confirmerQuitter: false
    signal quitter()

    objectName: "pause"
    visible: partie.enPause
    color: Theme.fond                     // opaque : les robots ne se voient plus
    onVisibleChanged: {
        confirmerQuitter = false
        if (visible)   // focus visible : Entrée, Tab, Échap ; contre l'IA, « autre cible » par défaut (décision 28)
            (partie.ia.actif && choixDeCible ? autreCibleBouton : reprendreBouton).forceActiveFocus(Qt.TabFocusReason)
    }

    readonly property bool choixDeCible: partie.phase === "reflexion" || partie.phase === "sablier"

    // Les clics ne traversent pas le voile.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        hoverEnabled: true
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(520, pause.width - 64)
        height: colonne.implicitHeight + 64
        color: Theme.papier
        border.color: Theme.encre
        border.width: 2

        ColumnLayout {
            id: colonne
            anchors.fill: parent
            anchors.margins: 32
            spacing: 12

            Text {
                text: qsTr("PAUSE")
                color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 32; font.letterSpacing: 3
            }
            Text {
                visible: pause.choixDeCible
                text: qsTr("Le plan est masqué. Pendant la pause, on a pu réfléchir : vous pouvez rejouer avec une autre cible.")
                color: Theme.encre; font.pixelSize: 15
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Bouton {
                id: reprendreBouton
                text: pause.choixDeCible ?qsTr("Reprendre la même manche · Échap") : qsTr("Reprendre · Échap")
                principal: true
                Layout.fillWidth: true
                onClicked: pause.partie.reprendre(true)
            }
            Bouton {
                id: autreCibleBouton
                visible: pause.choixDeCible
                text: qsTr("Rejouer avec une autre cible")
                Layout.fillWidth: true
                onClicked: pause.partie.reprendre(false)
            }
            Bouton {
                text: pause.confirmerQuitter ? qsTr("Confirmer : quitter la partie") : qsTr("Quitter la partie")
                Layout.fillWidth: true
                onClicked: pause.confirmerQuitter ? pause.quitter() : (pause.confirmerQuitter = true)
            }
        }
    }
}
