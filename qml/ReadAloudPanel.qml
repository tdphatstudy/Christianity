import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: panel
    required property var ui
    required property var library
    required property var controller
    property string pendingText: ""
    property bool completed: false
    // Continuing to the next page applies to whole-page reading, not to a selection.
    property bool wholePage: true
    property bool autoContinue: true
    property bool turningPage: false
    readonly property var voiceChoices: controller.voiceChoices
    readonly property bool dialogOpen: config.visible
    implicitHeight: player.visible ? player.implicitHeight : 0
    function voiceName(voice) {
        return ui.vi ? (voice.labelVi || voice.label) : (voice.labelEn || voice.label);
    }
    function open(text) {
        const target = text === undefined ? library.selectionPageText : text;
        if (controller.active && pendingText !== target)
            controller.stop();
        if (pendingText !== target)
            completed = false;
        wholePage = text === undefined;
        pendingText = target;
        controller.prepareLanguage(library.documentLanguage);
        config.open();
        // Load the voice model now, so that the first sentence starts sooner.
        controller.warmUp();
    }
    function cancel() {
        if (turningPage)
            return;
        controller.stop();
        completed = false;
        config.close();
    }
    function readFollowingPage() {
        if (!panel.visible || controller.active)
            return;
        turningPage = true;
        library.pageNumber++;
        turningPage = false;
        pendingText = library.selectionPageText;
        controller.continueWith(pendingText);
    }
    GlassPanel {
        id: player
        width: parent.width
        visible: panel.controller.active || panel.completed || panel.controller.error.length > 0
        dark: panel.ui.storeDark
        implicitHeight: playerContent.implicitHeight + 24
        ColumnLayout {
            id: playerContent
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8
            LLabel {
                text: panel.controller.error || (panel.completed ? panel.ui.words("Finished reading this passage", "Đã đọc xong đoạn này") : panel.controller.currentText)
                textFormat: Text.PlainText
                color: panel.ui.ink
                maximumLineCount: 2
                elide: Text.ElideRight
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                LButton {
                    objectName: "pauseSpeechButton"
                    highlighted: true
                    text: panel.controller.paused ? panel.ui.words("Resume", "Tiếp tục") : panel.ui.words("Pause", "Tạm dừng")
                    enabled: panel.controller.active && panel.controller.canPause
                    onClicked: panel.controller.pauseResume()
                }
                LButton {
                    objectName: "stopSpeechButton"
                    text: panel.ui.words("Stop", "Dừng")
                    onClicked: {
                        panel.controller.stop();
                        panel.completed = false;
                    }
                }
                LButton {
                    text: "‹"
                    width: 42
                    implicitWidth: 42
                    enabled: panel.controller.active && panel.controller.segmentIndex > 0
                    Accessible.name: panel.ui.words("Previous passage", "Đoạn trước")
                    onClicked: panel.controller.previous()
                }
                LButton {
                    text: "›"
                    width: 42
                    implicitWidth: 42
                    enabled: panel.controller.active && panel.controller.segmentIndex + 1 < panel.controller.segmentCount
                    Accessible.name: panel.ui.words("Next passage", "Đoạn tiếp")
                    onClicked: panel.controller.next()
                }
                LButton {
                    text: panel.ui.words("Voice & speed", "Giọng & tốc độ")
                    flat: true
                    onClicked: config.open()
                }
                BusyIndicator {
                    visible: panel.controller.preparing
                    running: visible
                    width: 42
                    height: 42
                }
                LLabel {
                    visible: panel.controller.active
                    text: panel.controller.preparing ? panel.ui.words("Preparing voice…", "Đang chuẩn bị giọng…") : panel.ui.words("Passage ", "Đoạn ") + (panel.controller.segmentIndex + 1) + " / " + panel.controller.segmentCount
                    color: panel.ui.muted
                    height: 42
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }
    Connections {
        target: panel.controller
        function onFinished() {
            // Other pages share this narrator; only react while the book is on screen.
            if (!panel.visible)
                return;
            if (panel.autoContinue && panel.wholePage && panel.library.pageNumber < panel.library.pageCount - 1)
                Qt.callLater(panel.readFollowingPage);
            else
                panel.completed = true;
        }
    }
    LDialog {
        id: config
        objectName: "readAloudDialog"
        anchors.centerIn: parent
        title: panel.wholePage ? panel.ui.words("Listen to this page", "Nghe đọc trang này") : panel.ui.words("Listen to this passage", "Nghe đọc đoạn này")
        width: Math.min(570, panel.ui.width - 48)
        height: Math.min(640, panel.ui.height - 48)
        property bool advanced: false
        onClosed: if (panel.controller.previewing)
            panel.controller.stop()
        function reveal(item) {
            Qt.callLater(function () {
                if (!config.visible || !item.activeFocus)
                    return;
                const viewport = controlsScroll.contentItem;
                const position = item.mapToItem(form, 0, 0);
                const height = controlsScroll.availableHeight;
                let target = viewport.contentY;
                if (position.y < target)
                    target = position.y;
                else if (position.y + item.height > target + height)
                    target = position.y + item.height - height + 8;
                viewport.contentY = Math.max(0, Math.min(Math.max(0, viewport.contentHeight - height), target));
            });
        }
        ScrollView {
            id: controlsScroll
            objectName: "readAloudScroll"
            anchors.fill: parent
            contentWidth: availableWidth
            clip: true
            rightPadding: 14
            ScrollBar.vertical: ScrollBar {
                parent: controlsScroll
                x: controlsScroll.width - width
                height: controlsScroll.availableHeight
                policy: form.implicitHeight > controlsScroll.availableHeight ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
            }
            ColumnLayout {
                id: form
                width: controlsScroll.availableWidth
                spacing: 12
                LLabel {
                    text: panel.ui.words("Voice", "Giọng đọc") + " · " + panel.library.documentLanguage
                    color: panel.ui.ink
                    font.bold: true
                }
                ColumnLayout {
                    objectName: "speechVoiceSelector"
                    visible: panel.voiceChoices.length <= 4
                    Layout.fillWidth: true
                    spacing: 6
                    Repeater {
                        model: panel.voiceChoices.length <= 4 ? panel.voiceChoices : []
                        LButton {
                            required property var modelData
                            Layout.fillWidth: true
                            leading: true
                            text: (highlighted ? "●  " : "○  ") + panel.voiceName(modelData)
                            Accessible.name: panel.voiceName(modelData)
                            highlighted: modelData.backendIndex === panel.controller.voiceIndex
                            enabled: !panel.controller.active || panel.controller.previewing
                            onClicked: {
                                panel.controller.voiceIndex = modelData.backendIndex;
                                panel.controller.warmUp();
                            }
                            onActiveFocusChanged: if (activeFocus)
                                config.reveal(this)
                        }
                    }
                }
                LCombo {
                    id: voicePicker
                    // Many operating system voices do not fit as buttons.
                    visible: panel.voiceChoices.length > 4
                    Layout.fillWidth: true
                    model: panel.voiceChoices.map(voice => panel.voiceName(voice))
                    currentIndex: panel.voiceChoices.findIndex(voice => voice.backendIndex === panel.controller.voiceIndex)
                    displayText: currentIndex < 0 ? panel.ui.words("Choose an installed voice", "Chọn giọng đã cài") : currentText
                    enabled: panel.controller.available && !panel.controller.active
                    onActivated: panel.controller.voiceIndex = panel.voiceChoices[currentIndex].backendIndex
                    Accessible.name: panel.ui.words("Installed reading voice", "Giọng đọc đã cài")
                    onActiveFocusChanged: if (activeFocus)
                        config.reveal(this)
                }
                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    LButton {
                        objectName: "previewSpeechButton"
                        text: panel.controller.previewing ? panel.ui.words("Stop sample", "Dừng nghe thử") : panel.ui.words("Try this voice", "Nghe thử giọng")
                        enabled: panel.controller.canRead && panel.pendingText.trim().length > 0 && (!panel.controller.active || panel.controller.previewing)
                        onClicked: {
                            if (panel.controller.previewing)
                                panel.controller.stop();
                            else
                                panel.controller.preview(panel.pendingText);
                        }
                        onActiveFocusChanged: if (activeFocus)
                            config.reveal(this)
                    }
                    BusyIndicator {
                        visible: panel.controller.preparing
                        running: visible
                        width: 42
                        height: 42
                    }
                    LLabel {
                        visible: panel.controller.preparing
                        text: panel.ui.words("Preparing voice…", "Đang chuẩn bị giọng…")
                        color: panel.ui.muted
                        height: 42
                        verticalAlignment: Text.AlignVCenter
                    }
                }
                LLabel {
                    text: panel.ui.words("Reading pace", "Nhịp đọc")
                    color: panel.ui.ink
                    font.bold: true
                }
                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    Repeater {
                        model: [
                            {
                                label: panel.ui.words("Calm", "Thong thả"),
                                rate: -0.25
                            },
                            {
                                label: panel.ui.words("Steady", "Vừa phải"),
                                rate: 0
                            },
                            {
                                label: panel.ui.words("Brisk", "Nhanh hơn"),
                                rate: 0.2
                            }
                        ]
                        LButton {
                            required property var modelData
                            text: modelData.label
                            highlighted: Math.abs(panel.controller.rate - modelData.rate) < 0.025
                            onClicked: panel.controller.rate = modelData.rate
                            onActiveFocusChanged: if (activeFocus)
                                config.reveal(this)
                        }
                    }
                }
                LCheck {
                    objectName: "speechAutoContinue"
                    visible: panel.wholePage
                    Layout.fillWidth: true
                    text: panel.ui.words("Continue to the following pages", "Tự đọc tiếp các trang sau")
                    checked: panel.autoContinue
                    onToggled: panel.autoContinue = checked
                    onActiveFocusChanged: if (activeFocus)
                        config.reveal(this)
                }
                LLabel {
                    visible: !panel.controller.languageMatched
                    text: !panel.controller.available ? panel.ui.words("No system voice is available. Install a voice in your operating system, then reopen Lumen.", "Chưa có giọng đọc khả dụng. Cài giọng trong hệ điều hành rồi mở lại Lumen.") : panel.ui.words("No matching voice is selected for this book. Install the book's language, or explicitly choose another installed voice; pronunciation will differ.", "Chưa chọn giọng đúng ngôn ngữ sách. Hãy cài giọng phù hợp, hoặc chủ động chọn giọng khác; phát âm sẽ khác.")
                    color: panel.ui.muted
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                LLabel {
                    visible: panel.pendingText.trim().length === 0 || panel.controller.error.length > 0
                    text: panel.controller.error || panel.ui.words("This page has no text layer. Image-only scans need OCR before they can be read aloud.", "Trang này chưa có lớp chữ. Trang chỉ có ảnh cần OCR để đọc thành tiếng.")
                    color: panel.ui.storeDark ? "#ffc2b7" : "#a34e45"
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                LButton {
                    objectName: "speechAdvancedButton"
                    flat: true
                    text: config.advanced ? panel.ui.words("Fewer options ▲", "Ẩn bớt ▲") : panel.ui.words("More options ▼", "Tùy chọn thêm ▼")
                    onClicked: config.advanced = !config.advanced
                    onActiveFocusChanged: if (activeFocus)
                        config.reveal(this)
                }
                ColumnLayout {
                    visible: config.advanced
                    Layout.fillWidth: true
                    spacing: 12
                    LLabel {
                        text: panel.ui.words("Fine speed · slower to faster", "Chỉnh tốc độ · chậm đến nhanh")
                        color: panel.ui.ink
                    }
                    LSlider {
                        objectName: "speechRateSlider"
                        Layout.fillWidth: true
                        from: -.6
                        to: .6
                        stepSize: .05
                        value: panel.controller.rate
                        onMoved: panel.controller.rate = value
                        Accessible.name: panel.ui.words("Reading speed", "Tốc độ đọc")
                        onActiveFocusChanged: if (activeFocus)
                            config.reveal(this)
                    }
                    LLabel {
                        text: panel.ui.words("Volume", "Âm lượng") + " · " + Math.round(panel.controller.volume * 100) + "%"
                        color: panel.ui.ink
                    }
                    LSlider {
                        Layout.fillWidth: true
                        from: 0
                        to: 1
                        stepSize: .05
                        value: panel.controller.volume
                        onMoved: panel.controller.volume = value
                        Accessible.name: panel.ui.words("Speech volume", "Âm lượng đọc")
                        onActiveFocusChanged: if (activeFocus)
                            config.reveal(this)
                    }
                    LLabel {
                        text: panel.ui.words("Stop after", "Tự dừng sau")
                        color: panel.ui.ink
                    }
                    LCombo {
                        objectName: "speechSleepSelector"
                        Layout.fillWidth: true
                        model: panel.ui.vi ? ["Không hẹn giờ", "5 phút", "15 phút", "30 phút"] : ["No timer", "5 minutes", "15 minutes", "30 minutes"]
                        currentIndex: [0, 5, 15, 30].indexOf(panel.controller.sleepMinutes)
                        onActivated: panel.controller.sleepMinutes = [0, 5, 15, 30][currentIndex]
                        Accessible.name: panel.ui.words("Sleep timer", "Hẹn giờ dừng đọc")
                        onActiveFocusChanged: if (activeFocus)
                            config.reveal(this)
                    }
                    LButton {
                        text: panel.ui.words("Review / correct reading text", "Xem / sửa bản chữ sẽ đọc")
                        onClicked: {
                            readingDraft.text = panel.controller.cleanText(panel.pendingText);
                            draftDialog.open();
                        }
                        onActiveFocusChanged: if (activeFocus)
                            config.reveal(this)
                    }
                    LLabel {
                        text: panel.ui.words("Synthetic voice, created on this device. ", "Giọng tổng hợp, tạo ngay trên máy. ") + (panel.controller.voiceIndex >= 0 ? (panel.controller.voices[panel.controller.voiceIndex].rights || "") : "")
                        color: panel.ui.muted
                        font.pixelSize: 12
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                }
            }
        }
        footer: Item {
            implicitHeight: buttons.implicitHeight + 24
            RowLayout {
                id: buttons
                anchors.fill: parent
                anchors.margins: 12
                Item {
                    Layout.fillWidth: true
                }
                LButton {
                    text: panel.ui.words("Close", "Đóng")
                    onClicked: config.close()
                }
                LButton {
                    objectName: "startSpeechButton"
                    text: panel.controller.active && !panel.controller.previewing ? panel.ui.words("Back to reader", "Trở lại sách") : panel.ui.words("Read aloud", "Đọc thành tiếng")
                    highlighted: true
                    enabled: panel.controller.canRead && panel.pendingText.trim().length > 0
                    onClicked: {
                        if (panel.controller.active && !panel.controller.previewing) {
                            config.close();
                            return;
                        }
                        panel.completed = false;
                        if (panel.controller.read(panel.pendingText))
                            config.close();
                    }
                }
            }
        }
    }
    LDialog {
        id: draftDialog
        anchors.centerIn: parent
        width: Math.min(680, panel.ui.width - 48)
        height: Math.min(640, panel.ui.height - 48)
        title: panel.ui.words("Reading copy · PDF stays unchanged", "Bản đọc · không đổi PDF gốc")
        standardButtons: Dialog.Save | Dialog.Cancel
        onAccepted: {
            if (panel.controller.active)
                panel.controller.stop();
            panel.pendingText = readingDraft.text;
            // An edited copy belongs to this page only.
            panel.wholePage = false;
        }
        ScrollView {
            anchors.fill: parent
            contentWidth: availableWidth
            LTextArea {
                id: readingDraft
                textFormat: TextEdit.PlainText
                wrapMode: TextEdit.Wrap
                selectByMouse: true
            }
        }
    }
}
