import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import OpenAstroLink.Mobile 1.0

Page {
    required property StackView stackView
    background: Rectangle { color: "black" }
    header: ToolBar {
        background: Rectangle { color: "#111820" }
        RowLayout {
            anchors.fill: parent
            ToolButton { text: "‹"; onClicked: stackView.pop() }
            Label { text: "Live View"; color: "#eef4fb"; font.bold: true; Layout.fillWidth: true }
            Label { text: oalClient.videoConnected ? "VIDEO ●" : "VIDEO ○"; color: oalClient.videoConnected ? "#73d69d" : "#f2c66d" }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            LiveFrame { anchors.fill: parent; client: oalClient }
            Rectangle {
                anchors.left: parent.left; anchors.top: parent.top; anchors.margins: 8
                color: "#99000000"; radius: 8; width: stats.implicitWidth + 18; height: stats.implicitHeight + 12
                Label {
                    id: stats; anchors.centerIn: parent; color: "white"; font.pixelSize: 12
                    text: "CAP " + oalClient.captureFps.toFixed(1) + "  PRE " + oalClient.previewFps.toFixed(1) +
                          "  DSP " + oalClient.displayFps.toFixed(1) + "  REC " + oalClient.recordFps.toFixed(1) +
                          "\ndrop " + oalClient.previewDropped + "  " + oalClient.videoTransport
                }
            }
            Label {
                anchors.centerIn: parent
                visible: oalClient.mainFrameRevision === 0
                text: oalClient.liveViewRunning ? "Waiting for video…" : "Live View stopped"
                color: "#aab7c4"
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: controls.implicitHeight + 20
            color: "#111820"
            ColumnLayout {
                id: controls; anchors.fill: parent; anchors.margins: 10; spacing: 8
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: "Exp"; color: "#9fb0c0" }
                    TextField { id: exp; text: "0.01"; inputMethodHints: Qt.ImhFormattedNumbersOnly; Layout.preferredWidth: 82 }
                    Label { text: "s"; color: "#9fb0c0" }
                    Label { text: "Gain"; color: "#9fb0c0" }
                    SpinBox { id: gain; from: 0; to: 1000; value: 100; editable: true }
                    ComboBox { id: bin; model: ["1x1", "2x2", "3x3", "4x4"]; currentIndex: 0 }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: "Preview"; color: "#9fb0c0" }
                    ComboBox { id: fps; model: [15, 30, 60]; currentIndex: 2 }
                    Switch { id: ser; text: "SER"; checked: false; enabled: !oalClient.liveViewRunning }
                    Item { Layout.fillWidth: true }
                    Button {
                        text: oalClient.liveViewRunning ? "STOP" : "START"
                        highlighted: !oalClient.liveViewRunning
                        onClicked: {
                            if (oalClient.liveViewRunning) oalClient.stopLiveView()
                            else oalClient.startLiveView(parseFloat(exp.text), gain.value, bin.currentIndex + 1, fps.currentText, ser.checked)
                        }
                    }
                }
                Label {
                    visible: oalClient.lastSerPath.length > 0
                    text: "SER: " + oalClient.lastSerPath
                    color: "#73d69d"; elide: Text.ElideMiddle; Layout.fillWidth: true
                }
            }
        }
    }
}
