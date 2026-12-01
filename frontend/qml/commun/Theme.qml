pragma Singleton
import QtQuick

// Thème Calque (décision 11), thème sombre Cyanotype (décision 41), et couleurs des robots, fixées par le code.
// Calque : papier calque clair, encre bleue (vidéoprojecteur). Cyanotype : le bleu de tirage, trait clair sur fond bleu nuit.
QtObject {
    // Réglés par l'écran Paramètres (via Main.qml).
    property bool sombre: false
    property bool moinsAnimations: false

    readonly property color fond: sombre ? "#0A1E34" : "#DCE4EB"
    readonly property color papier: sombre ? "#102B49" : "#F4F8FB"
    readonly property color encre: sombre ? "#E3EEF8" : "#12355B"
    readonly property color accent: "#F5C518"
    readonly property color erreur: sombre ? "#FF9A91" : "#B3261E"

    // Sur l'aplat jaune, l'encre reste sombre dans les deux thèmes (sinon le texte clair disparaît sur le jaune).
    readonly property color encreSurAccent: "#12355B"
    // Les couleurs des robots ne changent pas de thème : leurs lettres non plus.
    readonly property color papierFixe: "#F4F8FB"

    readonly property string lettrage: "Bahnschrift"   // DIN 1451 sous Windows

    // Texte secondaire (phases inactives, en-têtes, aide des champs) : l'encre la plus voilée qui garde 4,5:1
    // (WCAG 1.4.3) dans les deux thèmes, sur le papier comme sur le fond (5,0:1 au pire, en Calque sur le fond).
    readonly property real voile: 0.75

    // L'encre, plus ou moins voilée (survol, texte d'aide) : suit le thème.
    function encreVoilee(opacite) {
        return Qt.rgba(encre.r, encre.g, encre.b, opacite)
    }

    function couleurRobot(lettre) {
        switch (lettre) {
        case "R": return "#D32F2F"
        case "V": return "#2E7D32"
        case "B": return "#1565C0"
        case "J": return "#F9C80E"
        case "N": return "#212121"
        }
        return encre
    }

    // Lettre lisible sur la couleur du robot : encre sur le jaune, papier clair ailleurs (dans les deux thèmes).
    function couleurLettre(lettre) {
        return lettre === "J" ? encreSurAccent : papierFixe
    }
}
