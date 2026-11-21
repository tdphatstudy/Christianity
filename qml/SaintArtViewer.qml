import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

LDialog {
    id: viewer
    objectName: "saintArtViewer"
    required property var ui
    property var artwork: ({})
    property real zoom: 1
    title: artwork.imageTitle || artwork.name || ""
    width: Math.min(1120, ui.width - 32)
    height: Math.min(900, ui.height - 32)
    standardButtons: Dialog.Close
    onOpened: {
        zoom = 1;
        viewport.contentX = 0;
        viewport.contentY = 0;
        viewport.forceActiveFocus();
    }
    function fit() {
        zoom = 1;
        viewport.contentX = 0;
        viewport.contentY = 0;
    }
    function resizeBy(factor) {
        zoom = Math.max(1, Math.min(5, zoom * factor));
        viewport.returnToBounds();
    }
    LDialog {
        id: details
        anchors.centerIn: parent
        width: Math.min(620, viewer.ui.width - 48)
        height: Math.min(620, viewer.ui.height - 48)
        title: viewer.ui.words("About this artwork", "Về tác phẩm này")
        standardButtons: Dialog.Close
        ScrollView {
            anchors.fill: parent
            clip: true
            contentWidth: availableWidth
            ColumnLayout {
                width: parent.width
                spacing: 18
                Repeater {
                    model: [viewer.artwork.imageNote || "", viewer.artwork.imageCredit || "", viewer.artwork.imageRights || ""]
                    LLabel {
                        required property string modelData
                        text: modelData
                        visible: text.length > 0
                        color: viewer.ui.ink
                        font.pixelSize: Math.max(16, viewer.ui.font.pixelSize)
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                }
            }
        }
    }
    Shortcut {
        sequence: "Ctrl+0"
        enabled: viewer.visible
        onActivated: viewer.fit()
    }
    Shortcut {
        sequence: "Ctrl++"
        enabled: viewer.visible
        onActivated: viewer.resizeBy(1.25)
    }
    Shortcut {
        sequence: "Ctrl+-"
        enabled: viewer.visible
        onActivated: viewer.resizeBy(0.8)
    }
    ColumnLayout {
        anchors.fill: parent
        spacing: 10
        Flow {
            Layout.fillWidth: true
            spacing: 8
            LButton {
                objectName: "saintArtZoomOut"
                text: "−"
                Accessible.name: viewer.ui.words("Zoom out", "Thu nhỏ")
                enabled: viewer.zoom > 1
                onClicked: viewer.resizeBy(0.8)
            }
            LButton {
                objectName: "saintArtFit"
                text: viewer.ui.words("Fit artwork", "Vừa toàn tranh")
                onClicked: viewer.fit()
            }
            LButton {
                objectName: "saintArtZoomIn"
                text: "+"
                Accessible.name: viewer.ui.words("Zoom in", "Phóng to")
                enabled: viewer.zoom < 5
                onClicked: viewer.resizeBy(1.25)
            }
            LLabel {
                text: Math.round(viewer.zoom * 100) + "%"
                color: viewer.ui.muted
                topPadding: 12
            }
        }
        Flickable {
            id: viewport
            objectName: "saintArtViewport"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            focus: true
            contentWidth: Math.max(width, painting.width)
            contentHeight: Math.max(height, painting.height)
            boundsBehavior: Flickable.StopAtBounds
            Accessible.name: viewer.artwork.imageAlt || viewer.artwork.name || ""
            Accessible.role: Accessible.Graphic
            ScrollBar.vertical: ScrollBar {}
            ScrollBar.horizontal: ScrollBar {}
            Keys.onLeftPressed: contentX = Math.max(0, contentX - 60)
            Keys.onRightPressed: contentX = Math.min(contentWidth - width, contentX + 60)
            Keys.onUpPressed: contentY = Math.max(0, contentY - 60)
            Keys.onDownPressed: contentY = Math.min(contentHeight - height, contentY + 60)
            Image {
                id: painting
                objectName: "saintArtImage"
                source: viewer.artwork.image || ""
                asynchronous: true
                // Decode the full source, so zoom does not magnify a tiny card raster.
                readonly property real aspect: implicitHeight > 0 ? implicitWidth / implicitHeight : 1
                width: Math.min(viewport.width, viewport.height * aspect) * viewer.zoom
                height: width / aspect
                x: Math.max(0, (viewport.width - width) / 2)
                y: Math.max(0, (viewport.height - height) / 2)
                fillMode: Image.PreserveAspectFit
                Accessible.ignored: true
            }
            LLabel {
                anchors.centerIn: parent
                visible: painting.status === Image.Loading || painting.status === Image.Error
                width: Math.min(360, parent.width - 24)
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                color: viewer.ui.ink
                text: painting.status === Image.Error ? viewer.ui.words("This artwork could not be opened. Its source and credit remain below.", "Không mở được tranh. Nguồn và thông tin ghi công vẫn ở bên dưới.") : viewer.ui.words("Opening artwork…", "Đang mở tranh…")
            }
        }
        LLabel {
            text: viewer.artwork.imageCredit || ""
            color: viewer.ui.muted
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            Layout.fillWidth: true
            font.pixelSize: Math.max(12, viewer.ui.font.pixelSize - 2)
        }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            LButton {
                objectName: "saintArtDetails"
                text: viewer.ui.words("About the artwork", "Về tác phẩm")
                onClicked: details.open()
            }
            LButton {
                visible: !!viewer.artwork.imageSource
                text: viewer.ui.words("Source & attribution", "Nguồn và ghi công")
                onClicked: viewer.ui.openWebSource(viewer.artwork.imageSource)
            }
            LButton {
                visible: !!viewer.artwork.imageRightsUrl
                text: viewer.ui.words("Usage rights", "Quyền sử dụng")
                flat: true
                onClicked: viewer.ui.openWebSource(viewer.artwork.imageRightsUrl)
            }
        }
    }
}
