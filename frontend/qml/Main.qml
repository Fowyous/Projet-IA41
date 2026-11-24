pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

ApplicationWindow {
    id: fenetre

    required property ModelePartie partie
    required property ModelePreparation preparation
    required property ModeleAtelier atelier

    visible: true
    title: qsTr("Rasende Roboter")
    width: 1280
    height: 800
    minimumWidth: 800
    minimumHeight: 600
    color: Theme.fond

    // Palette du thème Calque pour tous les contrôles Qt (champs, boutons radio, compteurs) :
    // sans elle, ils prennent la palette du système, noire quand Windows est en mode sombre.
    palette.window: Theme.fond
    palette.windowText: Theme.encre
    palette.base: Theme.papier
    palette.alternateBase: Theme.fond
    palette.text: Theme.encre
    palette.placeholderText: Qt.rgba(0.07, 0.21, 0.36, 0.55)
    palette.button: Theme.papier
    palette.buttonText: Theme.encre
    palette.brightText: Theme.papier
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.encre
    palette.light: Theme.papier
    palette.midlight: Theme.fond
    palette.mid: Qt.rgba(0.07, 0.21, 0.36, 0.35)
    palette.dark: Theme.encre
    palette.shadow: Theme.encre
    palette.toolTipBase: Theme.papier
    palette.toolTipText: Theme.encre

    // Parcours de la décision 18 : Accueil → Préparation → Partie.
    StackView {
        id: pile
        anchors.fill: parent
        initialItem: accueil
    }

    Component {
        id: accueil
        EcranAccueil {
            partie: fenetre.partie
            onEntreJoueurs: {
                fenetre.preparation.preparerPour(false)
                pile.push(preparationEcran)
            }
            onOuvrirAtelier: pile.push(atelierEcran)
            onContreIA: {
                fenetre.preparation.preparerPour(true)
                pile.push(preparationEcran)
            }
            onQuitter: Qt.quit()
        }
    }

    Component {
        id: preparationEcran
        EcranPreparation {
            preparation: fenetre.preparation
            onRetour: pile.pop()
            onLancer: {
                fenetre.preparation.memoriser()
                fenetre.partie.nouvellePartie(fenetre.preparation.prenoms(), fenetre.preparation.touches(),
                                              fenetre.preparation.chrono, fenetre.preparation.ciblesPourGagner,
                                              fenetre.preparation.niveaux())
                pile.push(partieEcran)
            }
        }
    }

    Component {
        id: partieEcran
        EcranPartie {
            partie: fenetre.partie
            onQuitter: {
                fenetre.partie.quitterPartie()
                pile.pop(null)
            }
        }
    }

    Component {
        id: atelierEcran
        EcranAtelier {
            atelier: fenetre.atelier
            onRetour: {
                fenetre.atelier.arreter()
                pile.pop()
            }
        }
    }

    Component {
        id: finEcran
        EcranFinPartie {
            partie: fenetre.partie
            onAccueil: pile.pop(null)
            onRejouer: {
                pile.pop()
                fenetre.partie.nouvellePartie(fenetre.preparation.prenoms(), fenetre.preparation.touches(),
                                              fenetre.preparation.chrono, fenetre.preparation.ciblesPourGagner,
                                              fenetre.preparation.niveaux())
            }
        }
    }

    // Fin de partie : on passe au procès-verbal.
    Connections {
        target: fenetre.partie
        function onEtatChanged() {
            if (fenetre.partie.phase === "fin" && !(pile.currentItem instanceof EcranFinPartie))
                pile.push(finEcran)
        }
    }
}
