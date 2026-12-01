import QtQuick
import QtQuick.Layouts

// Une règle (décision 25) : titre, texte court, et souvent un petit plan qui la rejoue. Une règle nouvelle en 2013
// est mise en évidence : bord d'accent et mention « Nouveau en 2013 ».
Rectangle {
    id: carte

    property string titre
    property string texte
    property bool nouveau: false
    default property alias contenu: zone.data

    implicitHeight: colonne.implicitHeight + 24
    color: Theme.papier
    border.color: nouveau ? Theme.accent : Theme.encre
    border.width: nouveau ? 4 : 2

    ColumnLayout {
        id: colonne
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 12
        spacing: 6

        Text {
            visible: carte.nouveau
            text: qsTr("NOUVEAU EN 2013")
            color: Theme.encreSurAccent; font.family: Theme.lettrage; font.pixelSize: 12; font.letterSpacing: 1
            leftPadding: 6; rightPadding: 6; topPadding: 2; bottomPadding: 2
            Rectangle { anchors.fill: parent; z: -1; color: Theme.accent }
        }
        Text {
            text: carte.titre
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 17; font.letterSpacing: 1
            font.capitalization: Font.AllUppercase
        }
        Text {
            text: carte.texte
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Theme.encre; font.pixelSize: 14
        }
        Item {
            id: zone
            Layout.fillWidth: true
            // Le petit plan éventuel remplit cette zone (anchors.fill: parent).
            Layout.preferredHeight: children.length > 0 ? 170 : 0
            visible: children.length > 0
        }
    }
}
