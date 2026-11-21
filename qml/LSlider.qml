import QtQuick
import QtQuick.Controls

Slider {
    id: control
    implicitHeight: 36
    padding: 8
    background: Rectangle {
        x: control.leftPadding
        y: control.topPadding + (control.availableHeight - height) / 2
        width: control.availableWidth
        height: 4
        radius: 2
        color: control.palette.text.r > .6 ? "#4b6075" : "#d8e1eb"
        Rectangle {
            width: parent.width * control.visualPosition
            height: parent.height
            radius: parent.radius
            color: control.palette.highlight
        }
    }
    handle: Rectangle {
        x: control.leftPadding + control.visualPosition * (control.availableWidth - width)
        y: control.topPadding + (control.availableHeight - height) / 2
        width: 22
        height: 22
        radius: 11
        color: control.palette.base
        border.width: control.activeFocus || control.pressed ? 3 : 2
        border.color: control.activeFocus ? "#a7834d" : control.palette.highlight
    }
}
