pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

// Pavé de chiffres cliquable (décision 19) : ouvert pour un joueur par un clic sur sa ligne.
// Il sert aussi de mode « meneur de jeu ». Ses boutons ne prennent pas le focus du clavier.
Rectangle {
    id: pave

    required property ModelePartie partie
    property int joueur: -1
    signal ferme()

    color: Theme.papier
    border.color: Theme.encre
    border.width: 2
    implicitWidth: grille.implicitWidth + 24
    implicitHeight: grille.implicitHeight + 24

    GridLayout {
        id: grille
        anchors.centerIn: parent
        columns: 3
        rowSpacing: 6
        columnSpacing: 6

        Repeater {
            model: [1, 2, 3, 4, 5, 6, 7, 8, 9]
            delegate: Bouton {
                required property int modelData
                text: modelData
                implicitWidth: 52
                focusPolicy: Qt.NoFocus
                onClicked: pave.partie.saisirChiffre(pave.joueur, modelData)
            }
        }
        Bouton {
            text: "←"
            implicitWidth: 52
            focusPolicy: Qt.NoFocus
            Accessible.name: qsTr("Effacer")
            onClicked: pave.partie.effacerChiffre(pave.joueur)
        }
        Bouton {
            text: "0"
            implicitWidth: 52
            focusPolicy: Qt.NoFocus
            onClicked: pave.partie.saisirChiffre(pave.joueur, 0)
        }
        Bouton {
            text: qsTr("OK")
            principal: true
            implicitWidth: 52
            focusPolicy: Qt.NoFocus
            onClicked: { pave.partie.validerSaisie(pave.joueur); pave.ferme() }
        }
    }
}
