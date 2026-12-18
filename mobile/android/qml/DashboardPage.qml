import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Page {
    required property StackView stackView
    background: Rectangle { color: "#0b0f14" }
    header: ToolBar {
        background: Rectangle { color: "#111820" }
        RowLayout {
            anchors.fill: parent
            ToolButton { text: "×"; onClicked: { oalClient.disconnectNode(); stackView.pop() } }
            Label { text: "Observatory"; color: "#eef4fb"; font.bold: true; Layout.fillWidth: true }
            Label { text: oalClient.eventConnected ? "● online" : "○ HTTP"; color: oalClient.eventConnected ? "#73d69d" : "#f2c66d" }
        }
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        ColumnLayout {
            width: parent.width
            spacing: 12
            padding: 16

            Label { text: oalClient.nodeId + "  ·  " + oalClient.nodeVersion; color: "#9fb0c0"; Layout.fillWidth: true; elide: Text.ElideRight }

            Button {
                Layout.fillWidth: true
                implicitHeight: 68
                text: oalClient.liveViewRunning ? "OPEN LIVE VIEW  ●" : "OPEN LIVE VIEW"
                enabled: oalClient.mainCameraConnected
                highlighted: true
                onClicked: stackView.push("LiveViewPage.qml", { "stackView": stackView })
            }

            Rectangle {
                Layout.fillWidth: true; implicitHeight: devices.implicitHeight + 28; radius: 14; color: "#151b23"
                ColumnLayout {
                    id: devices; anchors.fill: parent; anchors.margins: 14; spacing: 8
                    Label { text: "DEVICES"; color: "#9fb0c0"; font.bold: true }
                    Label { text: "Main camera  " + (oalClient.mainCameraConnected ? "● " + oalClient.mainCameraName : "○ disconnected"); color: oalClient.mainCameraConnected ? "#eef4fb" : "#71808e" }
                    Label { text: "Guide camera  " + (oalClient.guideCameraConnected ? "● " + oalClient.guideCameraName : "○ disconnected"); color: oalClient.guideCameraConnected ? "#eef4fb" : "#71808e" }
                    Label { text: "Mount  " + (oalClient.mountConnected ? "● " + oalClient.mountName : "○ disconnected"); color: oalClient.mountConnected ? "#eef4fb" : "#71808e" }
                    Label { text: "Focuser  " + (oalClient.focuserConnected ? "● " + oalClient.focuserName : "○ disconnected"); color: oalClient.focuserConnected ? "#eef4fb" : "#71808e" }
                }
            }

            Rectangle {
                Layout.fillWidth: true; implicitHeight: mountPanel.implicitHeight + 28; radius: 14; color: "#151b23"; visible: oalClient.mountConnected
                ColumnLayout {
                    id: mountPanel; anchors.fill: parent; anchors.margins: 14; spacing: 10
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "MOUNT"; color: "#9fb0c0"; font.bold: true; Layout.fillWidth: true }
                        Button { text: "STOP"; palette.button: "#8b1f2d"; onClicked: oalClient.abortMount() }
                    }
                    Label { text: "RA " + oalClient.mountRaDeg.toFixed(3) + "°   DEC " + oalClient.mountDecDeg.toFixed(3) + "°"; color: "#eef4fb" }
                    Label { text: (oalClient.mountTracking ? "Tracking" : "Tracking OFF") + (oalClient.mountSlewing ? "  ·  SLEWING" : ""); color: oalClient.mountSlewing ? "#f2c66d" : "#9fb0c0" }
                    RowLayout {
                        Label { text: "Rate"; color: "#9fb0c0" }
                        Slider { id: rate; from: 1; to: 9; stepSize: 1; value: 4; Layout.fillWidth: true }
                        Label { text: Math.round(rate.value); color: "#eef4fb" }
                    }
                    GridLayout {
                        columns: 3; Layout.alignment: Qt.AlignHCenter
                        Item { width: 56; height: 52 }
                        Button { text: "A2 +"; onPressed: oalClient.manualSlew(0, 1, Math.round(rate.value)); onReleased: oalClient.stopManualSlew(); onCanceled: oalClient.stopManualSlew() }
                        Item { width: 56; height: 52 }
                        Button { text: "A1 −"; onPressed: oalClient.manualSlew(-1, 0, Math.round(rate.value)); onReleased: oalClient.stopManualSlew(); onCanceled: oalClient.stopManualSlew() }
                        Button { text: "■"; onClicked: oalClient.abortMount() }
                        Button { text: "A1 +"; onPressed: oalClient.manualSlew(1, 0, Math.round(rate.value)); onReleased: oalClient.stopManualSlew(); onCanceled: oalClient.stopManualSlew() }
                        Item { width: 56; height: 52 }
                        Button { text: "A2 −"; onPressed: oalClient.manualSlew(0, -1, Math.round(rate.value)); onReleased: oalClient.stopManualSlew(); onCanceled: oalClient.stopManualSlew() }
                        Item { width: 56; height: 52 }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Button { text: "Sidereal"; onClicked: oalClient.setTracking(true, "sidereal") }
                        Button { text: "Lunar"; onClicked: oalClient.setTracking(true, "lunar") }
                        Button { text: "Track off"; onClicked: oalClient.setTracking(false, "sidereal") }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true; implicitHeight: focusPanel.implicitHeight + 28; radius: 14; color: "#151b23"; visible: oalClient.focuserConnected
                ColumnLayout {
                    id: focusPanel; anchors.fill: parent; anchors.margins: 14; spacing: 10
                    Label { text: "FOCUS  " + oalClient.focuserPosition; color: "#eef4fb"; font.bold: true }
                    RowLayout {
                        Button { text: "−100"; onClicked: oalClient.moveFocusRelative(-100) }
                        Button { text: "−10"; onClicked: oalClient.moveFocusRelative(-10) }
                        Button { text: "HALT"; onClicked: oalClient.haltFocuser() }
                        Button { text: "+10"; onClicked: oalClient.moveFocusRelative(10) }
                        Button { text: "+100"; onClicked: oalClient.moveFocusRelative(100) }
                    }
                }
            }

            Label { text: oalClient.statusMessage; color: "#9fb0c0"; wrapMode: Text.WordWrap; Layout.fillWidth: true }
        }
    }
}
