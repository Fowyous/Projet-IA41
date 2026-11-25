pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes

// L'œil capteur, le même pour tous les robots (décision 14) : une petite lentille en amande au papier,
// cerclée d'encre, avec sa pupille tournée vers l'extérieur ; couchée en travers du sens regardé.
// Robot.qml la pose au milieu du bord du corps, du côté du sens (décision 39).
Item {
    id: oeil

    required property string sens            // "N", "E", "S", "O"
    required property real tailleCase

    readonly property bool couchee: sens === "N" || sens === "S"   // amande horizontale vers le haut ou le bas
    // Une taille minimale en pixels, pour rester lisible dans une case de 24 px (800 × 600).
    readonly property real longueur: Math.max(0.20 * tailleCase, 7)
    readonly property real epaisseur: Math.max(0.12 * tailleCase, 4.5)

    objectName: "oeil"
    width: couchee ? longueur : epaisseur
    height: couchee ? epaisseur : longueur

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            fillColor: Theme.papier
            strokeColor: Theme.encre
            strokeWidth: Math.max(1.2, oeil.tailleCase * 0.035)
            // Deux arcs d'un coin à l'autre de l'amande.
            startX: oeil.couchee ? 0 : oeil.width / 2
            startY: oeil.couchee ? oeil.height / 2 : 0
            PathQuad {
                x: oeil.couchee ? oeil.width : oeil.width / 2
                y: oeil.couchee ? oeil.height / 2 : oeil.height
                controlX: oeil.couchee ? oeil.width / 2 : -oeil.width * 0.5
                controlY: oeil.couchee ? -oeil.height * 0.5 : oeil.height / 2
            }
            PathQuad {
                x: oeil.couchee ? 0 : oeil.width / 2
                y: oeil.couchee ? oeil.height / 2 : 0
                controlX: oeil.couchee ? oeil.width / 2 : oeil.width * 1.5
                controlY: oeil.couchee ? oeil.height * 1.5 : oeil.height / 2
            }
        }
    }
    Rectangle {
        readonly property point decalage: ({N: Qt.point(0, -1), E: Qt.point(1, 0), S: Qt.point(0, 1), O: Qt.point(-1, 0)})[oeil.sens]
                                          ?? Qt.point(0, -1)
        width: oeil.tailleCase * 0.06
        height: width
        radius: width / 2
        x: (oeil.width - width) / 2 + decalage.x * oeil.width * 0.12
        y: (oeil.height - height) / 2 + decalage.y * oeil.height * 0.12
        color: Theme.encre
    }
}
