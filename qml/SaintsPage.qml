import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: page
    required property var ui
    required property var content
    property string tradition: "all"
    property var selected: ({})
    property string query: ""
    SaintArtViewer {
        id: artViewer
        ui: page.ui
        artwork: page.selected
    }
    readonly property var filteredSaints: content.saints(ui.language, tradition).filter(function (item) {
        const key = page.query.normalize("NFC").toLocaleLowerCase().trim();
        return !key || (item.name + " " + item.theme + " " + item.story).normalize("NFC").toLocaleLowerCase().includes(key);
    })
    spacing: 18
    LDialog {
        id: storyDialog
        objectName: "saintStoryDialog"
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        width: Math.min(660, page.ui.width - 48)
        height: Math.min(720, page.ui.height - 60)
        title: page.selected.name || ""
        standardButtons: Dialog.Close
        contentItem: ScrollView {
            id: storyScroll
            clip: true
            contentWidth: availableWidth
            ColumnLayout {
                width: storyScroll.availableWidth
                spacing: 16
                Image {
                    objectName: "saintStoryImage"
                    visible: source.toString().length > 0
                    source: page.selected.image || ""
                    Layout.fillWidth: true
                    Layout.preferredHeight: 220
                    fillMode: Image.PreserveAspectFit
                    sourceSize.width: 800
                    Accessible.name: page.selected.imageAlt || page.selected.name || ""
                }
                LButton {
                    objectName: "saintArtworkButton"
                    visible: !!page.selected.image
                    text: page.ui.words("View the complete artwork", "Xem toàn bộ tác phẩm")
                    onClicked: artViewer.open()
                }
                LLabel {
                    text: page.selected.dates || ""
                    color: page.ui.muted
                }
                LLabel {
                    text: page.selected.story || ""
                    color: page.ui.ink
                    wrapMode: Text.Wrap
                    font.pixelSize: 17
                    Layout.fillWidth: true
                }
                LLabel {
                    text: page.selected.commemoration || ""
                    color: page.ui.muted
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                LButton {
                    text: page.ui.words("Read the source", "Đọc nguồn tiểu sử")
                    onClicked: page.ui.openWebSource(page.selected.source)
                }
                LLabel {
                    text: page.selected.imageCredit || ""
                    color: page.ui.muted
                    font.pixelSize: 11
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                LButton {
                    visible: !!page.selected.imageSource
                    text: page.ui.words("Artwork & attribution", "Nguồn và tác giả hình ảnh")
                    flat: true
                    onClicked: page.ui.openWebSource(page.selected.imageSource)
                }
            }
        }
    }
    LLabel {
        text: page.ui.words("Lives that invite a closer look", "Những cuộc đời đáng tìm hiểu")
        color: page.ui.ink
        font.family: "Georgia"
        font.pixelSize: 25
        wrapMode: Text.Wrap
        Layout.fillWidth: true
    }
    LLabel {
        text: page.ui.words("Explore a life, its tradition and the original source. Commemorations and devotional practices differ between churches.", "Tìm hiểu cuộc đời, truyền thống và nguồn tư liệu. Ngày kính nhớ và cách tôn kính có khác biệt giữa các Giáo hội.")
        color: page.ui.muted
        wrapMode: Text.Wrap
        Layout.fillWidth: true
    }
    LCombo {
        model: page.ui.vi ? ["Tất cả truyền thống", "Công giáo", "Chính Thống", "Anh giáo", "Tin Lành"] : ["All traditions", "Roman Catholic", "Eastern Orthodox", "Anglican", "Protestant"]
        onActivated: page.tradition = ["all", "catholic", "orthodox", "anglican", "protestant"][currentIndex]
    }
    LField {
        objectName: "saintSearchInput"
        Layout.fillWidth: true
        placeholderText: page.ui.words("Search names, themes and lives…", "Tìm tên, chủ đề và tiểu sử…")
        onTextChanged: page.query = text
        Accessible.name: placeholderText
    }
    LLabel {
        text: page.filteredSaints.length + page.ui.words(" profiles · a growing, sourced collection", " hồ sơ · bộ sưu tập đang được bổ sung, có nguồn")
        color: page.ui.muted
        Layout.fillWidth: true
        wrapMode: Text.Wrap
    }
    GridLayout {
        Layout.fillWidth: true
        columns: width > 950 ? 3 : width > 650 ? 2 : 1
        rowSpacing: 18
        columnSpacing: 18
        Repeater {
            model: page.filteredSaints
            delegate: GlassPanel {
                required property var modelData
                Layout.fillWidth: true
                dark: page.ui.storeDark
                implicitHeight: cardBody.implicitHeight + 32
                ColumnLayout {
                    id: cardBody
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 12
                    Image {
                        visible: source.toString().length > 0
                        source: modelData.image
                        Layout.fillWidth: true
                        Layout.preferredHeight: 210
                        fillMode: Image.PreserveAspectFit
                        sourceSize.width: 600
                    }
                    Rectangle {
                        visible: !modelData.image
                        Layout.fillWidth: true
                        Layout.preferredHeight: 96
                        radius: 12
                        color: page.ui.storeDark ? "#253a3c" : "#e7efea"
                        LLabel {
                            anchors.centerIn: parent
                            text: modelData.name.split(" ").map(function (word) {
                                return word[0];
                            }).slice(0, 2).join("")
                            color: page.ui.ink
                            font.family: "Georgia"
                            font.pixelSize: 36
                            Accessible.name: page.ui.words("Name monogram", "Chữ viết tắt tên")
                        }
                    }
                    LLabel {
                        text: modelData.name
                        font.family: "Georgia"
                        font.pixelSize: 22
                        color: page.ui.ink
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    LLabel {
                        text: modelData.theme
                        color: page.ui.muted
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    LLabel {
                        text: page.ui.traditionName(modelData.tradition) + " · " + modelData.dates
                        color: page.ui.muted
                        font.pixelSize: 11
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    LButton {
                        objectName: "saintDiscover_" + modelData.id
                        text: page.ui.words("Discover the life", "Tìm hiểu cuộc đời")
                        onClicked: {
                            page.selected = modelData;
                            storyDialog.open();
                        }
                    }
                }
            }
        }
    }
    LLabel {
        visible: page.content.error.length > 0
        text: page.content.error
        color: "#ac5649"
        Layout.fillWidth: true
        wrapMode: Text.Wrap
    }
}
