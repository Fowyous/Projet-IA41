pragma Singleton
import QtQuick

// Thème Calque (décision 11) et couleurs des robots, fixées par le code.
QtObject {
    readonly property color fond: "#DCE4EB"
    readonly property color papier: "#F4F8FB"
    readonly property color encre: "#12355B"
    readonly property color accent: "#F5C518"

    readonly property string lettrage: "Bahnschrift"   // DIN 1451 sous Windows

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

    // Lettre lisible sur la couleur du robot : encre sur le jaune, papier ailleurs.
    function couleurLettre(lettre) {
        return lettre === "J" ? encre : papier
    }
}
