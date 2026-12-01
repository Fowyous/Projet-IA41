pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// L'équipe et les règles (décision 25) : les règles des deux éditions en courtes animations sur de petits plans,
// les changements de 2013 mis en évidence, et les fiches des 5 robots (décisions 13, 14, 39). Les règles sont
// celles de la logique (docs/logique/recherche-regles-officielles.md et brainstorming.md, décisions B4 à B12).
// La page « Comment pense l'IA » viendra avec l'IA.
Item {
    id: ecran
    objectName: "ecranRegles"

    signal retour()
    property string onglet: "1999"

    StackView.onActivated: onglets.forceActiveFocus(Qt.TabFocusReason)
    Keys.onEscapePressed: ecran.retour()

    // Deux ou trois colonnes de cartes selon la largeur : rien ne sort de la fenêtre.
    readonly property int colonnes: width > 1150 ? 3 : 2

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Math.min(ecran.width, ecran.height) * 0.04
        spacing: 12

        Text {
            text: qsTr("L'ÉQUIPE ET LES RÈGLES")
            color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 26; font.letterSpacing: 2
        }
        Segments {
            id: onglets
            objectName: "onglet"
            Layout.fillWidth: true
            Layout.maximumWidth: 720
            valeur: ecran.onglet
            options: [{cle: "1999", texte: qsTr("Règles 1999")}, {cle: "2013", texte: qsTr("Règles 2013")},
                      {cle: "equipe", texte: qsTr("L'équipe")}]
            onChoisi: (cle) => { ecran.onglet = cle; defilement.contentY = 0 }
        }

        Flickable {
            id: defilement
            objectName: "defilement"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentHeight: pages.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            ScrollIndicator.vertical: ScrollIndicator {}

            Item {
                id: pages
                width: defilement.width
                implicitHeight: (ecran.onglet === "1999" ? regles1999 : ecran.onglet === "2013" ? regles2013 : equipe).implicitHeight

                // --- Règles de 1999 ---
                GridLayout {
                    id: regles1999
                    visible: ecran.onglet === "1999"
                    width: parent.width
                    columns: ecran.colonnes
                    columnSpacing: 12; rowSpacing: 12

                    CarteRegle {
                        Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                        titre: qsTr("Le robot glisse")
                        texte: qsTr("Un robot avance tout droit jusqu'au premier obstacle : un mur, un autre robot ou le bord. Il ne s'arrête jamais en route.")
                        Scene {
                            anchors.fill: parent
                            murs: [{colonne: 3, ligne: 4, cote: "E"}]
                            depart: [{lettre: "R", colonne: 0, ligne: 4}, {lettre: "B", colonne: 3, ligne: 1}]
                            etapes: [{lettre: "R", colonne: 3, ligne: 4, sens: "E"}, {lettre: "R", colonne: 3, ligne: 2, sens: "N"}]
                        }
                    }
                    CarteRegle {
                        Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                        titre: qsTr("Le ricochet")
                        texte: qsTr("Le robot de la cible doit changer de direction au moins une fois. Y arriver tout droit ne compte pas.")
                        Scene {
                            anchors.fill: parent
                            murs: [{colonne: 4, ligne: 0, cote: "E"}, {colonne: 4, ligne: 0, cote: "S"}]
                            cibles: [{colonne: 4, ligne: 0, forme: "cercle", lettre: "R"}]
                            depart: [{lettre: "R", colonne: 1, ligne: 4}]
                            etapes: [{lettre: "R", colonne: 1, ligne: 0, sens: "N"}, {lettre: "R", colonne: 4, ligne: 0, sens: "E"}]
                            verdict: "ok"
                        }
                    }
                    CarteRegle {
                        Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                        titre: qsTr("La cible et le vortex")
                        texte: qsTr("Le robot de la couleur de la cible doit s'arrêter dessus. Le vortex, multicolore, accepte n'importe quel robot.")
                        Scene {
                            anchors.fill: parent
                            murs: [{colonne: 5, ligne: 2, cote: "N"}, {colonne: 2, ligne: 2, cote: "O"}]
                            cibles: [{colonne: 2, ligne: 2, forme: "vortex", lettre: "N"}]
                            depart: [{lettre: "B", colonne: 5, ligne: 5}]
                            etapes: [{lettre: "B", colonne: 5, ligne: 2, sens: "N"}, {lettre: "B", colonne: 2, ligne: 2, sens: "O"}]
                            verdict: "ok"
                        }
                    }
                    CarteRegle {
                        Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                        titre: qsTr("Annoncer")
                        texte: qsTr("Chacun cherche en silence. Le premier qui annonce un nombre de coups lance le sablier (60 s en Classique). Jusqu'à la fin du sablier, chacun peut annoncer, et baisser sa propre annonce, jamais la monter.")
                    }
                    CarteRegle {
                        Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                        titre: qsTr("Démontrer")
                        texte: qsTr("La plus petite annonce démontre d'abord, en au plus le nombre annoncé. Échec : les robots reviennent et l'annonce suivante démontre. Personne ne réussit : la cible retourne dans la pile. Réussite : le joueur gagne la cible, et les robots restent où ils sont.")
                    }
                    CarteRegle {
                        Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                        titre: qsTr("Pas de rebond")
                        texte: qsTr("Un robot ne peut pas repartir aussitôt d'où il vient, juste après son coup.")
                        Scene {
                            anchors.fill: parent
                            depart: [{lettre: "V", colonne: 0, ligne: 3}]
                            etapes: [{lettre: "V", colonne: 5, ligne: 3, sens: "E"}]
                            verdict: "non" // l'étape refusée, le retour vers l'ouest, n'est pas jouée
                        }
                    }
                    CarteRegle {
                        Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                        titre: qsTr("Égalité d'annonces")
                        texte: qsTr("À annonces égales, le joueur qui a le moins de cibles démontre d'abord, puis le premier à avoir annoncé.")
                    }
                    CarteRegle {
                        Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                        titre: qsTr("Fin de partie")
                        texte: qsTr("Le premier à 8, 6 ou 5 cibles gagne, à 2, 3 ou 4 joueurs (toutes les cibles seul ou à 5 et plus). Égalité finale : victoire partagée.")
                    }
                }

                // --- Règles de 2013 : ce qui change, puis ce qui reste ---
                GridLayout {
                    id: regles2013
                    visible: ecran.onglet === "2013"
                    width: parent.width
                    columns: ecran.colonnes
                    columnSpacing: 12; rowSpacing: 12

                    CarteRegle {
                        Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                        nouveau: true
                        titre: qsTr("Les barrières diagonales")
                        texte: qsTr("Un robot qui entre sur une barrière tourne d'un quart de tour et continue ; le robot de la couleur de la barrière la traverse. Aucun robot ne s'arrête dessus. Tourner ainsi compte comme ricochet.")
                        Scene {
                            anchors.fill: parent
                            diagonales: [{colonne: 2, ligne: 2, lettre: "B", montante: true}]
                            depart: [{lettre: "R", colonne: 2, ligne: 5}]
                            etapes: [{lettre: "R", colonne: 2, ligne: 2, sens: "N"}, {lettre: "R", colonne: 5, ligne: 2, sens: "E"}]
                        }
                    }
                    CarteRegle {
                        Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                        nouveau: true
                        titre: qsTr("Un cinquième robot")
                        texte: qsTr("Nadir, le robot noir, rejoint les quatre autres. Au départ, aucun robot n'est posé sur une cible.")
                        Scene {
                            anchors.fill: parent
                            depart: [{lettre: "R", colonne: 1, ligne: 1}, {lettre: "V", colonne: 4, ligne: 1}, {lettre: "B", colonne: 1, ligne: 4},
                                     {lettre: "J", colonne: 4, ligne: 4}, {lettre: "N", colonne: 2, ligne: 2}]
                            etapes: [{lettre: "N", colonne: 2, ligne: 0, sens: "N"}, {lettre: "N", colonne: 5, ligne: 0, sens: "E"}]
                        }
                    }
                    CarteRegle {
                        Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                        nouveau: true
                        titre: qsTr("Exactement le nombre annoncé")
                        texte: qsTr("On démontre en exactement le nombre de coups annoncé. Arrivé sur la cible trop tôt, on continue, par exemple avec un autre robot, jusqu'au dernier coup.")
                    }
                    CarteRegle {
                        Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                        nouveau: true
                        titre: qsTr("Le rebond est permis")
                        texte: qsTr("Un robot peut repartir aussitôt d'où il vient.")
                        Scene {
                            anchors.fill: parent
                            depart: [{lettre: "V", colonne: 0, ligne: 3}]
                            etapes: [{lettre: "V", colonne: 5, ligne: 3, sens: "E"}, {lettre: "V", colonne: 0, ligne: 3, sens: "O"}]
                            verdict: "ok"
                        }
                    }
                    CarteRegle {
                        Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                        nouveau: true
                        titre: qsTr("Égalité d'annonces")
                        texte: qsTr("À annonces égales, le premier à avoir annoncé démontre d'abord.")
                    }
                    CarteRegle {
                        Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                        titre: qsTr("Comme en 1999")
                        texte: qsTr("Le robot glisse, le ricochet, la cible et le vortex, le sablier, la démonstration (au plus devient exactement), la fin de partie.")
                    }
                }

                // --- L'équipe : les fiches des 5 robots ---
                GridLayout {
                    id: equipe
                    visible: ecran.onglet === "equipe"
                    width: parent.width
                    columns: ecran.colonnes
                    columnSpacing: 12; rowSpacing: 12

                    Repeater {
                        model: [
                            {lettre: "R", nom: qsTr("Radar"), couleur: qsTr("rouge"), texte: qsTr("Corps carré sur quatre roues, grande antenne parabolique.")},
                            {lettre: "V", nom: qsTr("Vérin"), couleur: qsTr("vert"), texte: qsTr("Corps allongé entre deux chenilles.")},
                            {lettre: "B", nom: qsTr("Boussole"), couleur: qsTr("bleu"), texte: qsTr("Corps rond sur trois roues en triangle.")},
                            {lettre: "J", nom: qsTr("Jauge"), couleur: qsTr("jaune"), texte: qsTr("Corps compact, long mât de mesure vers l'avant.")},
                            {lettre: "N", nom: qsTr("Nadir"), couleur: qsTr("noir, édition 2013"), texte: qsTr("Corps plat, deux panneaux solaires en ailes : la silhouette la plus différente, pour rester reconnaissable sur fond sombre.")}
                        ]
                        delegate: CarteRegle {
                            id: fiche
                            required property var modelData
                            objectName: "fiche" + modelData.lettre
                            Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                            titre: modelData.nom + " · " + modelData.lettre
                            texte: modelData.couleur + ". " + modelData.texte
                            Scene {
                                anchors.fill: parent
                                n: 3
                                depart: [{lettre: fiche.modelData.lettre, colonne: 1, ligne: 1}]
                                // Il se tourne : l'œil capteur montre le sens de son dernier déplacement (décision 39).
                                etapes: [{lettre: fiche.modelData.lettre, colonne: 1, ligne: 1, sens: "E"},
                                         {lettre: fiche.modelData.lettre, colonne: 1, ligne: 1, sens: "N"},
                                         {lettre: fiche.modelData.lettre, colonne: 1, ligne: 1, sens: "O"}]
                            }
                        }
                    }
                    CarteRegle {
                        Layout.fillWidth: true; Layout.alignment: Qt.AlignTop
                        titre: qsTr("Une base commune")
                        texte: qsTr("Même œil capteur, tourné vers le dernier déplacement ; même trait ; même taille au sol. Le nom commence par la lettre de la couleur, imprimée sur le robot.")
                    }
                }
            }
        }

        Bouton {
            text: qsTr("Retour")
            Layout.alignment: Qt.AlignRight
            implicitWidth: 180
            onClicked: ecran.retour()
        }
    }
}
