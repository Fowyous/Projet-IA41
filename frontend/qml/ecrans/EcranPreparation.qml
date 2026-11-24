pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Préparation de la partie (décision 22), sans le schéma du clavier ni le test des buzzers (« importants »).
Item {
    id: ecran

    required property ModelePreparation preparation
    signal lancer()
    signal retour()

    component Titre: Text {
        color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 18; font.letterSpacing: 1
    }
    component Zone: Rectangle {
        color: Theme.papier; border.color: Theme.encre; border.width: 2
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Math.min(ecran.width, ecran.height) * 0.04
        spacing: 16

        Text {
            text: qsTr("PRÉPARATION DE LA PARTIE")
            color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 28; font.letterSpacing: 2
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16

            ColumnLayout {
                Layout.preferredWidth: ecran.width * 0.35
                Layout.fillHeight: true
                spacing: 16

                Zone {
                    Layout.fillWidth: true
                    implicitHeight: edition.implicitHeight + 32
                    ColumnLayout {
                        id: edition
                        anchors.fill: parent; anchors.margins: 16
                        Titre { text: qsTr("1 · ÉDITION") }
                        RowLayout {
                            spacing: 12
                            Rectangle {
                                implicitWidth: 120; implicitHeight: 72
                                color: Theme.papier; border.color: Theme.accent; border.width: 3
                                Column {
                                    anchors.centerIn: parent
                                    Text { text: "1999"; color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 22 }
                                    Text { text: qsTr("4 robots"); color: Theme.encre; font.pixelSize: 13 }
                                }
                            }
                            Rectangle {
                                implicitWidth: 120; implicitHeight: 72; opacity: 0.4
                                color: Theme.papier; border.color: Theme.encre; border.width: 1
                                Column {
                                    anchors.centerIn: parent
                                    Text { text: "2013"; color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 22 }
                                    Text { text: qsTr("5 robots · bientôt"); color: Theme.encre; font.pixelSize: 13 }
                                }
                            }
                        }
                    }
                }

                Zone {
                    Layout.fillWidth: true
                    implicitHeight: chrono.implicitHeight + 32
                    ColumnLayout {
                        id: chrono
                        anchors.fill: parent; anchors.margins: 16
                        Titre { text: qsTr("3 · CHRONO") }
                        RadioButton {
                            text: qsTr("Classique : sablier de 60 s")
                            checked: ecran.preparation.chrono === "classique"
                            onToggled: ecran.preparation.chrono = "classique"
                        }
                        RadioButton {
                            text: qsTr("Rapide : réflexion 3 min, sablier 30 s, démonstration 60 s")
                            checked: ecran.preparation.chrono === "rapide"
                            onToggled: ecran.preparation.chrono = "rapide"
                        }
                    }
                }

                Zone {
                    Layout.fillWidth: true
                    implicitHeight: cibles.implicitHeight + 32
                    ColumnLayout {
                        id: cibles
                        anchors.fill: parent; anchors.margins: 16
                        Titre { text: qsTr("4 · CIBLES POUR GAGNER") }
                        RowLayout {
                            SpinBox {
                                from: 0; to: 17
                                value: ecran.preparation.ciblesPourGagner
                                onValueModified: ecran.preparation.ciblesPourGagner = value
                            }
                            Text {
                                text: ecran.preparation.ciblesPourGagner === 0 ? qsTr("jusqu'à épuisement des cibles")
                                                                              : qsTr("cibles gagnées pour finir")
                                color: Theme.encre; font.pixelSize: 14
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
                    anchors.fill: parent; anchors.margins: 16
                    spacing: 10
                    Titre { text: qsTr("2 · ÉQUIPAGE") }

                    Repeater {
                        model: ecran.preparation
                        delegate: ColumnLayout {
                            id: ligne
                            required property int index
                            required property string prenom
                            required property string touche
                            required property string erreur
                            Layout.fillWidth: true
                            spacing: 2

                            RowLayout {
                                spacing: 10
                                // La touche se choisit en appuyant dessus.
                                Rectangle {
                                    id: capture
                                    objectName: "touche" + ligne.index
                                    implicitWidth: 44; implicitHeight: 40
                                    color: activeFocus ? Theme.accent : Theme.papier
                                    border.color: Theme.encre; border.width: 2; radius: 4
                                    activeFocusOnTab: true
                                    Text {
                                        anchors.centerIn: parent
                                        text: ligne.touche === "" ? "?" : ligne.touche
                                        color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 18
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
                                    Layout.fillWidth: true
                                    placeholderText: qsTr("Prénom")
                                    text: ligne.prenom
                                    onTextEdited: ecran.preparation.setPrenom(ligne.index, text)
                                }
                                Bouton {
                                    text: "✕"
                                    implicitWidth: 44
                                    Accessible.name: qsTr("Retirer ce joueur")
                                    onClicked: ecran.preparation.retirerJoueur(ligne.index)
                                }
                            }
                            Text {
                                visible: capture.activeFocus || ligne.erreur !== ""
                                text: ligne.erreur !== "" ? ligne.erreur : qsTr("Appuyez sur votre touche")
                                color: ligne.erreur !== "" ? "#B3261E" : Theme.encre
                                font.pixelSize: 13
                            }
                        }
                    }
                    Bouton {
                        text: qsTr("+ Ajouter un joueur")
                        enabled: ecran.preparation.rowCount() < 8
                        onClicked: ecran.preparation.ajouterJoueur()
                    }
                    Item { Layout.fillHeight: true }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Bouton { text: qsTr("Retour"); onClicked: ecran.retour() }
            Item { Layout.fillWidth: true }
            Text {
                text: ecran.preparation.raisonInvalide
                color: Theme.encre; font.pixelSize: 14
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
