import QtQuick 2.0
import Sailfish.Silica 1.0
import OpenAstroLink.Mobile 1.0

Page {
    allowedOrientations: Orientation.All
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height
        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: "Live View"; description: oalClient.videoConnected ? "video connected" : "waiting for video" }
            Item {
                width: parent.width
                height: width * 0.75
                LiveFrame { anchors.fill: parent; client: oalClient }
                Rectangle {
                    anchors.left: parent.left
                    anchors.top: parent.top
                    color: "#99000000"
                    width: telemetry.width + Theme.paddingMedium * 2
                    height: telemetry.height + Theme.paddingSmall * 2
                    Label {
                        id: telemetry
                        anchors.centerIn: parent
                        color: "white"
                        font.pixelSize: Theme.fontSizeTiny
                        text: "CAP " + oalClient.captureFps.toFixed(1) + "  PRE " + oalClient.previewFps.toFixed(1) +
                              "  DSP " + oalClient.displayFps.toFixed(1) + "\nREC " + oalClient.recordFps.toFixed(1) +
                              "  drop " + oalClient.previewDropped
                    }
                }
            }
            TextField { id: exposure; width: parent.width; label: "Exposure, s"; text: "0.01"; inputMethodHints: Qt.ImhFormattedNumbersOnly }
            Slider { id: gain; width: parent.width; label: "Gain"; minimumValue: 0; maximumValue: 500; stepSize: 1; value: 100; valueText: Math.round(value) }
            ComboBox {
                id: bin
                width: parent.width
                label: "Binning"
                menu: ContextMenu {
                    MenuItem { text: "1x1" }
                    MenuItem { text: "2x2" }
                    MenuItem { text: "3x3" }
                    MenuItem { text: "4x4" }
                }
            }
            ComboBox {
                id: fps
                width: parent.width
                label: "Preview FPS"
                menu: ContextMenu {
                    MenuItem { text: "15" }
                    MenuItem { text: "30" }
                    MenuItem { text: "60" }
                }
            }
            TextSwitch { id: ser; text: "Record SER"; enabled: !oalClient.liveViewRunning }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: oalClient.liveViewRunning ? "STOP" : "START"
                onClicked: {
                    if (oalClient.liveViewRunning) oalClient.stopLiveView()
                    else {
                        var b = bin.currentIndex + 1
                        var preview = fps.currentIndex === 0 ? 15 : (fps.currentIndex === 1 ? 30 : 60)
                        oalClient.startLiveView(parseFloat(exposure.text), Math.round(gain.value), b, preview, ser.checked)
                    }
                }
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: oalClient.lastSerPath.length > 0
                text: "SER: " + oalClient.lastSerPath
                color: Theme.highlightColor
                wrapMode: Text.WrapAnywhere
            }
        }
    }
}
