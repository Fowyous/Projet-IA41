pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// L'Atelier (décisions 24 et 37) : le plan à gauche, le cartouche à droite en trois étapes,
// ① Position, ② Modifier, ③ Résoudre. Aucune règle ici : tout passe par le modèle `atelier`.
Item {
    id: ecran

    required property ModeleAtelier atelier
    signal retour()

    objectName: "ecranAtelier"
    Component.onCompleted: planche.forceActiveFocus()

    function repere(c) { return String.fromCharCode(65 + c.colonne) + (c.ligne + 1) }

    component Titre: Text {
        color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 16; font.letterSpacing: 1
        Layout.topMargin: 6
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: Math.min(ecran.width, ecran.height) * 0.03
        spacing: anchors.margins

        Planche {
            id: planche
            Layout.fillWidth: true
            Layout.fillHeight: true
            // Le clavier du plan (décision 37) n'agit que si le plan a le focus : ce qu'on tape dans les
            // champs du cartouche ne déplace jamais un robot.
            activeFocusOnTab: true
            Keys.onPressed: (event) => { event.accepted = ecran.atelier.toucheAppuyee(event.key, event.text) }

            Murs { valeurs: ecran.atelier.murs; tailleCase: planche.tailleCase }
            Diagonales { valeurs: ecran.atelier.diagonales; tailleCase: planche.tailleCase }

            // Focus clavier visible sur le plan (WCAG 2.4.7) : contour d'accent, comme les boutons.
            Rectangle {
                visible: planche.activeFocus
                anchors.fill: parent
                anchors.margins: -Math.max(6, planche.tailleCase * 0.2)
                color: "transparent"
                border.color: Theme.accent
                border.width: 3
            }

            // Un clic sur une case vide : y placer le robot choisi.
            Item {
                anchors.fill: parent
                TapHandler {
                    onTapped: (point) => {
                        ecran.atelier.cliquerCase(Math.floor(point.position.x / planche.tailleCase),
                                                  Math.floor(point.position.y / planche.tailleCase))
                        planche.forceActiveFocus()
                    }
                }
            }

            // Toutes les cibles du plateau ; la cible choisie sur l'aplat d'accent. Un clic la choisit
            // (ou, si un robot est choisi, y pose le robot).
            Repeater {
                model: ecran.atelier.cibles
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
                    TapHandler {
                        onTapped: {
                            if (ecran.atelier.robotSelectionne !== "")
                                ecran.atelier.cliquerCase(caseCible.modelData.colonne, caseCible.modelData.ligne)
                            else
                                ecran.atelier.choisirCible(caseCible.modelData.index)
                            planche.forceActiveFocus()
                        }
                    }
                }
            }

            Trace {
                objectName: "traceIA"
                anchors.fill: parent
                solution: ecran.atelier.solution
                tailleCase: planche.tailleCase
                visible: ecran.atelier.solution.length > 0
                actif: visible
            }

            Repeater {
                model: ecran.atelier.robots
                delegate: Robot {
                    id: robot
                    tailleCase: planche.tailleCase
                    deplacable: true
                    selectionne: robot.lettre === ecran.atelier.robotSelectionne
                    onChoisi: (l) => { ecran.atelier.choisirRobot(l); planche.forceActiveFocus() }
                    onDepose: (c, l) => { ecran.atelier.placerRobot(robot.lettre, c, l); planche.forceActiveFocus() }
                }
            }

            // Curseur du clavier : la case où Entrée posera le robot.
            Rectangle {
                visible: ecran.atelier.curseur.colonne !== undefined
                x: (ecran.atelier.curseur.colonne ?? 0) * planche.tailleCase
                y: (ecran.atelier.curseur.ligne ?? 0) * planche.tailleCase
                width: planche.tailleCase
                height: width
                color: "transparent"
                border.color: Theme.accent
                border.width: 3
            }

            // La raison d'un refus, posée sous la case en cause (décision 24).
            Rectangle {
                objectName: "refus"
                visible: ecran.atelier.refus !== "" && ecran.atelier.caseRefus.colonne !== undefined
                width: Math.min(texteRefus.implicitWidth + 12, planche.tailleCase * 16)
                height: texteRefus.implicitHeight + 8
                x: Math.max(0, Math.min((ecran.atelier.caseRefus.colonne ?? 0) * planche.tailleCase, planche.tailleCase * 16 - width))
                y: Math.max(0, Math.min(((ecran.atelier.caseRefus.ligne ?? 0) + 1) * planche.tailleCase, planche.tailleCase * 16 - height))
                color: Theme.papier
                border.color: "#B3261E"
                border.width: 2
                Text {
                    id: texteRefus
                    anchors.centerIn: parent
                    text: ecran.atelier.refus
                    color: "#B3261E"; font.pixelSize: Math.max(11, planche.tailleCase * 0.3)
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
                spacing: 8

                Text {
                    text: qsTr("ATELIER")
                    color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 22; font.letterSpacing: 2
                }
                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: qsTr("PLAN N°")
                        color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 13; opacity: 0.7
                    }
                    TextField {
                        id: reference
                        objectName: "reference"
                        Layout.fillWidth: true
                        readOnly: true
                        text: ecran.atelier.reference
                        onTextChanged: cursorPosition = 0 // le début (l'édition) reste visible
                        font.family: Theme.lettrage
                    }
                    Bouton {
                        text: qsTr("Copier")
                        implicitWidth: 84
                        font.pixelSize: 13
                        onClicked: { reference.selectAll(); reference.copy(); reference.deselect() }
                    }
                }

                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.encre; opacity: 0.4 }

                Flickable {
                    id: defilement
                    objectName: "defilement"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    contentHeight: etapes.implicitHeight
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollIndicator.vertical: ScrollIndicator {}

                    ColumnLayout {
                        id: etapes
                        width: defilement.width
                        spacing: 8

                        Titre { text: qsTr("① POSITION") }
                        RowLayout {   // édition (décisions 12 et 24) : tire une position de l'édition choisie
                            Layout.fillWidth: true
                            Text {
                                text: qsTr("Édition")
                                color: Theme.encre; font.pixelSize: 13
                            }
                            RadioButton {
                                objectName: "edition1999"
                                text: "1999"
                                font.family: Theme.lettrage
                                font.pixelSize: 15
                                checked: ecran.atelier.edition === "1999"
                                onToggled: ecran.atelier.tirer("1999") // recliquer l'édition choisie ne retire pas
                            }
                            RadioButton {
                                objectName: "edition2013"
                                text: "2013"
                                font.family: Theme.lettrage
                                font.pixelSize: 15
                                checked: ecran.atelier.edition === "2013"
                                onToggled: ecran.atelier.tirer("2013") // recliquer l'édition choisie ne retire pas
                            }
                        }
                        Bouton {
                            text: qsTr("Tirer une position")
                            Layout.fillWidth: true
                            onClicked: ecran.atelier.tirer()
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            TextField {
                                id: champReference
                                objectName: "champReference"
                                Layout.fillWidth: true
                                placeholderText: qsTr("Coller une référence")
                                onAccepted: ecran.atelier.collerReference(text)
                            }
                            Bouton {
                                text: qsTr("Charger")
                                implicitWidth: 92
                                font.pixelSize: 13
                                onClicked: ecran.atelier.collerReference(champReference.text)
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            ComboBox {
                                id: listePlanches
                                objectName: "listePlanches"
                                Layout.fillWidth: true
                                model: ecran.atelier.planches
                                displayText: count > 0 ? currentText : qsTr("Bibliothèque vide")
                            }
                            Bouton {
                                text: qsTr("Ouvrir")
                                implicitWidth: 84
                                font.pixelSize: 13
                                enabled: listePlanches.count > 0
                                onClicked: ecran.atelier.ouvrir(listePlanches.currentText)
                            }
                            Bouton {
                                text: "✕"
                                implicitWidth: 40
                                enabled: listePlanches.count > 0
                                Accessible.name: qsTr("Supprimer cette planche")
                                onClicked: ecran.atelier.supprimer(listePlanches.currentText)
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            TextField {
                                id: nomPlanche
                                objectName: "nomPlanche"
                                Layout.fillWidth: true
                                placeholderText: qsTr("Nom de la planche")
                                onAccepted: if (ecran.atelier.enregistrer(text)) text = ""
                            }
                            Bouton {
                                text: qsTr("Enregistrer")
                                implicitWidth: 136
                                font.pixelSize: 13
                                onClicked: if (ecran.atelier.enregistrer(nomPlanche.text)) nomPlanche.text = ""
                            }
                        }

                        Titre { text: qsTr("② MODIFIER") }
                        Text {
                            text: qsTr("Cliquez un robot puis une case, ou glissez-le. Au clavier : sa lettre, les flèches, Entrée. Un clic sur une cible, ou la touche C, la choisit.")
                            color: Theme.encre; font.pixelSize: 13
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                        Text {
                            visible: ecran.atelier.refus !== ""
                            text: ecran.atelier.refus
                            color: "#B3261E"; font.pixelSize: 13
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        Titre { text: qsTr("③ RÉSOUDRE") }
                        Bouton {
                            objectName: "resoudre"
                            text: ecran.atelier.enRecherche ? qsTr("Arrêter") : qsTr("Faire résoudre par l'IA")
                            principal: !ecran.atelier.enRecherche
                            Layout.fillWidth: true
                            onClicked: ecran.atelier.enRecherche ? ecran.atelier.arreter() : ecran.atelier.resoudre()
                        }
                        Text {
                            visible: ecran.atelier.enRecherche
                            text: qsTr("%1 positions explorées").arg(Number(ecran.atelier.explorees).toLocaleString(Qt.locale("fr_FR"), 'f', 0))
                            color: Theme.encre; font.pixelSize: 13
                        }
                        Escalier {
                            visible: ecran.atelier.escalier.length > 0
                            marches: ecran.atelier.escalier
                        }
                        Text {
                            objectName: "preuveAtelier"
                            visible: ecran.atelier.preuve !== ""
                            text: ecran.atelier.preuve
                            color: Theme.encre; font.pixelSize: 13
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                        Text {
                            visible: ecran.atelier.sansSolution
                            text: qsTr("Pas de solution trouvée.")
                            color: Theme.encre; font.pixelSize: 13
                        }
                        Nomenclature {
                            visible: ecran.atelier.solution.length > 0
                            coups: ecran.atelier.solution.map(c => ({ numero: c.numero, lettre: c.lettre,
                                                                      direction: c.direction, arrivee: ecran.repere(c.arrivee) }))
                        }
                    }
                }

                Bouton {
                    text: qsTr("Retour")
                    Layout.fillWidth: true
                    onClicked: ecran.retour()
                }
            }
        }
    }
}
