import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: page
    required property var ui
    required property var controller
    readonly property var step: {
        controller.position;
        controller.selectedSet;
        return controller.current(ui.language);
    }
    property bool showMysteries: false
    property bool showSources: false
    spacing: 12
    function reveal(item) {
        if (!item || !readingScroll.contentItem || !readingScroll.contentItem.contentItem)
            return;
        Qt.callLater(function () {
            const viewport = readingScroll.contentItem;
            let ancestor = item;
            while (ancestor && ancestor !== viewport.contentItem)
                ancestor = ancestor.parent;
            if (!ancestor)
                return;
            const y = item.mapToItem(viewport.contentItem, 0, 0).y;
            if (y < viewport.contentY)
                viewport.contentY = y;
            else if (y + item.height > viewport.contentY + readingScroll.availableHeight)
                viewport.contentY = Math.min(viewport.contentHeight - readingScroll.availableHeight, y + item.height - readingScroll.availableHeight + 8);
        });
    }
    Connections {
        target: page.controller
        function onChanged() {
            if (readingScroll.contentItem)
                readingScroll.contentItem.contentY = 0;
        }
    }
    Connections {
        target: page.ui
        function onActiveFocusItemChanged() {
            if (page.visible)
                page.reveal(page.ui.activeFocusItem);
        }
    }
    LDialog {
        id: restartDialog
        objectName: "rosaryRestartDialog"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(440, page.ui.width - 48)
        title: page.ui.words("Begin this set again?", "Bắt đầu lại nhóm này?")
        standardButtons: Dialog.Cancel
        LLabel {
            width: parent.width
            wrapMode: Text.Wrap
            color: page.ui.ink
            text: page.ui.words("Only this set returns to the opening prayer. The other sets keep their places.", "Chỉ nhóm này trở về kinh mở đầu. Các nhóm khác giữ nguyên vị trí.")
        }
        footer: Flow {
            padding: 12
            spacing: 8
            LButton {
                text: page.ui.words("Keep my place", "Giữ vị trí")
                onClicked: restartDialog.close()
            }
            LButton {
                objectName: "confirmRosaryRestart"
                text: page.ui.words("Begin again", "Bắt đầu lại")
                onClicked: {
                    page.controller.restart();
                    restartDialog.close();
                }
            }
        }
    }
    GlassPanel {
        Layout.fillWidth: true
        dark: page.ui.storeDark
        implicitHeight: introduction.implicitHeight + 32
        ColumnLayout {
            id: introduction
            anchors.fill: parent
            anchors.margins: 16
            spacing: 8
            LCombo {
                id: setPicker
                objectName: "rosarySetPicker"
                Layout.fillWidth: true
                model: page.controller.sets(page.ui.language)
                textRole: "title"
                valueRole: "id"
                function syncSelection() {
                    if (count > 0)
                        currentIndex = indexOfValue(page.controller.selectedSet);
                }
                Component.onCompleted: Qt.callLater(syncSelection)
                onModelChanged: Qt.callLater(syncSelection)
                onCountChanged: Qt.callLater(syncSelection)
                Connections {
                    target: page.controller
                    function onChanged() {
                        setPicker.syncSelection();
                    }
                }
                Accessible.name: page.ui.words("Mystery set", "Nhóm mầu nhiệm")
                onActivated: page.controller.selectSet(currentValue)
            }
            LLabel {
                objectName: "rosaryProgressLabel"
                text: page.controller.complete ? page.ui.words("Five decades completed", "Đã đi hết năm chục kinh") : page.step.decade >= 0 ? page.ui.words("DECADE ", "CHỤC KINH ") + (page.step.decade + 1) + " / 5" : page.controller.position < 7 ? page.ui.words("OPENING", "MỞ ĐẦU") : page.ui.words("CLOSING", "KẾT THÚC")
                color: page.ui.accent
                font.bold: true
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
            Flow {
                Layout.fillWidth: true
                spacing: 10
                LButton {
                    objectName: "rosaryPrevious"
                    text: page.ui.words("Back", "Trước")
                    enabled: page.controller.position > 0 && !page.controller.error
                    onClicked: page.controller.previous()
                }
                LButton {
                    objectName: "rosaryNext"
                    text: page.controller.position >= 73 ? page.ui.words("Finish", "Kết thúc") : page.ui.words("Continue", "Tiếp tục")
                    highlighted: true
                    enabled: !page.controller.complete && !page.controller.error
                    onClicked: page.controller.advance()
                }
                LButton {
                    objectName: "rosaryRestart"
                    text: page.ui.words("Begin again…", "Bắt đầu lại…")
                    flat: true
                    enabled: page.controller.position > 0 && !page.controller.error
                    onClicked: restartDialog.open()
                }
            }
        }
    }
    ScrollView {
        id: readingScroll
        objectName: "rosaryReadingScroll"
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        contentWidth: availableWidth
        focusPolicy: Qt.StrongFocus
        Accessible.name: page.ui.words("Prayer text and sources", "Lời kinh và nguồn")
        ColumnLayout {
            width: readingScroll.availableWidth
            spacing: 16
            GlassPanel {
                Layout.fillWidth: true
                dark: page.ui.storeDark
                implicitHeight: prayer.implicitHeight + 40
                ColumnLayout {
                    id: prayer
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 12
                    LLabel {
                        visible: page.controller.error.length > 0
                        text: page.controller.error
                        color: page.ui.ink
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                    }
                    LLabel {
                        objectName: "rosaryStepTitle"
                        text: page.step.title || ""
                        font.family: "Georgia"
                        font.pixelSize: page.ui.font.pixelSize >= 17 ? 28 : 25
                        color: page.ui.ink
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                        Accessible.role: Accessible.Heading
                    }
                    LLabel {
                        visible: page.step.bead > 0
                        text: page.ui.words("Hail Mary ", "Kinh Kính Mừng ") + page.step.bead + (page.step.decade >= 0 ? " / 10" : " / 3")
                        color: page.ui.accent
                        font.bold: true
                        Layout.fillWidth: true
                    }
                    Row {
                        visible: page.step.prayerId === "hail"
                        spacing: 8
                        Accessible.ignored: true
                        Repeater {
                            model: page.step.decade >= 0 ? 10 : 3
                            Rectangle {
                                required property int index
                                width: 13
                                height: 13
                                radius: 7
                                color: index < page.step.bead ? page.ui.accent : "transparent"
                                border.width: index === page.step.bead - 1 ? 2 : 1
                                border.color: page.ui.accent
                            }
                        }
                    }
                    LLabel {
                        visible: !!page.step.body
                        text: page.ui.words("ENGLISH · HISTORICAL PRAYER TEXT", "TIẾNG ANH · BẢN KINH LỊCH SỬ")
                        color: page.ui.accent
                        font.pixelSize: 11
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    LLabel {
                        objectName: "rosaryPrayerText"
                        text: page.step.body || ""
                        color: page.ui.ink
                        font.family: "Georgia"
                        font.pixelSize: Math.max(21, page.ui.font.pixelSize + 5)
                        lineHeight: 1.45
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    LLabel {
                        visible: !!page.step.mystery && page.step.prayerId !== "meditation"
                        text: page.step.mystery || ""
                        color: page.ui.muted
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    LLabel {
                        text: page.step.reference || ""
                        visible: text.length > 0
                        color: page.ui.accent
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    LLabel {
                        text: page.step.instruction || ""
                        color: page.ui.muted
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    LButton {
                        objectName: "rosarySourceBook"
                        visible: !!page.step.pdfPage
                        text: page.ui.words("Read in the source book", "Xem trong sách nguồn")
                        onClicked: page.ui.openRosarySource(page.step.pdfPage)
                    }
                }
            }
            LButton {
                text: page.showMysteries ? page.ui.words("Hide mysteries", "Ẩn các mầu nhiệm") : page.ui.words("Choose a decade…", "Chọn chục kinh…")
                onClicked: page.showMysteries = !page.showMysteries
            }
            ColumnLayout {
                visible: page.showMysteries
                Layout.fillWidth: true
                Repeater {
                    model: {
                        page.controller.selectedSet;
                        return page.controller.mysteries(page.ui.language);
                    }
                    LButton {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        text: (index + 1) + ". " + modelData.title
                        Accessible.name: text
                        highlighted: page.step.decade === index
                        onClicked: {
                            page.controller.goToDecade(index);
                            page.showMysteries = false;
                        }
                    }
                }
            }
            LButton {
                text: page.showSources ? page.ui.words("Hide sources", "Ẩn nguồn") : page.ui.words("About this guide & sources", "Nguồn và cách dùng hướng dẫn")
                flat: true
                onClicked: page.showSources = !page.showSources
            }
            GlassPanel {
                visible: page.showSources
                Layout.fillWidth: true
                dark: page.ui.storeDark
                implicitHeight: sources.implicitHeight + 40
                ColumnLayout {
                    id: sources
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 12
                    LLabel {
                        text: page.ui.words("The weekday suggestion is a flexible custom. Choose any set; seasonal and local practices can differ.", "Gợi ý theo thứ là thông lệ linh hoạt. Bạn có thể chọn nhóm khác; thực hành theo mùa và địa phương có thể khác nhau.")
                        color: page.ui.muted
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    LButton {
                        text: page.ui.words("Use today's suggestion", "Dùng gợi ý hôm nay")
                        onClicked: page.controller.selectSet(page.controller.suggestion())
                    }
                    LLabel {
                        text: page.ui.words("Traditional English prayers are transcribed from A Manual of Prayers (1888), PDF pages 45–48 and 91–92. This historical wording is public domain in the United States per the source record; rights elsewhere need local review. Guidance and reflection prompts are Lumen editorial text. No approved Vietnamese prayer translation is bundled in this guide yet. You may pray using your own community's wording.", "Bản kinh tiếng Anh được chép từ A Manual of Prayers (1888), trang PDF 45–48 và 91–92. Theo nguồn, bản lịch sử này thuộc phạm vi công cộng tại Hoa Kỳ; nơi khác cần kiểm tra quyền địa phương. Hướng dẫn và gợi ý suy niệm do Lumen biên soạn. Hướng dẫn này chưa kèm bản dịch kinh tiếng Việt đã được duyệt. Bạn có thể đọc theo bản kinh của cộng đoàn mình.")
                        color: page.ui.muted
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    LLabel {
                        text: page.ui.words("The sequence follows a common Catholic practice. Optional invocations and concluding collects vary by community; use your prayer book for those additions. These are not liturgical readings or a diocesan calendar.", "Trình tự theo một thực hành Công giáo thông dụng. Lời nguyện thêm và lời nguyện kết có thể khác theo cộng đoàn; dùng sách kinh của bạn cho những phần này. Đây không phải bài đọc phụng vụ hay lịch giáo phận.")
                        color: page.ui.muted
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    LButton {
                        text: page.ui.words("USCCB · how to pray", "USCCB · hướng dẫn")
                        onClicked: page.ui.openWebSource("https://www.usccb.org/how-to-pray-the-rosary")
                    }
                    LButton {
                        text: page.ui.words("Vatican · mysteries", "Vatican · các mầu nhiệm")
                        onClicked: page.ui.openWebSource("https://www.vatican.va/special/rosary/documents/misteri_en.html")
                    }
                }
            }
        }
    }
}
