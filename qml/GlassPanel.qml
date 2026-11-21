import QtQuick

Rectangle {
    property bool dark: false
    radius: 22
    color: dark ? "#d9202e3d" : "#d9ffffff"
    border.color: dark ? "#30ffffff" : "#f0ffffff"
    border.width: 1
    Rectangle {
        anchors.fill: parent
        anchors.margins: 1
        radius: parent.radius
        color: "transparent"
        border.width: 1
        border.color: parent.dark ? "#08ffffff" : "#1963758b"
    }
}
