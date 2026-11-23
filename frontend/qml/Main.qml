import QtQuick
import QtQuick.Controls.Basic

ApplicationWindow {
    id: fenetre

    required property ModelePartie partie

    visible: true
    title: qsTr("Rasende Roboter")
    width: 1280
    height: 800
    minimumWidth: 800
    minimumHeight: 600
    color: Theme.fond

    StackView {
        anchors.fill: parent
        initialItem: EcranPartie { partie: fenetre.partie }
    }
}
