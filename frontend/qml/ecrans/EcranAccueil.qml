import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Accueil, version simple (décision 25) : titre et menu à gauche, le plan en décor à droite.
Item {
    id: accueil

    required property ModelePartie partie
    signal entreJoueurs()
    signal contreIA()
    signal ouvrirAtelier()
    signal ouvrirParametres()
    signal ouvrirRegles()
    signal quitter()

    StackView.onActivated: premier.forceActiveFocus(Qt.TabFocusReason)

    RowLayout {
        anchors.fill: parent
        anchors.margins: Math.min(accueil.width, accueil.height) * 0.06
        spacing: 48

        ColumnLayout {
            Layout.fillWidth: false   // un layout imbriqué s'étire par défaut
            Layout.preferredWidth: 360
            Layout.alignment: Qt.AlignVCenter
            spacing: 12

            Text {
                text: qsTr("RASENDE")
                color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 64; font.letterSpacing: 4
            }
            Text {
                text: qsTr("ROBOTER")
                color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 64; font.letterSpacing: 4
                Layout.bottomMargin: 24
            }
            Bouton {
                id: premier
                text: qsTr("Entre joueurs")
                principal: true
                Layout.fillWidth: true
                onClicked: accueil.entreJoueurs()
            }
            Bouton { text: qsTr("Contre l'IA"); Layout.fillWidth: true; onClicked: accueil.contreIA() }
            Bouton { text: qsTr("Défis · bientôt"); enabled: false; Layout.fillWidth: true }
            Bouton { text: qsTr("Atelier"); Layout.fillWidth: true; onClicked: accueil.ouvrirAtelier() }
            Bouton { objectName: "boutonRegles"; text: qsTr("L'équipe et les règles"); Layout.fillWidth: true; onClicked: accueil.ouvrirRegles() }
            Bouton { text: qsTr("Paramètres"); Layout.fillWidth: true; onClicked: accueil.ouvrirParametres() }
            Bouton { text: qsTr("Quitter"); Layout.fillWidth: true; onClicked: accueil.quitter() }
        }

        Planche {
            id: decor
            Layout.fillWidth: true
            Layout.fillHeight: true
            Murs { valeurs: accueil.partie.murs; tailleCase: decor.tailleCase }
        }
    }
}
