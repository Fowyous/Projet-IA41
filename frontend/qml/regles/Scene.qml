pragma ComponentBehavior: Bound
import QtQuick

// Un petit plan qui rejoue une règle en boucle (décision 25) : grille de n × n cases, murs, cibles, barrières,
// puis les robots font leurs étapes l'un après l'autre. Rien n'est calculé ici : chaque étape donne la case
// d'arrivée, écrite à la main d'après la règle (aucune règle du jeu dans le frontend, décision 35).
Item {
    id: scene

    property int n: 6
    property var murs: []          // [{colonne, ligne, cote: "N" | "E" | "S" | "O"}]
    property var cibles: []        // [{colonne, ligne, forme, lettre}]
    property var diagonales: []    // [{colonne, ligne, lettre, montante}]
    property var depart: []        // [{lettre, colonne, ligne}]
    property var etapes: []        // [{lettre, colonne, ligne, sens}] ; une étape peut passer par une case (coude)
    property string verdict: ""    // à la fin : "ok" (✓) ou "non" (✗), sinon rien

    readonly property real tailleCase: Math.max(1, Math.floor(Math.min(width, height) / n))
    property int etape: 0          // nombre d'étapes jouées
    readonly property bool finie: etape >= etapes.length && etapes.length > 0

    implicitWidth: 180
    implicitHeight: 180

    function recommencer() {
        robotsModele.clear()
        for (const r of scene.depart)
            robotsModele.append({ lettre: r.lettre, colonne: r.colonne, ligne: r.ligne, sens: "S" })
        scene.etape = 0
    }
    function jouer(e) {
        for (let i = 0; i < robotsModele.count; ++i)
            if (robotsModele.get(i).lettre === e.lettre)
                robotsModele.set(i, { colonne: e.colonne, ligne: e.ligne, sens: e.sens })
    }

    Component.onCompleted: recommencer()
    onDepartChanged: recommencer()

    // Une étape toutes les 0,9 s ; à la fin, une pause pour lire le verdict, puis on recommence.
    Timer {
        interval: scene.finie ? 2200 : 900
        running: scene.visible && scene.etapes.length > 0
        repeat: true
        onTriggered: {
            if (scene.finie) {
                scene.recommencer()
                return
            }
            scene.jouer(scene.etapes[scene.etape])
            scene.etape += 1
        }
    }

    ListModel { id: robotsModele }

    Item {
        id: plan
        anchors.centerIn: parent
        width: scene.tailleCase * scene.n
        height: width

        Rectangle { anchors.fill: parent; color: Theme.papier; border.color: Theme.encre; border.width: 2 }
        Repeater {
            model: scene.n - 1
            delegate: Item {
                id: filet
                required property int index
                Rectangle { x: (filet.index + 1) * scene.tailleCase; width: 1; height: plan.height; color: Theme.encre; opacity: 0.25 }
                Rectangle { y: (filet.index + 1) * scene.tailleCase; height: 1; width: plan.width; color: Theme.encre; opacity: 0.25 }
            }
        }

        Repeater {
            model: scene.cibles
            delegate: Cible {
                required property var modelData
                x: modelData.colonne * scene.tailleCase
                y: modelData.ligne * scene.tailleCase
                width: scene.tailleCase
                height: width
                forme: modelData.forme
                couleur: Theme.couleurRobot(modelData.lettre)
                auTrait: true
            }
        }

        // Murs : un trait d'encre épais sur le côté de la case.
        Repeater {
            model: scene.murs
            delegate: Rectangle {
                id: mur
                required property var modelData
                readonly property real e: Math.max(3, scene.tailleCase * 0.12)
                readonly property bool vertical: modelData.cote === "E" || modelData.cote === "O"
                color: Theme.encre
                width: vertical ? e : scene.tailleCase + e
                height: vertical ? scene.tailleCase + e : e
                x: (modelData.colonne + (modelData.cote === "E" ? 1 : 0)) * scene.tailleCase - e / 2
                y: (modelData.ligne + (modelData.cote === "S" ? 1 : 0)) * scene.tailleCase - e / 2
            }
        }

        Diagonales { valeurs: scene.diagonales; tailleCase: scene.tailleCase }

        Repeater {
            model: robotsModele
            delegate: Robot { tailleCase: scene.tailleCase }
        }

        Text {
            objectName: "verdict"
            visible: scene.finie && scene.verdict !== ""
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 4
            text: scene.verdict === "ok" ? "✓" : "✗"
            color: scene.verdict === "ok" ? Theme.encre : Theme.erreur
            font.pixelSize: scene.tailleCase * 0.9
            font.bold: true
        }
    }
}
