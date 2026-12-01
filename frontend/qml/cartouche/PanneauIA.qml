pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

// Panneau de l'IA (décisions 19, 20, 36) : l'escalier de sa recherche, caché jusqu'à son annonce ;
// la preuve d'optimalité au résultat.
ColumnLayout {
    id: panneau

    required property ModeleIA ia

    objectName: "panneauIA"
    visible: ia.actif
    spacing: 6

    Text {
        text: qsTr("RECHERCHE DE L'IA")
        color: Theme.encre; font.family: Theme.lettrage; font.pixelSize: 14; font.letterSpacing: 1; opacity: Theme.voile
    }
    Text {
        visible: !panneau.ia.escalierVisible
        text: panneau.ia.horsTemps ? qsTr("Pas de solution trouvée à temps.")
                                   : qsTr("L'escalier de sa recherche s'affichera quand l'IA aura annoncé.")
        color: Theme.encre; font.pixelSize: 13
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
    Escalier {
        objectName: "escalier"
        visible: panneau.ia.escalierVisible
        marches: panneau.ia.escalier
    }
    Text {
        objectName: "preuve"
        visible: panneau.ia.preuve !== ""
        text: panneau.ia.preuve
        color: Theme.encre; font.pixelSize: 13
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
}
