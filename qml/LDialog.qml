import QtQuick
import QtQuick.Controls

Dialog {
    id: control
    parent: Overlay.overlay
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape
    padding: 20
    background: Rectangle {
        radius: 18
        color: control.palette.base
        border.color: Qt.rgba(control.palette.text.r, control.palette.text.g, control.palette.text.b, .18)
    }
    header: LLabel {
        text: control.title
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        color: control.palette.text
        font.pixelSize: 20
        font.weight: Font.DemiBold
        leftPadding: 20
        rightPadding: 20
        topPadding: 20
        bottomPadding: 12
    }
}
