import QtQuick 2.0
import Sailfish.Silica 1.0

BackgroundItem {
    property string label: ""
    property int axis1: 0
    property int axis2: 0
    property int rateLevel: 4
    width: Theme.itemSizeMedium * 1.25
    height: Theme.itemSizeSmall

    Label {
        anchors.centerIn: parent
        text: label
        color: parent.highlighted ? Theme.highlightColor : Theme.primaryColor
    }
    MouseArea {
        anchors.fill: parent
        onPressed: oalClient.manualSlew(axis1, axis2, rateLevel)
        onReleased: oalClient.stopManualSlew()
        onCanceled: oalClient.stopManualSlew()
    }
}
