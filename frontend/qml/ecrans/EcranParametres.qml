pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Paramètres (décisions 36 et 41) : langue, affichage, son, solveur de l'IA. Chaque choix est appliqué aussitôt
// (l'écran change sous vos yeux) et mémorisé automatiquement ; « Rétablir » remet les valeurs d'origine.
// Taille du texte et contraste viendront avec leurs fonctions (rien ici ne reste sans effet).
Item {
    id: ecran
    objectName: "ecranParametres"

    required property ModeleParametres parametres
    signal retour()

    StackView.onActivated: premier.forceActiveFocus(Qt.TabFocusReason)
    Keys.onEscapePressed: ecran.retour()

    component Sous: Text {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        color: Theme.encre; font.pixelSize: 14; font.family: Theme.lettrage; font.letterSpacing: 1
        font.capitalization: Font.AllUppercase
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Math.min(ecran.width, ecran.height) * 0.04
        spacing: 12

        Text {
            text: qsTr("PARAMÈTRES")
            color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 26; font.letterSpacing: 2
        }

        // Si l'écran est trop petit, les cartes défilent : rien ne sort de la fenêtre.
        Flickable {
            id: defilement
            objectName: "defilement"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: width
            contentHeight: cartes.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            GridLayout {
                id: cartes
                width: defilement.width - (defilement.contentHeight > defilement.height ? 14 : 0)
                readonly property bool deuxColonnes: ecran.width >= 720
                columns: deuxColonnes ? 2 : 1
                columnSpacing: 12
                rowSpacing: 12

                CarteReglage {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 100
                    Layout.alignment: Qt.AlignTop
                    Layout.row: 0; Layout.column: 0
                    titre: qsTr("Langue")
                    description: qsTr("Le changement est immédiat et mémorisé.")
                    Segments {
                        id: premier
                        objectName: "langue"
                        Layout.fillWidth: true
                        valeur: ecran.parametres.langue
                        options: [{cle: "fr", texte: "Français"}, {cle: "en", texte: "English"}]
                        onChoisi: (cle) => ecran.parametres.langue = cle
                    }
                }

                CarteReglage {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 100
                    Layout.alignment: Qt.AlignTop
                    Layout.row: cartes.deuxColonnes ? 0 : 1
                    Layout.column: cartes.deuxColonnes ? 1 : 0
                    Layout.rowSpan: cartes.deuxColonnes ? 2 : 1
                    titre: qsTr("Affichage")
                    description: qsTr("Calque : fond clair, pour le vidéoprojecteur. Cyanotype : thème de nuit, trait clair sur bleu sombre.")
                    Segments {
                        objectName: "theme"
                        Layout.fillWidth: true
                        valeur: ecran.parametres.sombre ? "cyanotype" : "calque"
                        options: [{cle: "calque", texte: qsTr("Calque")}, {cle: "cyanotype", texte: qsTr("Cyanotype")}]
                        onChoisi: (cle) => ecran.parametres.sombre = (cle === "cyanotype")
                    }
                    Sous { text: qsTr("Animations"); Layout.topMargin: 4 }
                    Segments {
                        objectName: "animations"
                        Layout.fillWidth: true
                        valeur: ecran.parametres.moinsAnimations ? "reduites" : "completes"
                        options: [{cle: "completes", texte: qsTr("Complètes")}, {cle: "reduites", texte: qsTr("Réduites")}]
                        onChoisi: (cle) => ecran.parametres.moinsAnimations = (cle === "reduites")
                    }
                    Text {
                        text: qsTr("« Réduites » : les robots sautent au lieu de glisser, et les écrans changent sans glissement.")
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        color: Theme.encre; opacity: 0.8; font.pixelSize: 14
                    }
                }

                CarteReglage {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 100
                    Layout.alignment: Qt.AlignTop
                    Layout.row: cartes.deuxColonnes ? 1 : 2
                    Layout.column: 0
                    titre: qsTr("Solveur de l'IA")
                    description: qsTr("Chaque solveur est un programme séparé, lancé par le jeu.")
                    Segments {
                        objectName: "solveur"
                        Layout.fillWidth: true
                        valeur: ecran.parametres.solveur
                        options: [{cle: "prolog", texte: "Prolog"}, {cle: "python", texte: "Python"}]
                        onChoisi: (cle) => ecran.parametres.solveur = cle
                    }
                    Segments {
                        objectName: "algorithme"
                        Layout.fillWidth: true
                        valeur: ecran.parametres.algorithme
                        options: [{cle: "bfs", texte: "BFS"}, {cle: "dfs", texte: "DFS"},
                                  {cle: "iddfs", texte: "IDDFS"}, {cle: "ida", texte: "IDA*"}, {cle: "astar", texte: "A*"}]
                        onChoisi: (cle) => ecran.parametres.algorithme = cle
                    }
                    Text {
                        objectName: "etatSolveur"
                        text: ecran.parametres.solveurBranche
                              ? qsTr("Solveur prêt ✓")
                              : qsTr("Solveur introuvable : le jeu n'a pas pu le lancer. Vérifiez que Python ou SWI-Prolog est installé.")
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        color: Theme.encre; opacity: 0.8; font.pixelSize: 14
                    }
                }

                // Son (décisions 25, 27, 45) : bruitages de la partie et musique des menus ; coupé, rien n'est joué.
                CarteReglage {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 100
                    Layout.alignment: Qt.AlignTop
                    Layout.row: cartes.deuxColonnes ? 2 : 3
                    Layout.column: cartes.deuxColonnes ? 1 : 0
                    titre: qsTr("Son")
                    description: qsTr("Une musique accompagne les menus et se tait pendant la partie, pour ne pas gêner la réflexion ; la partie a ses bruitages : annonces, coups, réussite.")
                    Segments {
                        objectName: "son"
                        Layout.fillWidth: true
                        valeur: ecran.parametres.sonCoupe ? "coupe" : "active"
                        options: [{cle: "active", texte: qsTr("Activé")}, {cle: "coupe", texte: qsTr("Coupé")}]
                        onChoisi: (cle) => ecran.parametres.sonCoupe = (cle === "coupe")
                    }
                    Sous { text: qsTr("Volume des effets : %1 %").arg(ecran.parametres.volumeEffets); Layout.topMargin: 4 }
                    Slider {
                        objectName: "volume"
                        Layout.fillWidth: true
                        enabled: !ecran.parametres.sonCoupe
                        opacity: enabled ? 1 : 0.4
                        from: 0; to: 100; stepSize: 5
                        value: ecran.parametres.volumeEffets
                        Accessible.name: qsTr("Volume des effets")
                        onMoved: ecran.parametres.volumeEffets = Math.round(value)
                    }
                    Sous { text: qsTr("Volume de la musique : %1 %").arg(ecran.parametres.volumeMusique) }
                    Slider {
                        objectName: "volumeMusique"
                        Layout.fillWidth: true
                        enabled: !ecran.parametres.sonCoupe
                        opacity: enabled ? 1 : 0.4
                        from: 0; to: 100; stepSize: 5
                        value: ecran.parametres.volumeMusique
                        Accessible.name: qsTr("Volume de la musique")
                        onMoved: ecran.parametres.volumeMusique = Math.round(value)
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            Bouton {
                objectName: "retablir"
                text: qsTr("Rétablir les valeurs par défaut")
                Layout.fillWidth: true
                Layout.maximumWidth: 460
                onClicked: ecran.parametres.retablir()
            }
            Item { Layout.fillWidth: true }
            Bouton { objectName: "retour"; text: qsTr("Retour"); principal: true; onClicked: ecran.retour() }
        }
    }
}
