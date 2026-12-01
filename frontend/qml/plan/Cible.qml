pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes

// Symbole d'une cible (décisions 15 et 31) : cercle, triangle, carré, hexagone, ou vortex.
// auTrait : les cibles qui ne sont pas celle de la manche sont dessinées au trait, sans remplissage,
// sur un liseré d'encre (le jaune seul n'a pas assez de contraste sur le papier : WCAG 1.4.11).
// Le vortex est une spirale à 4 branches (R, V, B, J), seule pièce multicolore ; fixe pour l'instant.
Item {
    id: cible

    required property string forme
    required property color couleur
    property bool auTrait: false

    readonly property real r: Math.min(width, height) * 0.32
    readonly property real cx: width / 2
    readonly property real cy: height / 2
    readonly property color remplissage: auTrait ? "transparent" : couleur
    readonly property color contour: auTrait ? couleur : Theme.encreSurAccent
    readonly property real epaisseur: auTrait ? Math.max(1.5, Math.min(width, height) * 0.07) : 1
    readonly property bool arrondi: forme === "cercle" || forme === "carre"
    readonly property bool polygone: forme === "triangle" || forme === "hexagone"
    readonly property var sommets: {
        const cotes = forme === "triangle" ? 3 : 6
        const depart = forme === "triangle" ? -Math.PI / 2 : 0
        let points = []
        for (let k = 0; k <= cotes; ++k) {
            const a = depart + 2 * Math.PI * k / cotes
            points.push(Qt.point(cx + r * 1.1 * Math.cos(a), cy + r * 1.1 * Math.sin(a)))
        }
        return points
    }

    // Liseré d'encre sous le trait de couleur, pour les cibles au trait.
    Item {
        objectName: "lisere"
        visible: cible.auTrait && (cible.arrondi || cible.polygone)
        anchors.fill: parent
        Rectangle {
            visible: cible.arrondi
            anchors.centerIn: parent
            width: cible.r * 2 + 2
            height: width
            radius: cible.forme === "cercle" ? width / 2 : 0
            color: "transparent"
            border.color: Theme.encre
            border.width: cible.epaisseur + 2
        }
        Shape {
            visible: cible.polygone
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                fillColor: "transparent"
                strokeColor: Theme.encre
                strokeWidth: cible.epaisseur + 2
                joinStyle: ShapePath.MiterJoin
                PathPolyline { path: cible.sommets }
            }
        }
    }

    Rectangle {
        visible: cible.arrondi
        anchors.centerIn: parent
        width: cible.r * 2
        height: width
        radius: cible.forme === "cercle" ? width / 2 : 0
        color: cible.remplissage
        border.color: cible.contour
        border.width: cible.epaisseur
    }

    Shape {
        visible: cible.polygone
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            fillColor: cible.remplissage
            strokeColor: cible.contour
            strokeWidth: cible.epaisseur
            joinStyle: ShapePath.MiterJoin
            PathPolyline { path: cible.sommets }
        }
    }

    // Vortex : 4 branches de spirale, une par couleur de robot, avec un liseré d'encre.
    Item {
        objectName: cible.forme === "vortex" ? "spirale" : ""
        visible: cible.forme === "vortex"
        anchors.fill: parent
        opacity: cible.auTrait ? 0.6 : 1

        Repeater {
            model: ["R", "V", "B", "J"]
            delegate: Shape {
                id: branche
                required property string modelData
                required property int index
                anchors.fill: parent
                preferredRendererType: Shape.CurveRenderer
                readonly property var points: {
                    let l = []
                    for (let k = 0; k <= 16; ++k) {
                        const t = 0.12 + 0.88 * k / 16
                        const a = branche.index * Math.PI / 2 + t * 1.6 * Math.PI
                        l.push(Qt.point(cible.cx + cible.r * 1.15 * t * Math.cos(a), cible.cy + cible.r * 1.15 * t * Math.sin(a)))
                    }
                    return l
                }
                ShapePath {
                    strokeColor: Theme.encre
                    strokeWidth: Math.max(2, cible.r * 0.3) + 1.5
                    fillColor: "transparent"
                    capStyle: ShapePath.RoundCap
                    PathPolyline { path: branche.points }
                }
                ShapePath {
                    strokeColor: Theme.couleurRobot(branche.modelData)
                    strokeWidth: Math.max(2, cible.r * 0.3)
                    fillColor: "transparent"
                    capStyle: ShapePath.RoundCap
                    PathPolyline { path: branche.points }
                }
            }
        }
    }
}
