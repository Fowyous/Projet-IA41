pragma ComponentBehavior: Bound
import QtQuick

// Nomenclature des coups (décision 19, amélioration 4) : N°, robot, sens, case d'arrivée.
Column {
    id: nomenclature

    required property var coups          // [{numero, lettre, direction, arrivee}]
    readonly property var largeurs: [40, 64, 52, 72]

    spacing: 2

    component Ligne: Row {
        id: ligne
        property var textes: []
        property real opaciteTexte: 1
        property int taille: 16
        Repeater {
            model: ligne.textes
            delegate: Text {
                required property string modelData
                required property int index
                width: nomenclature.largeurs[index]
                text: modelData
                color: Theme.encre; opacity: ligne.opaciteTexte
                font.family: Theme.lettrage; font.pixelSize: ligne.taille
            }
        }
    }

    Ligne {
        textes: [qsTr("N°"), qsTr("ROBOT"), qsTr("SENS"), qsTr("ARRIVÉE")]
        opaciteTexte: 0.6
        taille: 12
    }

    Repeater {
        model: nomenclature.coups
        delegate: Ligne {
            required property var modelData
            textes: [String(modelData.numero), modelData.lettre,
                     ({ N: "↑", E: "→", S: "↓", O: "←" })[modelData.direction], modelData.arrivee]
        }
    }
}
