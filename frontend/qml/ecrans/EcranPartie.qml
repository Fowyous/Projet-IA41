pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Écran de partie du squelette : le plan à gauche, un cartouche minimal à droite.
// Aucune règle du jeu ici : tout passe par le modèle `partie`.
Item {
    id: ecran

    required property ModelePartie partie

    focus: true
    Component.onCompleted: forceActiveFocus()

    function nomCible() {
        const formes = { cercle: qsTr("CERCLE"), triangle: qsTr("TRIANGLE"), carre: qsTr("CARRÉ"),
                         hexagone: qsTr("HEXAGONE"), vortex: qsTr("VORTEX") }
        const couleurs = { R: qsTr("ROUGE"), V: qsTr("VERT"), B: qsTr("BLEU"), J: qsTr("JAUNE"), N: qsTr("NOIR") }
        return qsTr("%1 %2").arg(formes[partie.cible.forme]).arg(couleurs[partie.cible.lettre])
    }

    Keys.onPressed: (event) => {
        const lettres = { [Qt.Key_R]: "R", [Qt.Key_V]: "V", [Qt.Key_B]: "B", [Qt.Key_J]: "J", [Qt.Key_N]: "N" }
        const directions = { [Qt.Key_Up]: "N", [Qt.Key_Right]: "E", [Qt.Key_Down]: "S", [Qt.Key_Left]: "O" }
        if (lettres[event.key] !== undefined)
            partie.robotSelectionne = lettres[event.key]
        else if (directions[event.key] !== undefined)
            partie.deplacer(directions[event.key])
        else
            return
        event.accepted = true
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: Math.min(ecran.width, ecran.height) * 0.03
        spacing: anchors.margins

        Planche {
            id: planche
            Layout.fillWidth: true
            Layout.fillHeight: true

            Murs { valeurs: ecran.partie.murs; tailleCase: planche.tailleCase }

            // La cible de la manche, sur l'aplat d'accent, et son symbole en grand dans le bloc central.
            Rectangle {
                x: ecran.partie.cible.colonne * planche.tailleCase
                y: ecran.partie.cible.ligne * planche.tailleCase
                width: planche.tailleCase
                height: width
                color: Theme.accent
                Cible {
                    anchors.fill: parent
                    forme: ecran.partie.cible.forme
                    couleur: Theme.couleurRobot(ecran.partie.cible.lettre)
                }
            }
            Cible {
                x: 7 * planche.tailleCase
                y: 7 * planche.tailleCase
                width: 2 * planche.tailleCase
                height: width
                forme: ecran.partie.cible.forme
                couleur: Theme.couleurRobot(ecran.partie.cible.lettre)
            }

            // La solution de l'IA, au-dessus des cibles et sous les robots.
            Trace {
                anchors.fill: parent
                solution: ecran.partie.solution
                tailleCase: planche.tailleCase
            }

            Repeater {
                model: ecran.partie.robots
                delegate: Robot {
                    id: robot
                    tailleCase: planche.tailleCase
                    selectionne: robot.lettre === ecran.partie.robotSelectionne
                    onChoisi: (l) => ecran.partie.robotSelectionne = l
                }
            }
        }

        // Cartouche minimal.
        Rectangle {
            Layout.preferredWidth: ecran.width * 0.3
            Layout.fillHeight: true
            color: Theme.papier
            border.color: Theme.encre
            border.width: 2

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 20
                spacing: 16

                Text {
                    text: qsTr("CIBLE")
                    color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 16; opacity: 0.7
                }
                Text {
                    text: ecran.nomCible()
                    color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 26
                    Layout.fillWidth: true; wrapMode: Text.WordWrap
                }
                Text {
                    text: qsTr("COUPS : %1").arg(ecran.partie.nombreCoups)
                    color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 26
                }
                Rectangle {
                    visible: ecran.partie.cibleAtteinte
                    Layout.fillWidth: true
                    implicitHeight: atteinte.implicitHeight + 16
                    color: Theme.accent
                    Text {
                        id: atteinte
                        anchors.centerIn: parent
                        text: qsTr("CIBLE ATTEINTE")
                        color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 22
                    }
                }

                Item { Layout.fillHeight: true }

                Button {
                    text: qsTr("Solution de l'IA")
                    // Atteignable par Tab, puis le focus revient au plateau (tout au clavier, décision 33).
                    focusPolicy: Qt.TabFocus
                    Layout.fillWidth: true
                    onClicked: { ecran.partie.demanderSolution(); ecran.forceActiveFocus() }
                }
                Button {
                    text: qsTr("Recommencer")
                    focusPolicy: Qt.TabFocus
                    Layout.fillWidth: true
                    onClicked: { ecran.partie.recommencer(); ecran.forceActiveFocus() }
                }
            }
        }
    }
}
