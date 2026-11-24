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
    property bool deplacable: false               // Atelier : glisser-déposer (décision 37)
    property point decalage: Qt.point(0, 0)       // pendant le glisser
    signal choisi(string lettre)
    signal depose(int colonne, int ligne)         // au lâcher : la case sous le centre du robot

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

    property bool deposeEnCours: false
    Behavior on x { enabled: !robot.deposeEnCours; NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }
    Behavior on y { enabled: !robot.deposeEnCours; NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }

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

    // Prise exclusive : le clic sur un robot ne descend pas jusqu'à la case en dessous (Atelier).
    TapHandler { gesturePolicy: TapHandler.WithinBounds; onTapped: robot.choisi(robot.lettre) }

    transform: Translate { x: robot.decalage.x; y: robot.decalage.y }
    z: glisser.active ? 1 : 0
    DragHandler {
        id: glisser
        enabled: robot.deplacable
        target: null
        onActiveTranslationChanged: if (active) robot.decalage = Qt.point(activeTranslation.x, activeTranslation.y)
        onActiveChanged: {
            if (active)
                return
            const c = Math.floor((robot.x + robot.decalage.x + robot.width / 2) / robot.tailleCase)
            const l = Math.floor((robot.y + robot.decalage.y + robot.height / 2) / robot.tailleCase)
            // Sans animation : le robot reste où on l'a lâché (ou revient d'un coup si la logique refuse).
            robot.deposeEnCours = true
            robot.depose(c, l)
            robot.decalage = Qt.point(0, 0)
            robot.deposeEnCours = false
        }
    }
}
