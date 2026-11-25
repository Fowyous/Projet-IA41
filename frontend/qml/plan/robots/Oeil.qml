pragma ComponentBehavior: Bound
import QtQuick

// L'œil capteur, le même pour tous les robots (décision 14) : un disque au papier cerclé d'encre, avec une
// pupille d'encre tournée vers l'extérieur. Robot.qml le place sur le bord, du côté du sens (décision 39).
Item {
    id: oeil

    required property string sens            // "N", "E", "S", "O"
    required property real tailleCase

    objectName: "oeil"
    width: 0.22 * tailleCase
    height: width

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: Theme.papier
        border.color: Theme.encre
        border.width: Math.max(1.5, oeil.tailleCase * 0.04)
    }
    Rectangle {
        readonly property point decalage: ({N: Qt.point(0, -1), E: Qt.point(1, 0), S: Qt.point(0, 1), O: Qt.point(-1, 0)})[oeil.sens]
                                          ?? Qt.point(0, -1)
        width: oeil.width * 0.42
        height: width
        radius: width / 2
        x: (oeil.width - width) / 2 + decalage.x * oeil.width * 0.16
        y: (oeil.height - height) / 2 + decalage.y * oeil.height * 0.16
        color: Theme.encre
    }
}
