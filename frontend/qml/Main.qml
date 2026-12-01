pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

ApplicationWindow {
    id: fenetre

    required property ModelePartie partie
    required property ModelePreparation preparation
    required property ModeleAtelier atelier
    required property ModeleParametres parametres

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
    palette.placeholderText: Theme.encreVoilee(Theme.voile)
    palette.button: Theme.papier
    palette.buttonText: Theme.encre
    palette.brightText: Theme.papier
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.encre
    palette.light: Theme.papier
    palette.midlight: Theme.fond
    palette.mid: Theme.encreVoilee(0.35)
    palette.dark: Theme.encre
    palette.shadow: Theme.encre
    palette.toolTipBase: Theme.papier
    palette.toolTipText: Theme.encre

    // Réglages de l'écran Paramètres (décision 41) : le thème et les animations sont ceux du modèle.
    Binding { target: Theme; property: "sombre"; value: fenetre.parametres.sombre }
    Binding { target: Theme; property: "moinsAnimations"; value: fenetre.parametres.moinsAnimations }

    // Parcours de la décision 18 : Accueil → Préparation → Partie.
    StackView {
        id: pile
        objectName: "pile"
        anchors.fill: parent
        initialItem: accueil
    }
    // Animations réduites : pas de glissement entre les écrans ; « Complètes » rend les transitions du style.
    Binding { target: pile; property: "pushEnter"; value: null; when: Theme.moinsAnimations }
    Binding { target: pile; property: "pushExit"; value: null; when: Theme.moinsAnimations }
    Binding { target: pile; property: "popEnter"; value: null; when: Theme.moinsAnimations }
    Binding { target: pile; property: "popExit"; value: null; when: Theme.moinsAnimations }
    Binding { target: pile; property: "replaceEnter"; value: null; when: Theme.moinsAnimations }
    Binding { target: pile; property: "replaceExit"; value: null; when: Theme.moinsAnimations }

    Component {
        id: accueil
        EcranAccueil {
            partie: fenetre.partie
            onEntreJoueurs: {
                fenetre.preparation.preparerPour(false)
                pile.push(preparationEcran)
            }
            onOuvrirAtelier: pile.push(atelierEcran)
            onOuvrirParametres: pile.push(parametresEcran)
            onOuvrirRegles: pile.push(reglesEcran)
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
                                              fenetre.preparation.niveaux(), fenetre.preparation.edition)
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
                fenetre.atelier.effacerRefus() // un refus ne survit pas au retour
                pile.pop()
            }
        }
    }

    Component {
        id: parametresEcran
        EcranParametres {
            parametres: fenetre.parametres
            onRetour: pile.pop()
        }
    }

    Component {
        id: reglesEcran
        EcranRegles { onRetour: pile.pop() }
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
                                              fenetre.preparation.niveaux(), fenetre.preparation.edition)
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
