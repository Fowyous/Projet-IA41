import QtQuick
import QtQuick.Layouts

// Ligne d'un joueur (décision 19) : touche dessinée comme une touche de clavier, prénom,
// cibles gagnées, annonce en grand (ou la saisie en cours), rang d'annonce ; aplat d'accent pour le démonstrateur.
Rectangle {
    id: ligne

    required property int index
    required property string prenom
    required property string touche
    required property int cibles
    required property int annonce
    required property int rang
    required property string saisie
    required property bool demontre
    required property bool estIA
    property var etatIA: ({})                 // {cherche, explorees, sansSolution} (ModeleIA.etats)

    readonly property string texteIA: !estIA ? ""
        : etatIA.cherche ? qsTr("réfléchit… · %1 positions").arg(Number(etatIA.explorees).toLocaleString(Qt.locale("fr_FR"), 'f', 0))
        : etatIA.sansSolution ? qsTr("pas de solution trouvée")
        : etatIA.horsTemps ? qsTr("pas de solution trouvée à temps") : ""
    signal choisi(int joueur)

    implicitHeight: 48
    color: demontre ? Theme.accent : "transparent"

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        spacing: 10

        Rectangle {
            implicitWidth: 34; implicitHeight: 34; radius: 4
            color: Theme.papier; border.color: Theme.encre; border.width: 2
            Text {
                anchors.centerIn: parent
                text: ligne.estIA ? "⚙\uFE0E" : ligne.touche
                color: Theme.encre; font.family: ligne.estIA ? "Segoe UI Symbol" : Theme.lettrage; font.pixelSize: 16
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0
            Text {
                text: ligne.prenom
                color: Theme.encre; font.pixelSize: 17
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            Text {
                objectName: "etatIA" + ligne.index
                visible: ligne.texteIA !== ""
                text: ligne.texteIA
                color: Theme.encre; font.pixelSize: 12; opacity: 0.75
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }
        Text {
            // Cibles gagnées : un carré plein par cible.
            text: "■".repeat(ligne.cibles)
            visible: ligne.cibles > 0
            color: Theme.encre; font.pixelSize: 12
        }
        Text {
            text: ligne.saisie !== "" ? ligne.saisie + "_" : (ligne.annonce > 0 ? ligne.annonce : "")
            color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 30
            Layout.preferredWidth: 56
            horizontalAlignment: Text.AlignRight
        }
        Text {
            text: ligne.rang > 0 ? String.fromCharCode(0x2460 + ligne.rang - 1) : ""   // ①, ②, …
            color: Theme.encre; font.pixelSize: 20
            Layout.preferredWidth: 24
        }
    }

    TapHandler { onTapped: ligne.choisi(ligne.index) }
}
