pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

ApplicationWindow {
    id: fenetre

    required property ModelePartie partie
    required property ModelePreparation preparation

    visible: true
    title: qsTr("Rasende Roboter")
    width: 1280
    height: 800
    minimumWidth: 800
    minimumHeight: 600
    color: Theme.fond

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
            onEntreJoueurs: pile.push(preparationEcran)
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
                                              fenetre.preparation.chrono, fenetre.preparation.ciblesPourGagner)
                pile.push(partieEcran)
            }
        }
    }

    Component {
        id: partieEcran
        EcranPartie {
            partie: fenetre.partie
            onQuitter: pile.pop(null)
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
                                              fenetre.preparation.chrono, fenetre.preparation.ciblesPourGagner)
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
