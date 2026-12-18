import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    required property StackView stackView
    background: Rectangle { color: "#0b0f14" }

    Connections {
        target: oalClient
        function onConnectionChanged() {
            if (oalClient.connected && stackView.depth === 1)
                stackView.push("DashboardPage.qml", { "stackView": stackView })
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 28
        spacing: 18

        Item { Layout.fillHeight: true }
        Label {
            text: "OpenAstroLink"
            color: "#eef4fb"
            font.pixelSize: 36
            font.bold: true
            Layout.alignment: Qt.AlignHCenter
        }
        Label {
            text: "Mobile observatory console"
            color: "#9fb0c0"
            font.pixelSize: 16
            Layout.alignment: Qt.AlignHCenter
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: form.implicitHeight + 36
            radius: 18
            color: "#151b23"
            ColumnLayout {
                id: form
                anchors.fill: parent
                anchors.margins: 18
                spacing: 12
                Label { text: "OAL node"; color: "#eef4fb"; font.bold: true }
                TextField {
                    id: endpoint
                    Layout.fillWidth: true
                    text: oalClient.baseUrl
                    placeholderText: "http://192.168.1.50:8080"
                    inputMethodHints: Qt.ImhUrlCharactersOnly
                    onEditingFinished: oalClient.baseUrl = text
                }
                Button {
                    Layout.fillWidth: true
                    text: oalClient.busy ? "Connecting…" : "Connect"
                    enabled: !oalClient.busy
                    highlighted: true
                    onClicked: { oalClient.baseUrl = endpoint.text; oalClient.connectNode() }
                }
                Label {
                    Layout.fillWidth: true
                    text: oalClient.statusMessage
                    color: oalClient.connected ? "#73d69d" : "#9fb0c0"
                    wrapMode: Text.WordWrap
                }
            }
        }
        Label {
            text: "Control remains node-local; this app is a remote thin client."
            color: "#667787"
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
        }
        Item { Layout.fillHeight: true }
    }
}
