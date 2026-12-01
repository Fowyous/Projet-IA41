pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes

// Solution tracée en cotes numérotées (décision 16) : un trait par coup, dans la couleur du robot,
// doublé d'un liseré d'encre, flèche à l'arrivée ; les numéros sont dessinés après tous les traits.
// Un coup qui rebondit sur une diagonale (2013) suit ses coudes : départ → coudes → arrivée (décision 38).
// « L'IA trace son plan » (décision 17.1) : quand le tracé devient actif, les cotes apparaissent une à une.
Item {
    id: trace

    required property var solution               // [{numero, lettre, depart, coudes, arrivee}]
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
    // Points du trajet d'un coup, au centre des cases, sans répéter un point (pas de segment de longueur nulle).
    function points(coup) {
        let l = []
        for (const c of [coup.depart, ...(coup.coudes ?? []), coup.arrivee]) {
            const p = centre(c)
            if (l.length === 0 || l[l.length - 1].x !== p.x || l[l.length - 1].y !== p.y)
                l.push(p)
        }
        return l
    }

    Repeater {
        model: trace.solution
        delegate: Shape {
            id: cote
            required property var modelData
            objectName: "cote" + modelData.numero
            readonly property var points: trace.points(modelData)
            readonly property point avant: points[Math.max(0, points.length - 2)]
            readonly property point b: points[points.length - 1]
            readonly property real angle: Math.atan2(b.y - avant.y, b.x - avant.x)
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
                joinStyle: ShapePath.MiterJoin
                PathPolyline { path: cote.points }
            }
            ShapePath {
                strokeColor: cote.teinte
                strokeWidth: trace.trait
                fillColor: "transparent"
                capStyle: ShapePath.FlatCap
                joinStyle: ShapePath.MiterJoin
                PathPolyline { path: cote.points }
            }
            // Flèche à l'arrivée, dans l'axe du dernier segment.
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

    // Numéros des coups, au milieu du premier segment de chaque trait, dessinés après tous les traits.
    Repeater {
        model: trace.solution
        delegate: Rectangle {
            id: numero
            required property var modelData
            objectName: "numero" + modelData.numero
            readonly property var points: trace.points(modelData)
            visible: modelData.numero <= trace.dessines
            width: trace.tailleCase * 0.5
            height: width
            radius: width / 2
            x: (points[0].x + points[Math.min(1, points.length - 1)].x) / 2 - width / 2
            y: (points[0].y + points[Math.min(1, points.length - 1)].y) / 2 - height / 2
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
