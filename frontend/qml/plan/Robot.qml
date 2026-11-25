pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import "robots"

// Un robot sur le plateau (décisions 13, 14, 39) : sa silhouette d'engin d'exploration vue de dessus,
// toujours dans le même sens, sa lettre droite, et l'œil capteur du côté de son dernier déplacement.
Item {
    id: robot

    required property string lettre
    required property int colonne
    required property int ligne
    required property real tailleCase
    required property string sens                 // dernier déplacement : "N", "E", "S", "O" (rôle du modèle)
    property bool selectionne: false
    property bool deplacable: false               // Atelier : glisser-déposer (décision 37)
    property point decalage: Qt.point(0, 0)       // pendant le glisser
    signal choisi(string lettre)
    signal depose(int colonne, int ligne)         // au lâcher : la case sous le centre du robot

    // Robot sélectionné : cadre en pointillés autour de sa case (décision 16).
    Shape {
        objectName: "cadre"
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

    // La silhouette propre à chaque robot.
    Component { id: radar; Radar { tailleCase: robot.tailleCase; teinte: Theme.couleurRobot("R") } }
    Component { id: verin; Verin { tailleCase: robot.tailleCase; teinte: Theme.couleurRobot("V") } }
    Component { id: boussole; Boussole { tailleCase: robot.tailleCase; teinte: Theme.couleurRobot("B") } }
    Component { id: jauge; Jauge { tailleCase: robot.tailleCase; teinte: Theme.couleurRobot("J") } }
    Component { id: nadir; Nadir { tailleCase: robot.tailleCase; teinte: Theme.couleurRobot("N") } }
    Loader {
        id: silhouette
        sourceComponent: ({R: radar, V: verin, B: boussole, J: jauge, N: nadir})[robot.lettre] ?? null
    }

    // La lettre, imprimée sur le corps, toujours droite.
    Text {
        objectName: "lettreRobot"
        // Centre du corps de chaque silhouette, en fraction de la case.
        readonly property var fraction: ({R: [0.47, 0.58], V: [0.5, 0.5], B: [0.5, 0.53], J: [0.5, 0.62], N: [0.5, 0.5]})[robot.lettre]
                                        ?? [0.5, 0.5]
        readonly property point centre: Qt.point(fraction[0] * robot.width, fraction[1] * robot.height)
        x: centre.x - width / 2
        y: centre.y - height / 2
        text: robot.lettre
        color: Theme.couleurLettre(robot.lettre)
        font.family: Theme.lettrage
        font.bold: true
        font.pixelSize: Math.ceil(robot.tailleCase * 0.38)
    }

    // L'œil capteur, au milieu du bord du côté du dernier déplacement.
    Oeil {
        sens: robot.sens
        tailleCase: robot.tailleCase
        readonly property real marge: 0.08 * robot.tailleCase
        x: robot.sens === "E" ? robot.width - width - marge
         : robot.sens === "O" ? marge : (robot.width - width) / 2
        y: robot.sens === "S" ? robot.height - height - marge
         : (robot.sens === "E" || robot.sens === "O") ? (robot.height - height) / 2 : marge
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
