import QtQuick 2.0
import Sailfish.Silica 1.0

CoverBackground {
    Column {
        anchors.centerIn: parent
        width: parent.width - 2 * Theme.paddingLarge
        spacing: Theme.paddingSmall
        Label { anchors.horizontalCenter: parent.horizontalCenter; text: "OpenAstroLink"; font.pixelSize: Theme.fontSizeLarge }
        Label { anchors.horizontalCenter: parent.horizontalCenter; text: oalClient.connected ? "● connected" : "○ offline"; color: oalClient.connected ? Theme.highlightColor : Theme.secondaryColor }
        Label { anchors.horizontalCenter: parent.horizontalCenter; text: oalClient.liveViewRunning ? "Live View" : "Standby"; color: Theme.secondaryColor }
    }
    CoverActionList {
        enabled: oalClient.liveViewRunning
        CoverAction { iconSource: "image://theme/icon-cover-cancel"; onTriggered: oalClient.stopLiveView() }
    }
}
