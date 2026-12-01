pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

// Choix entre quelques valeurs, en boutons côte à côte, de même largeur : le bouton plein est le choix actuel.
// options : [{cle: "fr", texte: "Français"}, …]
RowLayout {
    id: segments

    property var options: []
    property string valeur
    signal choisi(string cle)

    spacing: 8

    Repeater {
        model: segments.options
        delegate: Bouton {
            id: segment
            required property var modelData
            objectName: segments.objectName + "_" + segment.modelData.cle
            Layout.fillWidth: true
            Layout.preferredWidth: 100   // même largeur pour tous : le réglage « fillWidth » les répartit
            text: segment.modelData.texte
            principal: segments.valeur === segment.modelData.cle
            Accessible.role: Accessible.RadioButton
            Accessible.checked: segment.principal
            onClicked: segments.choisi(segment.modelData.cle)
        }
    }
}
