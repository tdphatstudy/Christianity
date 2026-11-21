import QtQuick

Item {
    id: highlightLayer
    required property var library
    property bool selecting: false
    property bool pageReady: false
    property var selection: ({})
    property string feedback: ""
    property point startPoint
    property point endPoint
    signal selectionFinished
    function clear() {
        selection = ({});
        feedback = "";
    }
    function shade(name) {
        return name === "sage" ? "#7cb99a" : name === "rose" ? "#e59baf" : "#eac25c";
    }
    function selectOffsets(start, end) {
        selection = library.selectTextOffsets(start, end);
        feedback = selection.text ? "" : "unavailable";
    }
    clip: true
    Repeater {
        model: highlightLayer.library.pageHighlights
        delegate: Item {
            id: group
            required property var modelData
            anchors.fill: parent
            Repeater {
                model: group.modelData.rects
                delegate: Rectangle {
                    objectName: "savedHighlightRect"
                    required property var modelData
                    x: modelData.x * highlightLayer.width
                    y: modelData.y * highlightLayer.height
                    width: modelData.width * highlightLayer.width
                    height: modelData.height * highlightLayer.height
                    color: highlightLayer.shade(group.modelData.color)
                    opacity: .38
                    radius: 1
                }
            }
        }
    }
    Repeater {
        model: highlightLayer.selection.rects || []
        delegate: Rectangle {
            required property var modelData
            x: modelData.x * highlightLayer.width
            y: modelData.y * highlightLayer.height
            width: modelData.width * highlightLayer.width
            height: modelData.height * highlightLayer.height
            color: "#528cd9"
            opacity: .35
        }
    }
    MouseArea {
        id: selectionMouse
        objectName: "pdfTextSelection"
        anchors.fill: parent
        enabled: highlightLayer.selecting && highlightLayer.pageReady
        cursorShape: Qt.IBeamCursor
        preventStealing: true
        onPressed: mouse => {
            highlightLayer.clear();
            highlightLayer.startPoint = Qt.point(mouse.x / width, mouse.y / height);
            highlightLayer.endPoint = highlightLayer.startPoint;
        }
        onPositionChanged: mouse => highlightLayer.endPoint = Qt.point(mouse.x / width, mouse.y / height)
        onReleased: mouse => {
            highlightLayer.selection = highlightLayer.library.selectText(highlightLayer.startPoint.x, highlightLayer.startPoint.y, mouse.x / width, mouse.y / height);
            highlightLayer.feedback = highlightLayer.selection.text ? "" : "unavailable";
            if (highlightLayer.selection.text)
                highlightLayer.selectionFinished();
        }
        onCanceled: highlightLayer.clear()
    }
    Timer {
        interval: 100
        repeat: true
        running: selectionMouse.pressed
        onTriggered: highlightLayer.selection = highlightLayer.library.selectText(highlightLayer.startPoint.x, highlightLayer.startPoint.y, highlightLayer.endPoint.x, highlightLayer.endPoint.y)
    }
    Connections {
        target: highlightLayer.library
        function onPageChanged() {
            highlightLayer.clear();
        }
        function onDocumentChanged() {
            highlightLayer.clear();
        }
    }
}
