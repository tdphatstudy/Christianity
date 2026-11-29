import QtQuick
import QtQuick.Controls

Rectangle {
    id: cover
    property string bookTitle: ""
    property string subtitle: "PERSONAL LIBRARY"
    property bool warm: false
    // Small shelf covers keep only the cross and the title.
    readonly property bool small: width < 100
    radius: 8
    gradient: Gradient {
        GradientStop {
            position: 0
            color: cover.warm ? "#74514d" : "#344e68"
        }
        GradientStop {
            position: 1
            color: cover.warm ? "#472e32" : "#192e43"
        }
    }
    Rectangle {
        x: 7
        y: 0
        width: 2
        height: parent.height
        color: "#33ffffff"
    }
    Rectangle {
        anchors.fill: parent
        anchors.margins: cover.small ? 8 : 16
        color: "transparent"
        radius: 2
        border.color: "#a9c4b18a"
        border.width: 1
    }
    Column {
        anchors.fill: parent
        anchors.margins: cover.small ? 12 : cover.width < 140 ? 18 : 26
        spacing: cover.width < 140 ? 10 : 18
        // Drawn rather than typed: Windows renders the cross character as a colour emoji.
        Item {
            readonly property int size: cover.width < 140 ? 18 : 26
            width: size * .7
            height: size
            anchors.horizontalCenter: parent.horizontalCenter
            Rectangle {
                width: 2
                height: parent.height
                anchors.horizontalCenter: parent.horizontalCenter
                color: "#ddc399"
            }
            Rectangle {
                width: parent.width
                height: 2
                y: parent.height * .27
                color: "#ddc399"
            }
        }
        Text {
            textFormat: Text.PlainText
            text: cover.bookTitle
            width: parent.width
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
            color: "#fff9ec"
            font.family: "Georgia"
            font.pixelSize: cover.small ? 11 : cover.width < 140 ? 13 : cover.width < 170 ? 16 : 22
            maximumLineCount: 4
            elide: Text.ElideRight
        }
    }
    Text {
        textFormat: Text.PlainText
        visible: !cover.small
        anchors.bottom: parent.bottom
        anchors.bottomMargin: cover.width < 140 ? 20 : 27
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width - 35
        wrapMode: Text.Wrap
        horizontalAlignment: Text.AlignHCenter
        text: cover.subtitle
        color: "#c9b88e"
        font.pixelSize: cover.width < 140 ? 7 : 9
        font.letterSpacing: 1
    }
}
