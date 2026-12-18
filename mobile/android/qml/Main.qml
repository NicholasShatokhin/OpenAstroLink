import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    visible: true
    width: 430
    height: 860
    title: "OpenAstroLink"
    color: "#0b0f14"

    property color accent: "#4fc3f7"
    property color panel: "#151b23"
    property color textPrimary: "#eef4fb"
    property color textSecondary: "#9fb0c0"

    StackView {
        id: stack
        anchors.fill: parent
        initialItem: ConnectPage { stackView: stack }
    }
}
