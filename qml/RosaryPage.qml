import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: page
    required property var ui
    required property var controller
    required property var speech
    readonly property var step: {
        controller.position;
        controller.selectedSet;
        return controller.current(ui.language);
    }
    // Read-along says the shown prayer, then moves to the next one.
    property bool listening: false
    property bool showMysteries: false
    property bool showSources: false
    spacing: 12
    function speakStep() {
        if (!listening || !visible)
            return;
        const now = controller.current(ui.language);
        if (!now.spoken) {
            stopListening();
            return;
        }
        speech.prepareLanguage(now.textLanguage);
        if (!speech.continueWith(now.spoken)) {
            listening = false;
            return;
        }
        const following = controller.upcoming(ui.language);
        if (following.spoken && following.textLanguage === now.textLanguage)
            speech.setUpcoming(following.spoken);
    }
    function startListening() {
        listening = true;
        speakStep();
    }
    function stopListening() {
        if (!listening)
            return;
        listening = false;
        speech.stop();
    }
    onVisibleChanged: if (!visible)
        stopListening()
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
            if (page.listening)
                Qt.callLater(page.speakStep);
        }
    }
    Connections {
        target: page.speech
        function onFinished() {
            if (!page.listening)
                return;
            if (page.controller.complete)
                page.listening = false;
            else
                Qt.callLater(function () {
                    if (page.listening)
                        page.controller.advance();
                });
        }
        function onTimedOut() {
            page.listening = false;
        }
        function onChanged() {
            if (page.listening && page.speech.error.length > 0)
                page.listening = false;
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
                    page.stopListening();
                    page.controller.restart();
                    restartDialog.close();
                }
            }
        }
    }
    GlassPanel {
        Layout.fillWidth: true
        dark: page.ui.storeDark
        implicitHeight: introduction.implicitHeight + 28
        ColumnLayout {
            id: introduction
            anchors.fill: parent
            anchors.margins: 14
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
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                LLabel {
                    objectName: "rosaryProgressLabel"
                    text: page.controller.complete ? page.ui.words("Five decades completed", "Đã đi hết năm chục kinh") : page.step.decade >= 0 ? page.ui.words("DECADE ", "CHỤC KINH ") + (page.step.decade + 1) + " / 5" : page.controller.position < 7 ? page.ui.words("OPENING", "MỞ ĐẦU") : page.ui.words("CLOSING", "KẾT THÚC")
                    color: page.ui.accent
                    font.bold: true
                }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 5
                    radius: 3
                    color: page.ui.storeDark ? "#3a4c60" : "#dce4ed"
                    Accessible.ignored: true
                    Rectangle {
                        height: parent.height
                        width: parent.width * Math.min(1, page.controller.position / 74)
                        radius: 3
                        color: page.ui.accent
                    }
                }
            }
            Flow {
                Layout.fillWidth: true
                spacing: 8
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
                    objectName: "rosaryListen"
                    text: page.listening ? page.ui.words("Stop voice", "Dừng đọc") : page.ui.words("Pray with voice", "Đọc cùng tôi")
                    checkable: true
                    checked: page.listening
                    highlighted: page.listening
                    enabled: !page.controller.error
                    onClicked: page.listening ? page.stopListening() : page.startListening()
                }
                LButton {
                    objectName: "rosaryRestart"
                    text: page.ui.words("Restart…", "Làm lại…")
                    flat: true
                    enabled: page.controller.position > 0 && !page.controller.error
                    onClicked: restartDialog.open()
                }
            }
            LLabel {
                visible: text.length > 0
                text: page.speech.error.length > 0 ? page.speech.error : page.listening && page.speech.preparing ? page.ui.words("Preparing voice…", "Đang chuẩn bị giọng đọc…") : ""
                color: page.ui.muted
                wrapMode: Text.Wrap
                Layout.fillWidth: true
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
                        visible: !!page.step.body && page.step.textLanguage === "en"
                        text: page.ui.words("ENGLISH · HISTORICAL PRAYER TEXT", "TIẾNG ANH · BẢN KINH LỊCH SỬ")
                        color: page.ui.accent
                        font.pixelSize: 11
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    LLabel {
                        objectName: "rosaryPrayerText"
                        text: page.step.body || ""
                        visible: text.length > 0
                        color: page.ui.ink
                        font.family: "Georgia"
                        font.pixelSize: Math.max(21, page.ui.font.pixelSize + 5)
                        lineHeight: 1.45
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    LLabel {
                        visible: !!page.step.optional
                        text: "Lời nguyện thêm, tùy cộng đoàn:\n" + (page.step.optional || "")
                        color: page.ui.ink
                        font.family: "Georgia"
                        font.pixelSize: Math.max(18, page.ui.font.pixelSize + 2)
                        lineHeight: 1.35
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
                        // The 1888 book is the source of the English wording only.
                        visible: !!page.step.pdfPage && page.step.textLanguage === "en"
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
                        leading: true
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
                        text: page.ui.words("Traditional English prayers are transcribed from A Manual of Prayers (1888), PDF pages 45–48 and 91–92. This historical wording is public domain in the United States per the source record; rights elsewhere need local review. Guidance and reflection prompts are Lumen editorial text.", "Lời kinh tiếng Việt là bản kinh truyền thống, chép từ trang “Kinh đọc thường ngày” của Cộng đoàn Công giáo Việt Nam tại Sydney, và đang chờ người có thẩm quyền mục vụ duyệt. Mỗi giáo phận, cộng đoàn có thể đọc khác đôi chữ. Hướng dẫn và gợi ý suy niệm do Lumen biên soạn.")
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
                        visible: page.ui.vi
                        text: "Nguồn lời kinh tiếng Việt"
                        onClicked: page.ui.openWebSource("http://www.vietcatholicsydney.net/kinhdocthuongngay.php")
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
