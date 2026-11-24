import QtQuick
import QtQuick.Shapes

// Robot du squelette : disque plat cerclé d'encre, lettre au centre.
// Les dessins SVG des robots viendront dans une tranche suivante (décision 14).
Item {
    id: robot

    required property string lettre
    required property int colonne
    required property int ligne
    required property real tailleCase
    property bool selectionne: false
    signal choisi(string lettre)

    // Robot sélectionné : cadre en pointillés autour de sa case (décision 16).
    Shape {
        visible: robot.selectionne
        anchors.fill: parent
        ShapePath {
            strokeColor: Theme.encre
            strokeWidth: Math.max(1.5, robot.tailleCase * 0.05)
            strokeStyle: ShapePath.DashLine
            dashPattern: [3, 2]
            fillColor: "transparent"
            startX: 2; startY: 2
            PathLine { x: robot.width - 2; y: 2 }
            PathLine { x: robot.width - 2; y: robot.height - 2 }
            PathLine { x: 2; y: robot.height - 2 }
            PathLine { x: 2; y: 2 }
        }
    }

    objectName: "robot" + lettre
    x: colonne * tailleCase
    y: ligne * tailleCase
    width: tailleCase
    height: tailleCase

    Behavior on x { NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }
    Behavior on y { NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }

    Rectangle {
        anchors.centerIn: parent
        width: robot.tailleCase * 0.72
        height: width
        radius: width / 2
        color: Theme.couleurRobot(robot.lettre)
        border.color: Theme.encre
        border.width: Math.max(1.5, robot.tailleCase * 0.05)

        Text {
            anchors.centerIn: parent
            text: robot.lettre
            color: Theme.couleurLettre(robot.lettre)
            font.family: Theme.lettrage
            font.bold: true
            font.pixelSize: robot.tailleCase * 0.4
        }
    }

    TapHandler { onTapped: robot.choisi(robot.lettre) }
}
