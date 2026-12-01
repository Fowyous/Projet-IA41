pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes

// Barrières diagonales de l'édition 2013 (décision 16) : trait épais de la couleur du robot, doublé d'un
// liseré d'encre, d'un coin à l'autre de la case. montante : du coin bas-gauche au coin haut-droite.
Item {
    id: diagonales

    required property var valeurs                // [{colonne, ligne, lettre, montante}]
    required property real tailleCase
    readonly property real epaisseur: Math.max(3, tailleCase * 0.12)

    Repeater {
        model: diagonales.valeurs
        delegate: Shape {
            id: diagonale
            required property var modelData
            required property int index
            objectName: "diagonale" + index
            x: modelData.colonne * diagonales.tailleCase
            y: modelData.ligne * diagonales.tailleCase
            width: diagonales.tailleCase
            height: width
            preferredRendererType: Shape.CurveRenderer

            readonly property real marge: diagonales.epaisseur / 2
            readonly property point de: modelData.montante ? Qt.point(marge, height - marge) : Qt.point(marge, marge)
            readonly property point vers: modelData.montante ? Qt.point(width - marge, marge)
                                                             : Qt.point(width - marge, height - marge)

            ShapePath {
                strokeColor: Theme.encre
                strokeWidth: diagonales.epaisseur + 2
                capStyle: ShapePath.FlatCap
                startX: diagonale.de.x; startY: diagonale.de.y
                PathLine { x: diagonale.vers.x; y: diagonale.vers.y }
            }
            ShapePath {
                strokeColor: Theme.couleurRobot(diagonale.modelData.lettre)
                strokeWidth: diagonales.epaisseur
                capStyle: ShapePath.FlatCap
                startX: diagonale.de.x; startY: diagonale.de.y
                PathLine { x: diagonale.vers.x; y: diagonale.vers.y }
            }
        }
    }
}
