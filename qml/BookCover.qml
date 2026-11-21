import QtQuick
import QtQuick.Controls

Rectangle {
    id: cover
    property string bookTitle: ""
    property string subtitle: "PERSONAL LIBRARY"
    property bool warm: false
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
        anchors.margins: 16
        color: "transparent"
        radius: 2
        border.color: "#a9c4b18a"
        border.width: 1
    }
    Column {
        anchors.fill: parent
        anchors.margins: cover.width < 140 ? 18 : 26
        spacing: cover.width < 140 ? 10 : 18
        Text {
            textFormat: Text.PlainText
            text: "✝"
            color: "#ddc399"
            font.pixelSize: cover.width < 140 ? 17 : 24
            anchors.horizontalCenter: parent.horizontalCenter
        }
        Text {
            textFormat: Text.PlainText
            text: cover.bookTitle
            width: parent.width
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
            color: "#fff9ec"
            font.family: "Georgia"
            font.pixelSize: cover.width < 140 ? 13 : cover.width < 170 ? 16 : 22
            maximumLineCount: 4
            elide: Text.ElideRight
        }
    }
    Text {
        textFormat: Text.PlainText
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
