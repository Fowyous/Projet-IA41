pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Fin de partie (décision 25) : le classement présenté comme un procès-verbal de résultats.
Item {
    id: ecran

    required property ModelePartie partie
    signal rejouer()
    signal accueil()

    StackView.onActivated: boutonRejouer.forceActiveFocus(Qt.TabFocusReason)

    readonly property var classement: partie.classement()

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(640, ecran.width - 64)
        height: contenu.implicitHeight + 64
        color: Theme.papier
        border.color: Theme.encre
        border.width: 2

        ColumnLayout {
            id: contenu
            anchors.fill: parent
            anchors.margins: 32
            spacing: 14

            Text {
                text: qsTr("PROCÈS-VERBAL DE LA PARTIE")
                color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 26; font.letterSpacing: 2
            }
            Rectangle { Layout.fillWidth: true; implicitHeight: 2; color: Theme.encre }

            Repeater {
                model: ecran.classement
                delegate: RowLayout {
                    id: ligne
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 16
                    Rectangle {
                        implicitWidth: 40; implicitHeight: 40
                        color: ligne.modelData.rang === 1 ? Theme.accent : "transparent"
                        border.color: Theme.encre; border.width: 2
                        Text {
                            anchors.centerIn: parent
                            text: ligne.modelData.rang
                            color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 20
                        }
                    }
                    Text {
                        text: ligne.modelData.prenom
                        color: Theme.encre; font.pixelSize: 20
                        Layout.fillWidth: true
                    }
                    Text {
                        text: ligne.modelData.cibles > 1 ? qsTr("%1 cibles").arg(ligne.modelData.cibles)
                                                       : qsTr("%1 cible").arg(ligne.modelData.cibles)
                        color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 20
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 12
                Bouton { text: qsTr("Accueil"); onClicked: ecran.accueil() }
                Item { Layout.fillWidth: true }
                Bouton {
                    id: boutonRejouer
                    text: qsTr("Rejouer")
                    principal: true
                    onClicked: ecran.rejouer()
                }
            }
        }
    }
}
