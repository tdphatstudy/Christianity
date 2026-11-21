import QtQuick
import QtQuick.Controls

Switch {
    id: control
    implicitWidth: 52
    implicitHeight: 32
    padding: 0
    indicator: Rectangle {
        width: 52
        height: 30
        radius: 15
        color: control.checked ? "#345b78" : "#a7b0bb"
        border.color: control.visualFocus ? "#b38c4e" : "#40ffffff"
        border.width: control.visualFocus ? 2 : 1
        Behavior on color {
            ColorAnimation {
                duration: 140
            }
        }
        Rectangle {
            x: control.checked ? 25 : 3
            y: 3
            width: 24
            height: 24
            radius: 12
            color: "#ffffff"
            Behavior on x {
                NumberAnimation {
                    duration: 150
                    easing.type: Easing.OutCubic
                }
            }
        }
    }
}
