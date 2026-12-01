pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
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
        if (partie.cible.forme === "vortex")
            return formes.vortex                 // le vortex vaut pour tous les robots
        //: Nom de la cible : %1 est la forme, %2 la couleur (en anglais : la couleur d'abord).
        return qsTr("%1 %2", "forme puis couleur").arg(formes[partie.cible.forme]).arg(couleurs[partie.cible.lettre])
    }

    function chrono(ms) {
        const s = Math.ceil(ms / 1000)
        return Math.floor(s / 60) + ":" + String(s % 60).padStart(2, "0")
    }

    function consigne() {
        switch (partie.phase) {
        case "reflexion": return qsTr("Appuyez sur votre touche pour annoncer un nombre de coups.")
        case "sablier": return qsTr("Une meilleure annonce ? Touche, nombre, puis Entrée.")
        case "demonstration": return partie.demonstrationParIA
                                     ? qsTr("%1 démontre sa solution.").arg(partie.joueurs.prenom(partie.demonstrateur))
                                     : qsTr("%1 démontre : choisissez un robot (R, V, B, J, N), puis les flèches.")
                                       .arg(partie.joueurs.prenom(partie.demonstrateur))
        default: return ""
        }
    }

    Keys.onPressed: (event) => {
        if (event.isAutoRepeat) {   // touche maintenue : pas un nouvel appui
            event.accepted = true
            return
        }
        event.accepted = ecran.partie.toucheAppuyee(event.key, event.text)
    }

    RowLayout {
        anchors.fill: parent
        enabled: !ecran.partie.enPause     // sous le voile, rien n'est joignable au clavier (Tab)
        anchors.margins: Math.min(ecran.width, ecran.height) * 0.03
        spacing: anchors.margins

        Planche {
            id: planche
            Layout.fillWidth: true
            Layout.fillHeight: true

            Murs { valeurs: ecran.partie.murs; tailleCase: planche.tailleCase }
            Diagonales { valeurs: ecran.partie.diagonales; tailleCase: planche.tailleCase }

            // Les 17 cibles du plateau (décision 31) : celle de la manche sur l'aplat d'accent,
            // les autres au trait ; et son symbole en grand dans le bloc central.
            Repeater {
                model: ecran.partie.cibles
                delegate: Rectangle {
                    id: caseCible
                    required property var modelData
                    required property int index
                    x: modelData.colonne * planche.tailleCase
                    y: modelData.ligne * planche.tailleCase
                    width: planche.tailleCase
                    height: width
                    color: modelData.choisie ? Theme.accent : "transparent"
                    Cible {
                        objectName: "cible" + caseCible.index
                        anchors.fill: parent
                        forme: caseCible.modelData.forme
                        couleur: Theme.couleurRobot(caseCible.modelData.lettre)
                        auTrait: !caseCible.modelData.choisie
                    }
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

            // La solution de l'IA, au-dessus des cibles et sous les robots ; seulement au résultat,
            // sinon elle donnerait la réponse.
            Trace {
                objectName: "traceIA"
                anchors.fill: parent
                visible: ecran.partie.phase === "resultat" && ecran.partie.solution.length > 0
                actif: visible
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
            objectName: "cartouche"
            Layout.preferredWidth: Math.max(300, ecran.width * 0.32)
            Layout.fillHeight: true
            color: Theme.papier
            border.color: Theme.encre
            border.width: 2

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 10

                // En-tête fixe : phases, manche et chrono, cible.
                BandePhases { phase: ecran.partie.phase; Layout.fillWidth: true }

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: qsTr("MANCHE %1").arg(ecran.partie.numeroManche)
                        color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 16; opacity: Theme.voile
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
                    color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 22
                    Layout.fillWidth: true; wrapMode: Text.WordWrap
                }

                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.encre; opacity: 0.4 }

                // Milieu qui défile : joueurs, démonstration, résultat, consigne.
                Flickable {
                    id: defilement
                    objectName: "defilement"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    contentHeight: milieu.implicitHeight
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollIndicator.vertical: ScrollIndicator {}

                    function allerEnBas() { contentY = Math.max(0, contentHeight - height) }
                    // Le contenu grandit après le changement de phase : on suit jusqu'en bas.
                    onContentHeightChanged: if (ecran.partie.phase === "demonstration" || ecran.partie.phase === "resultat") allerEnBas()

                    ColumnLayout {
                        id: milieu
                        width: defilement.width
                        spacing: 10

                        Repeater {
                            model: ecran.partie.joueurs
                            delegate: LigneJoueur {
                                id: lj
                                Layout.fillWidth: true
                                etatIA: ecran.partie.ia.etats[lj.index] ?? ({})
                                onChoisi: (j) => {
                                    ecran.partie.ouvrirSaisie(j)
                                    ecran.joueurPave = j
                                    ecran.forceActiveFocus()
                                }
                            }
                        }

                        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.encre; opacity: 0.4 }

                        PanneauIA {
                            ia: ecran.partie.ia
                            Layout.fillWidth: true
                        }

                        Text {
                            visible: ecran.partie.phase === "demonstration"
                            text: qsTr("COUP %1 / %2").arg(ecran.partie.nombreCoups).arg(ecran.partie.annonceDemonstrateur)
                            color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 24
                        }
                        Nomenclature {
                            visible: (ecran.partie.phase === "demonstration" || ecran.partie.phase === "resultat")
                                     && ecran.partie.nomenclature.length > 0
                            coups: ecran.partie.nomenclature
                        }

                        // Résultat de la manche (décisions 19 et 20).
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
                                color: ecran.partie.gagnant >= 0 ? Theme.encreSurAccent : Theme.encre; font.family: Theme.lettrage; font.pixelSize: 18
                                text: ecran.partie.gagnant >= 0
                                      ? qsTr("MANCHE GAGNÉE · %1 · %n COUP(S)", "", ecran.partie.nombreCoups).arg(ecran.partie.joueurs.prenom(ecran.partie.gagnant))
                                      : qsTr("PERSONNE N'A RÉUSSI · la cible retourne dans la pile")
                            }
                        }
                        Text {
                            objectName: "verdict"
                            visible: ecran.partie.verdict !== ""
                            text: ecran.partie.verdict
                            color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 18
                        }

                        Text {
                            objectName: "consigne"
                            text: ecran.consigne()
                            color: Theme.encre; font.pixelSize: 14
                            Layout.fillWidth: true; wrapMode: Text.WordWrap
                        }
                        Text {
                            visible: ecran.partie.message !== ""
                            text: ecran.partie.message
                            color: Theme.erreur; font.pixelSize: 14
                            Layout.fillWidth: true; wrapMode: Text.WordWrap
                        }
                    }
                }

                // Boutons toujours visibles, en bas.
                RowLayout {
                    Layout.fillWidth: true
                    Bouton {
                        objectName: "abandonner"
                        visible: ecran.partie.phase === "demonstration" && !ecran.partie.demonstrationParIA
                        text: qsTr("Abandonner")
                        Layout.fillWidth: true
                        onClicked: { ecran.partie.abandonner(); ecran.forceActiveFocus() }
                    }
                    Bouton {
                        visible: ecran.partie.phase === "resultat"
                        text: qsTr("Manche suivante")
                        principal: true
                        font.pixelSize: 14
                        font.letterSpacing: 0
                        Layout.fillWidth: true
                        onClicked: { ecran.partie.mancheSuivante(); ecran.forceActiveFocus() }
                    }
                    Bouton {
                        text: qsTr("Pause")
                        Accessible.description: qsTr("Touche Échap")
                        implicitWidth: 96
                        onClicked: { ecran.partie.mettreEnPause(); ecran.forceActiveFocus() }
                    }
                }
            }

            // Pavé de chiffres en surimpression, au-dessus des boutons ; visible tant que la saisie du joueur est ouverte.
            PaveChiffres {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 76
                z: 2
                visible: ecran.joueurPave >= 0 && ecran.partie.saisiesOuvertes.includes(ecran.joueurPave)
                partie: ecran.partie
                joueur: ecran.joueurPave
                onFerme: { ecran.joueurPave = -1; ecran.forceActiveFocus() }
            }
        }
    }

    // Pendant la démonstration et au résultat, on montre le bas du cartouche (dernier coup, verdict).
    Connections {
        target: ecran.partie
        function onEtatChanged() {
            if (ecran.partie.phase !== "reflexion" && ecran.partie.phase !== "sablier")
                ecran.joueurPave = -1
            if (ecran.partie.phase === "demonstration" || ecran.partie.phase === "resultat")
                Qt.callLater(defilement.allerEnBas)
        }
    }

    Pause {
        anchors.fill: parent
        partie: ecran.partie
        onQuitter: ecran.quitter()
        onVisibleChanged: if (!visible) ecran.forceActiveFocus()   // à la reprise, le clavier revient au jeu
    }
}
