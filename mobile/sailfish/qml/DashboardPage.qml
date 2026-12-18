import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge
        PullDownMenu {
            MenuItem { text: "Disconnect"; onClicked: { oalClient.disconnectNode(); pageStack.replace(Qt.resolvedUrl("ConnectPage.qml")) } }
            MenuItem { text: "Refresh state"; onClicked: oalClient.refreshState() }
        }
        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: "Observatory"; description: oalClient.nodeVersion }
            DetailItem { label: "Node"; value: oalClient.nodeId }
            SectionHeader { text: "Devices" }
            DetailItem { label: "Main camera"; value: oalClient.mainCameraConnected ? oalClient.mainCameraName : "Disconnected" }
            DetailItem { label: "Guide camera"; value: oalClient.guideCameraConnected ? oalClient.guideCameraName : "Disconnected" }
            DetailItem { label: "Mount"; value: oalClient.mountConnected ? oalClient.mountName : "Disconnected" }
            DetailItem { label: "Focuser"; value: oalClient.focuserConnected ? oalClient.focuserName : "Disconnected" }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: oalClient.liveViewRunning ? "Open Live View ●" : "Open Live View"
                enabled: oalClient.mainCameraConnected
                onClicked: pageStack.push(Qt.resolvedUrl("LiveViewPage.qml"))
            }
            SectionHeader { text: "Mount"; visible: oalClient.mountConnected }
            DetailItem { visible: oalClient.mountConnected; label: "RA / DEC"; value: oalClient.mountRaDeg.toFixed(3) + "° / " + oalClient.mountDecDeg.toFixed(3) + "°" }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: Theme.paddingSmall
                visible: oalClient.mountConnected
                SlewButton { label: "A1 −"; axis1: -1 }
                Button { text: "STOP"; onClicked: oalClient.abortMount() }
                SlewButton { label: "A1 +"; axis1: 1 }
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: Theme.paddingSmall
                visible: oalClient.mountConnected
                SlewButton { label: "A2 +"; axis2: 1 }
                SlewButton { label: "A2 −"; axis2: -1 }
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: Theme.paddingSmall
                visible: oalClient.mountConnected
                Button { text: "Sidereal"; onClicked: oalClient.setTracking(true, "sidereal") }
                Button { text: "Lunar"; onClicked: oalClient.setTracking(true, "lunar") }
            }
            SectionHeader { text: "Focus"; visible: oalClient.focuserConnected }
            DetailItem { visible: oalClient.focuserConnected; label: "Position"; value: oalClient.focuserPosition }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: Theme.paddingSmall
                visible: oalClient.focuserConnected
                Button { text: "−100"; onClicked: oalClient.moveFocusRelative(-100) }
                Button { text: "HALT"; onClicked: oalClient.haltFocuser() }
                Button { text: "+100"; onClicked: oalClient.moveFocusRelative(100) }
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: oalClient.statusMessage
                color: Theme.secondaryColor
                wrapMode: Text.Wrap
            }
        }
    }
}
