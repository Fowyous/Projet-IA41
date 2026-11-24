pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes

// Solution tracée en cotes numérotées (décision 16) : un trait par coup, dans la couleur du robot,
// doublé d'un liseré d'encre, flèche à l'arrivée ; les numéros sont dessinés après tous les traits.
// « L'IA trace son plan » (décision 17.1) : quand le tracé devient actif, les cotes apparaissent une à une.
Item {
    id: trace

    required property var solution
    required property real tailleCase

    readonly property real trait: Math.max(2, tailleCase * 0.08)
    property bool actif: true
    property int dessines: 0                    // nombre de cotes déjà tracées

    onActifChanged: dessines = 0
    Timer {
        interval: 300
        repeat: true
        running: trace.actif && trace.dessines < trace.solution.length
        onTriggered: trace.dessines++
    }

    function centre(c) {
        return Qt.point((c.colonne + 0.5) * tailleCase, (c.ligne + 0.5) * tailleCase)
    }

    Repeater {
        model: trace.solution
        delegate: Shape {
            id: cote
            required property var modelData
            readonly property point a: trace.centre(modelData.depart)
            readonly property point b: trace.centre(modelData.arrivee)
            readonly property real angle: Math.atan2(b.y - a.y, b.x - a.x)
            readonly property real fleche: trace.tailleCase * 0.28
            readonly property color teinte: Theme.couleurRobot(modelData.lettre)

            anchors.fill: parent
            visible: modelData.numero <= trace.dessines
            preferredRendererType: Shape.CurveRenderer

            // Liseré d'encre sous le trait de couleur.
            ShapePath {
                strokeColor: Theme.encre
                strokeWidth: trace.trait + 2
                fillColor: "transparent"
                capStyle: ShapePath.FlatCap
                startX: cote.a.x; startY: cote.a.y
                PathLine { x: cote.b.x; y: cote.b.y }
            }
            ShapePath {
                strokeColor: cote.teinte
                strokeWidth: trace.trait
                fillColor: "transparent"
                capStyle: ShapePath.FlatCap
                startX: cote.a.x; startY: cote.a.y
                PathLine { x: cote.b.x; y: cote.b.y }
            }
            // Flèche à l'arrivée.
            ShapePath {
                strokeColor: Theme.encre
                strokeWidth: 1
                fillColor: cote.teinte
                startX: cote.b.x; startY: cote.b.y
                PathLine {
                    x: cote.b.x - cote.fleche * Math.cos(cote.angle - 0.45)
                    y: cote.b.y - cote.fleche * Math.sin(cote.angle - 0.45)
                }
                PathLine {
                    x: cote.b.x - cote.fleche * Math.cos(cote.angle + 0.45)
                    y: cote.b.y - cote.fleche * Math.sin(cote.angle + 0.45)
                }
                PathLine { x: cote.b.x; y: cote.b.y }
            }
        }
    }

    // Numéros des coups, au milieu de chaque trait, dessinés après tous les traits.
    Repeater {
        model: trace.solution
        delegate: Rectangle {
            id: numero
            required property var modelData
            readonly property point a: trace.centre(modelData.depart)
            readonly property point b: trace.centre(modelData.arrivee)
            visible: modelData.numero <= trace.dessines
            width: trace.tailleCase * 0.5
            height: width
            radius: width / 2
            x: (a.x + b.x) / 2 - width / 2
            y: (a.y + b.y) / 2 - height / 2
            color: Theme.papier
            border.color: Theme.encre
            border.width: 1.5
            Text {
                anchors.centerIn: parent
                text: numero.modelData.numero
                color: Theme.encre
                font.family: Theme.lettrage
                font.pixelSize: trace.tailleCase * 0.3
            }
        }
    }
}
