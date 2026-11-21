import QtQuick
import QtQuick.Controls

CheckBox {
    id: control
    implicitHeight: Math.max(44, contentItem.implicitHeight + 12)
    leftPadding: 0
    spacing: 12
    indicator: Rectangle {
        width: 23
        height: 23
        radius: 7
        anchors.verticalCenter: parent.verticalCenter
        color: control.checked ? "#355d7a" : control.palette.base
        border.width: control.visualFocus ? 2 : 1
        border.color: control.visualFocus ? "#aa854b" : "#91a6b9"
        Image {
            anchors.centerIn: parent
            width: 15
            height: 15
            source: "qrc:/assets/icons/check-light.svg"
            visible: control.checked
        }
    }
    contentItem: Text {
        textFormat: Text.PlainText
        text: control.text
        font: control.font
        color: control.palette.text
        leftPadding: control.indicator.width + control.spacing
        verticalAlignment: Text.AlignVCenter
        wrapMode: Text.Wrap
    }
}
