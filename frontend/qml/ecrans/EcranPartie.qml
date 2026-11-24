pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

// Écran de partie (décision 19) : le plan à gauche, le cartouche à droite, qui suit les phases.
// Aucune règle du jeu ici : tout passe par le modèle `partie`, y compris le clavier.
Item {
    id: ecran

    required property ModelePartie partie
    property int joueurPave: -1          // joueur dont le pavé de chiffres est ouvert
    signal quitter()

    focus: true
    Component.onCompleted: forceActiveFocus()

    function nomCible() {
        const formes = { cercle: qsTr("CERCLE"), triangle: qsTr("TRIANGLE"), carre: qsTr("CARRÉ"),
                         hexagone: qsTr("HEXAGONE"), vortex: qsTr("VORTEX") }
        const couleurs = { R: qsTr("ROUGE"), V: qsTr("VERT"), B: qsTr("BLEU"), J: qsTr("JAUNE"), N: qsTr("NOIR") }
        return qsTr("%1 %2").arg(formes[partie.cible.forme]).arg(couleurs[partie.cible.lettre])
    }

    function chrono(ms) {
        const s = Math.ceil(ms / 1000)
        return Math.floor(s / 60) + ":" + String(s % 60).padStart(2, "0")
    }

    function consigne() {
        switch (partie.phase) {
        case "reflexion": return qsTr("Appuyez sur votre touche pour annoncer un nombre de coups.")
        case "sablier": return qsTr("Une meilleure annonce ? Touche, nombre, puis Entrée.")
        case "demonstration": return qsTr("%1 démontre : choisissez un robot (R, V, B, J, N), puis les flèches.")
                                     .arg(partie.joueurs.prenom(partie.demonstrateur))
        default: return ""
        }
    }

    Keys.onPressed: (event) => { event.accepted = ecran.partie.toucheAppuyee(event.key, event.text) }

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

            // La solution de l'IA (tranche 2), au-dessus des cibles et sous les robots.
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

        // Le cartouche.
        Rectangle {
            Layout.preferredWidth: Math.max(300, ecran.width * 0.32)
            Layout.fillHeight: true
            color: Theme.papier
            border.color: Theme.encre
            border.width: 2

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12

                BandePhases { phase: ecran.partie.phase }

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: qsTr("MANCHE %1").arg(ecran.partie.numeroManche)
                        color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 16; opacity: 0.7
                        Layout.fillWidth: true
                    }
                    Text {
                        visible: ecran.partie.tempsRestantMs >= 0
                        text: ecran.chrono(ecran.partie.tempsRestantMs)
                        color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 40
                    }
                }

                Text {
                    text: ecran.nomCible()
                    color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 24
                    Layout.fillWidth: true; wrapMode: Text.WordWrap
                }

                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.encre; opacity: 0.4 }

                Repeater {
                    model: ecran.partie.joueurs
                    delegate: LigneJoueur {
                        Layout.fillWidth: true
                        onChoisi: (j) => {
                            ecran.partie.ouvrirSaisie(j)
                            ecran.joueurPave = j
                            ecran.forceActiveFocus()
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.encre; opacity: 0.4 }

                Text {
                    visible: ecran.partie.phase === "demonstration"
                    text: qsTr("COUP %1 / %2").arg(ecran.partie.nombreCoups).arg(ecran.partie.annonceDemonstrateur)
                    color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 26
                }
                Nomenclature {
                    visible: (ecran.partie.phase === "demonstration" || ecran.partie.phase === "resultat")
                             && ecran.partie.nomenclature.length > 0
                    coups: ecran.partie.nomenclature
                }

                // Résultat de la manche (décision 19) ; le tracé de l'IA viendra avec la tranche 2.
                Rectangle {
                    visible: ecran.partie.phase === "resultat"
                    Layout.fillWidth: true
                    implicitHeight: verdict.implicitHeight + 20
                    color: ecran.partie.gagnant >= 0 ? Theme.accent : "transparent"
                    border.color: Theme.encre
                    border.width: ecran.partie.gagnant >= 0 ? 0 : 2
                    Text {
                        id: verdict
                        anchors.fill: parent
                        anchors.margins: 10
                        wrapMode: Text.WordWrap
                        color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 20
                        text: ecran.partie.gagnant >= 0
                              ? qsTr("MANCHE GAGNÉE · %1 · %2 COUPS").arg(ecran.partie.joueurs.prenom(ecran.partie.gagnant))
                                                                     .arg(ecran.partie.nombreCoups)
                              : qsTr("PERSONNE N'A RÉUSSI · la cible retourne dans la pile")
                    }
                }

                Text {
                    text: ecran.consigne()
                    color: Theme.encre; font.pixelSize: 15
                    Layout.fillWidth: true; wrapMode: Text.WordWrap
                }
                Text {
                    visible: ecran.partie.message !== ""
                    text: ecran.partie.message
                    color: "#B3261E"; font.pixelSize: 15
                    Layout.fillWidth: true; wrapMode: Text.WordWrap
                }

                PaveChiffres {
                    visible: ecran.joueurPave >= 0 && (ecran.partie.phase === "reflexion" || ecran.partie.phase === "sablier")
                    partie: ecran.partie
                    joueur: ecran.joueurPave
                    Layout.alignment: Qt.AlignHCenter
                    onFerme: { ecran.joueurPave = -1; ecran.forceActiveFocus() }
                }

                Item { Layout.fillHeight: true }

                RowLayout {
                    Layout.fillWidth: true
                    Bouton {
                        visible: ecran.partie.phase === "demonstration"
                        text: qsTr("Abandonner")
                        Layout.fillWidth: true
                        onClicked: { ecran.partie.abandonner(); ecran.forceActiveFocus() }
                    }
                    Bouton {
                        visible: ecran.partie.phase === "resultat"
                        text: qsTr("Manche suivante · Entrée")
                        principal: true
                        Layout.fillWidth: true
                        onClicked: { ecran.partie.mancheSuivante(); ecran.forceActiveFocus() }
                    }
                    Bouton {
                        text: qsTr("Pause · Échap")
                        Layout.fillWidth: true
                        onClicked: { ecran.partie.mettreEnPause(); ecran.forceActiveFocus() }
                    }
                }
            }
        }
    }

    Pause {
        anchors.fill: parent
        partie: ecran.partie
        onQuitter: ecran.quitter()
    }
}
