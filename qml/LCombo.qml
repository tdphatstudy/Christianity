import QtQuick
import QtQuick.Controls

ComboBox {
    id: control
    implicitWidth: Math.max(220, contentItem.implicitWidth + 56)
    implicitHeight: 44
    leftPadding: 14
    rightPadding: 38
    contentItem: Text {
        textFormat: Text.PlainText
        text: control.displayText
        font: control.font
        color: control.palette.text
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    indicator: Image {
        width: 14
        height: 14
        anchors.right: parent.right
        anchors.rightMargin: 15
        anchors.verticalCenter: parent.verticalCenter
        source: control.palette.text.r > .6 ? "qrc:/assets/icons/chevron-light.svg" : "qrc:/assets/icons/chevron.svg"
        rotation: control.popup.visible ? 180 : 0
        Behavior on rotation {
            NumberAnimation {
                duration: 120
            }
        }
    }
    background: Rectangle {
        radius: 12
        color: control.palette.base
        border.width: control.visualFocus ? 2 : 1
        border.color: control.visualFocus ? "#aa854b" : control.palette.text.r > .6 ? "#526779" : "#cbd7e1"
    }
    delegate: ItemDelegate {
        required property int index
        width: control.width - 12
        height: 40
        text: control.textAt(index)
        contentItem: Text {
            textFormat: Text.PlainText
            text: parent.text
            font: control.font
            color: control.palette.text
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
        background: Rectangle {
            radius: 8
            color: parent.hovered || control.highlightedIndex === parent.index ? control.palette.text.r > .6 ? "#354b61" : "#e1eaf2" : "transparent"
        }
    }
    popup: Popup {
        y: control.height + 6
        width: control.width
        padding: 6
        contentItem: ListView {
            clip: true
            implicitHeight: Math.min(contentHeight, 280)
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
            ScrollIndicator.vertical: ScrollIndicator {}
        }
        background: Rectangle {
            radius: 14
            color: control.palette.base
            border.color: control.palette.text.r > .6 ? "#526779" : "#cbd7e1"
        }
    }
}
