pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Préparation de la partie (décision 22), sans le schéma du clavier ni le test des buzzers (« importants »).
Item {
    id: ecran
    objectName: "ecranPreparation"

    required property ModelePreparation preparation
    property Item premierPrenom                 // pour lui donner le focus à l'ouverture
    signal lancer()
    signal retour()

    StackView.onActivated: if (premierPrenom) premierPrenom.forceActiveFocus(Qt.TabFocusReason)

    component Titre: Text {
        color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 18; font.letterSpacing: 1
    }
    component Zone: Rectangle {
        color: Theme.papier; border.color: Theme.encre; border.width: 2
    }
    component Choix: RadioButton {
        id: choix
        Layout.fillWidth: true
        // Libellé qui passe à la ligne plutôt que de déborder.
        contentItem: Text {
            leftPadding: choix.indicator.width + choix.spacing
            text: choix.text
            color: Theme.encre; font.pixelSize: 14
            wrapMode: Text.WordWrap
            verticalAlignment: Text.AlignVCenter
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Math.min(ecran.width, ecran.height) * 0.04
        spacing: 12

        Text {
            text: qsTr("PRÉPARATION DE LA PARTIE")
            color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 26; font.letterSpacing: 2
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: false   // un layout imbriqué s'étire par défaut
                Layout.preferredWidth: Math.min(380, ecran.width * 0.38)
                Layout.fillHeight: true
                spacing: 12

                Zone {
                    Layout.fillWidth: true
                    implicitHeight: edition.implicitHeight + 24
                    ColumnLayout {
                        id: edition
                        anchors.fill: parent; anchors.margins: 12
                        Titre { text: qsTr("1 · ÉDITION") }
                        RowLayout {
                            spacing: 8
                            Rectangle {
                                implicitWidth: 104; implicitHeight: 56
                                color: Theme.papier; border.color: Theme.accent; border.width: 3
                                Column {
                                    anchors.centerIn: parent
                                    Text { text: "1999"; color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 20 }
                                    Text { text: qsTr("4 robots"); color: Theme.encre; font.pixelSize: 12 }
                                }
                            }
                            Rectangle {
                                implicitWidth: 104; implicitHeight: 56; opacity: 0.4
                                enabled: false // 2013 pas encore jouable (décision 38) : option inactive, grisée
                                color: Theme.papier; border.color: Theme.encre; border.width: 1
                                Column {
                                    anchors.centerIn: parent
                                    Text { text: "2013"; color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 20 }
                                    Text { text: qsTr("bientôt"); color: Theme.encre; font.pixelSize: 12 }
                                }
                            }
                        }
                    }
                }

                Zone {
                    Layout.fillWidth: true
                    implicitHeight: chrono.implicitHeight + 24
                    ColumnLayout {
                        id: chrono
                        anchors.fill: parent; anchors.margins: 12
                        spacing: 2
                        Titre { text: qsTr("3 · CHRONO") }
                        Choix {
                            text: qsTr("Classique : sablier de 60 s")
                            checked: ecran.preparation.chrono === "classique"
                            onToggled: ecran.preparation.chrono = "classique"
                        }
                        Choix {
                            text: qsTr("Rapide : réflexion 3 min, sablier 30 s, démonstration 60 s")
                            checked: ecran.preparation.chrono === "rapide"
                            onToggled: ecran.preparation.chrono = "rapide"
                        }
                    }
                }

                Zone {
                    Layout.fillWidth: true
                    implicitHeight: cibles.implicitHeight + 24
                    ColumnLayout {
                        id: cibles
                        anchors.fill: parent; anchors.margins: 12
                        Titre { text: qsTr("4 · CIBLES POUR GAGNER") }
                        RowLayout {
                            Layout.fillWidth: true
                            SpinBox {
                                from: 0; to: 17
                                value: ecran.preparation.ciblesPourGagner
                                onValueModified: ecran.preparation.ciblesPourGagner = value
                            }
                            Text {
                                Layout.fillWidth: true
                                text: ecran.preparation.ciblesPourGagner === 0 ? qsTr("jusqu'à épuisement des cibles")
                                                                              : qsTr("cibles gagnées pour finir")
                                color: Theme.encre; font.pixelSize: 13
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                }
                Item { Layout.fillHeight: true }
            }

            Zone {
                Layout.fillWidth: true
                Layout.fillHeight: true
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 12
                    spacing: 8
                    Titre { text: qsTr("2 · ÉQUIPAGE") }

                    Flickable {
                        id: defilement
                        objectName: "defilement"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        contentHeight: lignes.implicitHeight
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollIndicator.vertical: ScrollIndicator {}

                        ColumnLayout {
                            id: lignes
                            width: defilement.width
                            spacing: 6

                            Repeater {
                                model: ecran.preparation
                                delegate: ColumnLayout {
                                    id: ligne
                                    required property int index
                                    required property string prenom
                                    required property string touche
                                    required property string erreur
                                    required property bool estIA
                                    required property string niveau
                                    Layout.fillWidth: true
                                    spacing: 2

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 8
                                        // La touche se choisit en appuyant dessus.
                                        Rectangle {   // une IA n'a pas de touche
                                            visible: ligne.estIA
                                            implicitWidth: 40; implicitHeight: 38
                                            color: Theme.papier; border.color: Theme.encre; border.width: 2; radius: 4
                                            Text {
                                                anchors.centerIn: parent
                                                text: "⚙\uFE0E"
                                                color: Theme.encre; font.family: "Segoe UI Symbol"; font.pixelSize: 18
                                            }
                                        }
                                        RowLayout {   // niveau de l'IA (décision 22)
                                            visible: ligne.estIA
                                            Layout.fillWidth: true
                                            Text {
                                                text: qsTr("IA")
                                                color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 16
                                            }
                                            Choix {
                                                text: qsTr("Facile")
                                                checked: ligne.niveau === "facile"
                                                onClicked: ecran.preparation.setNiveau(ligne.index, "facile")
                                            }
                                            Choix {
                                                text: qsTr("Moyen")
                                                checked: ligne.niveau === "moyen"
                                                onClicked: ecran.preparation.setNiveau(ligne.index, "moyen")
                                            }
                                            Choix {
                                                text: qsTr("Difficile")
                                                checked: ligne.niveau === "difficile"
                                                onClicked: ecran.preparation.setNiveau(ligne.index, "difficile")
                                            }
                                        }
                                        Rectangle {
                                            id: capture
                                            visible: !ligne.estIA
                                            objectName: "touche" + ligne.index
                                            implicitWidth: 40; implicitHeight: 38
                                            color: activeFocus ? Theme.accent : Theme.papier
                                            border.color: Theme.encre; border.width: 2; radius: 4
                                            activeFocusOnTab: true
                                            Accessible.name: qsTr("Touche de %1").arg(ligne.prenom)
                                            Text {
                                                anchors.centerIn: parent
                                                text: ligne.touche === "" ? "?" : ligne.touche
                                                color: capture.activeFocus ? Theme.encreSurAccent : Theme.encre; font.family: Theme.lettrage; font.pixelSize: 18
                                            }
                                            TapHandler { onTapped: capture.forceActiveFocus() }
                                            Keys.onPressed: (event) => {
                                                if (event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab)
                                                    return
                                                ecran.preparation.attribuerTouche(ligne.index, event.key, event.text)
                                                event.accepted = true
                                            }
                                        }
                                        TextField {
                                            id: champPrenom
                                            objectName: "prenom" + ligne.index
                                            visible: !ligne.estIA
                                            Layout.fillWidth: true
                                            placeholderText: qsTr("Prénom")
                                            text: ligne.prenom
                                            onTextEdited: ecran.preparation.setPrenom(ligne.index, text)
                                            Component.onCompleted: if (ligne.index === 0) ecran.premierPrenom = champPrenom
                                        }
                                        Bouton {
                                            text: "✕"
                                            implicitWidth: 40
                                            Accessible.name: qsTr("Retirer ce joueur")
                                            onClicked: ecran.preparation.retirerJoueur(ligne.index)
                                        }
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        visible: capture.activeFocus || ligne.erreur !== ""
                                        text: ligne.erreur !== "" ? ligne.erreur : qsTr("Appuyez sur votre touche")
                                        color: ligne.erreur !== "" ? Theme.erreur : Theme.encre
                                        font.pixelSize: 13
                                        wrapMode: Text.WordWrap
                                    }
                                }
                            }
                        }
                    }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 8
                        Bouton {
                            text: qsTr("+ Ajouter un joueur")
                            enabled: ecran.preparation.peutAjouter
                            onClicked: ecran.preparation.ajouterJoueur()
                        }
                        Bouton {
                            text: qsTr("+ Ajouter une IA")
                            enabled: ecran.preparation.peutAjouter
                            onClicked: ecran.preparation.ajouterIA()
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Bouton { text: qsTr("Retour"); onClicked: ecran.retour() }
            Text {
                Layout.fillWidth: true
                text: ecran.preparation.raisonInvalide
                color: Theme.encre; font.pixelSize: 13
                horizontalAlignment: Text.AlignRight
                elide: Text.ElideRight
            }
            Bouton {
                text: qsTr("Lancer la partie")
                principal: true
                enabled: ecran.preparation.valide
                onClicked: ecran.lancer()
            }
        }
    }
}
