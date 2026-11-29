import QtQuick
import QtQuick.Layouts

// Une carte de réglage (style plan d'ingénieur) : titre, courte description, puis les contrôles.
// Tout reste à l'intérieur de la carte : les textes passent à la ligne plutôt que de déborder,
// et la carte prend la hauteur de son contenu.
Rectangle {
    id: carte

    property string titre
    property string description
    default property alias contenu: zone.data

    implicitHeight: colonne.implicitHeight + 32
    color: Theme.papier
    border.color: Theme.encre
    border.width: 2

    ColumnLayout {
        id: colonne
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 8

        Text {
            text: carte.titre
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 18; font.letterSpacing: 1
            font.capitalization: Font.AllUppercase
        }
        Text {
            visible: carte.description !== ""
            text: carte.description
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Theme.encre; opacity: 0.8; font.pixelSize: 14
        }
        ColumnLayout {
            id: zone
            Layout.fillWidth: true
            spacing: 8
        }
    }
}
