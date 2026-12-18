import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height
        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingLarge
            PageHeader { title: "OpenAstroLink" }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: "Mobile observatory console"
                color: Theme.secondaryColor
            }
            TextField {
                id: endpoint
                width: parent.width
                label: "OAL node"
                placeholderText: "http://192.168.1.50:8080"
                text: oalClient.baseUrl
                inputMethodHints: Qt.ImhUrlCharactersOnly
                EnterKey.onClicked: focus = false
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: oalClient.busy ? "Connecting…" : "Connect"
                enabled: !oalClient.busy
                onClicked: {
                    oalClient.baseUrl = endpoint.text
                    oalClient.connectNode()
                }
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: oalClient.statusMessage
                wrapMode: Text.Wrap
                color: oalClient.connected ? Theme.highlightColor : Theme.secondaryColor
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: "Hardware and observatory logic remain on the OAL node."
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeSmall
            }
        }
    }
    Connections {
        target: oalClient
        onConnectionChanged: {
            if (oalClient.connected) pageStack.replace(Qt.resolvedUrl("DashboardPage.qml"))
        }
    }
}
