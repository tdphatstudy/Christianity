import QtQuick
import QtQuick.Controls

TextField {
    id: control
    implicitHeight: 44
    leftPadding: 14
    rightPadding: 14
    selectByMouse: true
    background: Rectangle {
        radius: 12
        color: control.palette.base
        border.width: control.activeFocus ? 2 : 1
        border.color: control.activeFocus ? "#a7834d" : control.palette.text.r > .6 ? "#526779" : "#cbd7e1"
    }
}
