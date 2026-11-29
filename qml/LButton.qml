import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: control
    // Navigation and lists read better when labels share one left edge.
    property bool leading: false
    implicitHeight: 42
    implicitWidth: Math.max(90, contentItem.implicitWidth + 32)
    leftPadding: 16
    rightPadding: 16
    contentItem: RowLayout {
        spacing: 9
        Image {
            visible: control.icon.source.toString().length > 0
            source: control.icon.source.toString().replace(".svg", control.highlighted || control.palette.buttonText.r > .6 ? "-light.svg" : ".svg")
            Layout.preferredWidth: 18
            Layout.preferredHeight: 18
        }
        Text {
            textFormat: Text.PlainText
            visible: control.text.length > 0
            text: control.text
            font: control.font
            color: !control.enabled ? control.palette.placeholderText : control.highlighted ? "#ffffff" : control.palette.buttonText
            horizontalAlignment: control.leading ? Text.AlignLeft : Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            Layout.fillWidth: true
        }
    }
    background: Rectangle {
        radius: 14
        color: control.highlighted ? "#355d7a" : control.down ? (control.palette.buttonText.r > .6 ? "#455e77" : "#bad0df") : control.hovered ? (control.palette.buttonText.r > .6 ? "#354b61" : "#e0ebf3") : control.flat ? "transparent" : control.palette.button
        border.width: control.visualFocus ? 2 : control.flat || control.highlighted ? 0 : 1
        border.color: control.visualFocus ? "#b68c42" : control.palette.buttonText.r > .6 ? "#51677b" : "#cbd7e1"
        opacity: control.enabled ? 1 : 0.5
    }
}
