import QtQuick
import QtQuick.Controls.Basic

// Bouton du plan d'ingénieur : principal = aplat d'encre, secondaire = contour d'encre.
// Focus clavier visible : contour d'accent de 3 px, à 4 px du bouton (décision 11, DESIGN de l'ancien projet).
Button {
    id: bouton

    property bool principal: false

    focusPolicy: Qt.TabFocus
    Keys.onReturnPressed: clicked()
    Keys.onEnterPressed: clicked()
    implicitHeight: 44
    font.family: Theme.lettrage
    font.pixelSize: 16
    font.capitalization: Font.AllUppercase
    font.letterSpacing: 1

    contentItem: Text {
        text: bouton.text
        font: bouton.font
        color: bouton.principal ? Theme.papier : Theme.encre
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Item {
        implicitWidth: 160
        Rectangle {
            anchors.fill: parent
            color: bouton.principal ? Theme.encre : (bouton.hovered ? Qt.rgba(0.07, 0.21, 0.36, 0.08) : "transparent")
            border.color: Theme.encre
            border.width: 2
            opacity: bouton.enabled ? 1 : 0.35
        }
        Rectangle {
            visible: bouton.visualFocus
            anchors.fill: parent
            anchors.margins: -4
            color: "transparent"
            border.color: Theme.accent
            border.width: 3
        }
    }
}
