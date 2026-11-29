import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: reader
    required property var ui
    required property var library
    property bool toolsExpanded: false
    property bool searchExpanded: false
    signal noteRequested
    function showReadAloudSettings() {
        listenPanel.open();
    }
    readonly property bool pageReady: pdfImage.readyPageKey === pdfImage.requestedPageKey && pdfImage.readyPageKey.length > 0 && pdfImage.status !== Image.Error
    readonly property bool annotationDialogOpen: highlightEditor.visible || textDialog.visible || savedDialog.visible || removeDialog.visible || navigator.visible || listenPanel.dialogOpen
    onVisibleChanged: if (!visible && reader.ui && reader.ui.speechController)
        reader.ui.speechController.stop()
    spacing: 12

    GlassPanel {
        dark: reader.ui.storeDark
        Layout.fillWidth: true
        implicitHeight: toolbarStack.height + 18
        Column {
            id: toolbarStack
            x: 9
            y: 9
            width: parent.width - 18
            spacing: 8
            Flow {
                id: toolbar
                width: parent.width
                spacing: 8
                // One group for moving between pages, so it never splits across rows.
                Row {
                    spacing: 6
                    LButton {
                        text: "‹"
                        width: 44
                        implicitWidth: 44
                        implicitHeight: 44
                        enabled: reader.library.pageNumber > 0
                        Accessible.name: reader.ui.words("Previous page", "Trang trước")
                        onClicked: reader.library.pageNumber--
                    }
                    LField {
                        id: pageSelector
                        objectName: "pageNumberField"
                        width: 70
                        horizontalAlignment: TextInput.AlignHCenter
                        inputMethodHints: Qt.ImhDigitsOnly
                        validator: IntValidator {
                            bottom: 1
                            top: Math.max(1, reader.library.pageCount)
                        }
                        function sync() {
                            text = reader.library.pageNumber + 1;
                        }
                        Component.onCompleted: sync()
                        onAccepted: {
                            reader.library.pageNumber = parseInt(text) - 1;
                            // Give the arrow keys back to page turning.
                            focus = false;
                        }
                        onActiveFocusChanged: if (activeFocus)
                            selectAll()
                        else
                            sync()
                        Accessible.name: reader.ui.words("Page number", "Số trang")
                    }
                    LLabel {
                        text: "/ " + reader.library.pageCount
                        color: reader.ui.muted
                        height: 44
                        verticalAlignment: Text.AlignVCenter
                    }
                    LButton {
                        objectName: "nextPage"
                        text: "›"
                        width: 44
                        implicitWidth: 44
                        implicitHeight: 44
                        enabled: reader.library.pageNumber < reader.library.pageCount - 1
                        Accessible.name: reader.ui.words("Next page", "Trang kế tiếp")
                        onClicked: reader.library.pageNumber++
                    }
                }
                LButton {
                    objectName: "readAloudButton"
                    text: reader.ui.words("Listen", "Nghe đọc")
                    highlighted: true
                    onClicked: listenPanel.open()
                }
                LButton {
                    objectName: "pageBookmarkButton"
                    text: reader.library.pageBookmarked ? reader.ui.words("Bookmarked", "Đã đánh dấu") : reader.ui.words("Bookmark", "Đánh dấu")
                    checkable: true
                    checked: reader.library.pageBookmarked
                    highlighted: checked
                    onClicked: reader.library.toggleBookmark()
                }
                LButton {
                    text: reader.ui.words("Note", "Ghi chú")
                    visible: !reader.ui.compact || reader.toolsExpanded
                    onClicked: reader.noteRequested()
                }
                LButton {
                    text: reader.ui.words("Find", "Tìm")
                    onClicked: {
                        reader.searchExpanded = !reader.searchExpanded;
                        if (reader.searchExpanded)
                            Qt.callLater(() => search.forceActiveFocus());
                    }
                }
                LButton {
                    objectName: "focusReadingButton"
                    text: reader.ui.words("Focus", "Tập trung")
                    checkable: true
                    checked: reader.ui.focusReading
                    highlighted: checked
                    onClicked: reader.ui.focusReading = checked
                }
                LButton {
                    objectName: "readerToolsToggle"
                    text: reader.ui.words("Tools", "Công cụ") + (checked ? " ▲" : " ▼")
                    checkable: true
                    checked: reader.toolsExpanded
                    onClicked: reader.toolsExpanded = checked
                }
            }
            Flow {
                visible: reader.toolsExpanded
                width: parent.width
                spacing: 8
                LButton {
                    objectName: "contentsButton"
                    text: reader.ui.words("Contents & saved pages", "Mục lục & trang lưu")
                    onClicked: navigator.open()
                }
                LButton {
                    objectName: "selectPdfTextButton"
                    text: reader.ui.words("Select text", "Chọn chữ")
                    checkable: true
                    checked: highlights.selecting
                    highlighted: checked
                    onClicked: {
                        highlights.selecting = checked;
                        highlights.clear();
                    }
                }
                LButton {
                    objectName: "pdfTextViewButton"
                    text: reader.ui.words("Text view", "Bản chữ")
                    onClicked: textDialog.open()
                }
                LButton {
                    text: reader.ui.words("Highlights", "Đã tô sáng") + " (" + reader.library.pageHighlights.length + ")"
                    onClicked: savedDialog.open()
                }
                Row {
                    spacing: 6
                    LButton {
                        text: "−"
                        width: 44
                        implicitWidth: 44
                        implicitHeight: 44
                        Accessible.name: reader.ui.words("Zoom out", "Thu nhỏ")
                        onClicked: reader.ui.zoom = Math.max(.5, reader.ui.zoom - .25)
                    }
                    LButton {
                        text: Math.round(reader.ui.zoom * 100) + "%"
                        width: 80
                        implicitWidth: 80
                        implicitHeight: 44
                        Accessible.name: reader.ui.words("Reset zoom for the selected fit mode", "Đặt lại phóng to theo chế độ vừa trang")
                        onClicked: reader.ui.zoom = 1
                    }
                    LButton {
                        text: "+"
                        width: 44
                        implicitWidth: 44
                        implicitHeight: 44
                        Accessible.name: reader.ui.words("Zoom in", "Phóng to")
                        onClicked: reader.ui.zoom = Math.min(3, reader.ui.zoom + .25)
                    }
                }
                LCombo {
                    objectName: "pageFitSelector"
                    implicitWidth: 160
                    model: reader.ui.vi ? ["Vừa trang", "Vừa ngang"] : ["Whole page", "Page width"]
                    currentIndex: reader.ui.readerFit === "page" ? 0 : 1
                    onActivated: {
                        reader.ui.setReaderFit(currentIndex === 0 ? "page" : "width");
                        reader.ui.zoom = 1;
                    }
                    Accessible.name: reader.ui.words("Page fitting mode", "Chế độ vừa trang")
                }
            }
        }
    }
    RowLayout {
        visible: reader.searchExpanded
        Layout.fillWidth: true
        LField {
            id: search
            Layout.fillWidth: true
            placeholderText: reader.ui.words("Search text in this PDF…", "Tìm văn bản trong PDF…")
            enabled: !reader.library.searching
            onAccepted: reader.library.findText(text)
        }
        LButton {
            text: reader.library.searching ? reader.ui.words("Cancel search", "Hủy tìm kiếm") : reader.ui.tr("Search")
            onClicked: reader.library.searching ? reader.library.cancelSearch() : reader.library.findText(search.text)
        }
    }
    LLabel {
        visible: highlights.selecting || highlights.feedback.length > 0
        text: highlights.feedback === "unavailable" ? reader.ui.words("No selectable text here. Try Text view. Image-only pages require OCR.", "Không chọn được chữ ở đây. Hãy thử Bản chữ. Trang chỉ có ảnh cần OCR.") : reader.ui.words("Drag from the first letter to the last. Scroll with the wheel; turn Select text off to drag the page.", "Kéo từ chữ đầu đến chữ cuối. Cuộn bằng con lăn; tắt Chọn chữ để kéo trang.")
        color: reader.ui.muted
        wrapMode: Text.Wrap
        Layout.fillWidth: true
    }
    LLabel {
        visible: reader.library.searching
        text: reader.ui.words("Searching the book. You can keep reading while it runs.", "Đang tìm trong sách. Bạn vẫn có thể tiếp tục đọc.")
        color: reader.ui.muted
        wrapMode: Text.Wrap
        Layout.fillWidth: true
    }
    ScrollView {
        id: viewport
        objectName: "pdfViewport"
        Layout.fillWidth: true
        Layout.fillHeight: true
        implicitWidth: 0
        implicitHeight: 0
        clip: true
        Flickable {
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            contentWidth: Math.max(viewport.availableWidth, pdfImage.width)
            contentHeight: Math.max(viewport.availableHeight, pdfImage.height)
            Image {
                id: pdfImage
                objectName: "pdfPageImage"
                property int renderWidth: 900
                readonly property string requestedPageKey: reader.library.currentId + "/" + reader.library.pageNumber
                property string readyPageKey: ""
                readonly property real pageAspect: reader.library.pageAspect
                readonly property real fitWidth: Math.max(1, viewport.availableWidth - 16)
                readonly property real fitHeight: Math.max(1, viewport.availableHeight - 16)
                width: (reader.ui.readerFit === "page" ? Math.min(fitWidth, fitHeight / pageAspect) : fitWidth) * reader.ui.zoom
                height: width * pageAspect
                x: Math.max(0, (viewport.availableWidth - width) / 2)
                y: Math.max(0, (viewport.availableHeight - height) / 2)
                fillMode: Image.PreserveAspectFit
                cache: false
                asynchronous: true
                retainWhileLoading: true
                source: reader.library.currentId ? "image://pdf/" + reader.library.currentId + "/" + reader.library.pageNumber + "/" + renderWidth : ""
                onWidthChanged: resizeDelay.restart()
                onStatusChanged: {
                    if (status === Image.Ready)
                        readyPageKey = requestedPageKey;
                    else if (status === Image.Error || status === Image.Null)
                        readyPageKey = "";
                }
                Accessible.name: reader.library.title + reader.ui.words(", page ", ", trang ") + (reader.library.pageNumber + 1)
                PdfHighlights {
                    id: highlights
                    anchors.fill: parent
                    library: reader.library
                    pageReady: reader.pageReady
                    visible: reader.pageReady
                    onSelectionFinished: highlightEditor.open()
                }
                Timer {
                    id: resizeDelay
                    interval: 150
                    onTriggered: pdfImage.renderWidth = Math.max(160, Math.min(2200, Math.round(pdfImage.width * Screen.devicePixelRatio)))
                }
            }
        }
    }
    BusyIndicator {
        parent: viewport
        anchors.centerIn: parent
        z: 5
        visible: pdfImage.status === Image.Loading && !reader.pageReady
        running: visible
        implicitWidth: 24
        implicitHeight: 24
        Accessible.name: reader.ui.words("Rendering page", "Đang mở trang")
    }
    ReadAloudPanel {
        id: listenPanel
        Layout.fillWidth: true
        ui: reader.ui
        library: reader.library
        controller: reader.ui.speechController
    }
    LLabel {
        text: reader.ui.words("Original PDF · your place is saved automatically", "PDF gốc · vị trí đọc được lưu tự động")
        color: reader.ui.muted
        font.pixelSize: 11
        wrapMode: Text.Wrap
        Layout.fillWidth: true
    }
    LLabel {
        visible: reader.library.error.length > 0
        text: reader.library.error
        color: reader.ui.storeDark ? "#ffc2b7" : "#a34e45"
        wrapMode: Text.Wrap
        Layout.fillWidth: true
    }
    Connections {
        target: reader.library
        function onPageChanged() {
            pageSelector.sync();
            listenPanel.cancel();
            navigator.close();
            if (viewport.contentItem)
                viewport.contentItem.contentY = 0;
            highlights.selecting = false;
            highlightEditor.close();
            textDialog.close();
            savedDialog.close();
        }
    }
    Shortcut {
        sequence: "Ctrl+0"
        enabled: reader.visible && !reader.annotationDialogOpen
        onActivated: {
            reader.ui.setReaderFit("page");
            reader.ui.zoom = 1;
        }
    }
    Shortcut {
        sequence: "Ctrl+2"
        enabled: reader.visible && !reader.annotationDialogOpen
        onActivated: {
            reader.ui.setReaderFit("width");
            reader.ui.zoom = 1;
        }
    }
    Shortcut {
        sequence: "Ctrl+F"
        enabled: reader.visible && !reader.annotationDialogOpen
        onActivated: {
            reader.searchExpanded = true;
            Qt.callLater(() => search.forceActiveFocus());
        }
    }
    Shortcut {
        sequence: "Right"
        enabled: reader.visible && !search.activeFocus && !pageSelector.activeFocus && !reader.annotationDialogOpen
        onActivated: reader.library.pageNumber++
    }
    Shortcut {
        sequence: "Left"
        enabled: reader.visible && !search.activeFocus && !pageSelector.activeFocus && !reader.annotationDialogOpen
        onActivated: reader.library.pageNumber--
    }
    LDialog {
        id: highlightEditor
        property string validationMessage: ""
        objectName: "highlightEditor"
        title: reader.ui.words("Keep this passage", "Lưu đoạn này")
        modal: true
        closePolicy: Popup.CloseOnEscape
        anchors.centerIn: parent
        width: Math.min(540, reader.ui.width - 48)
        height: Math.min(540, reader.ui.height - 48)
        onOpened: {
            validationMessage = "";
            highlightNote.text = highlights.selection.note || "";
            highlightColor.currentIndex = Math.max(0, ["amber", "sage", "rose"].indexOf(highlights.selection.color || "amber"));
            highlightNote.forceActiveFocus();
        }
        onClosed: highlights.clear()
        ScrollView {
            id: editorScroll
            anchors.fill: parent
            contentWidth: availableWidth
            clip: true
            ColumnLayout {
                width: editorScroll.availableWidth
                spacing: 16
                LLabel {
                    text: highlights.selection.text || ""
                    textFormat: Text.PlainText
                    color: reader.ui.ink
                    wrapMode: Text.Wrap
                    maximumLineCount: 5
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                LLabel {
                    text: reader.ui.words("Highlight color", "Màu tô sáng")
                    color: reader.ui.muted
                }
                LCombo {
                    id: highlightColor
                    Layout.fillWidth: true
                    model: reader.ui.vi ? ["Vàng ấm", "Xanh lá dịu", "Hồng nhạt"] : ["Warm amber", "Soft sage", "Pale rose"]
                    Accessible.name: reader.ui.words("Highlight color", "Màu tô sáng")
                }
                LLabel {
                    text: reader.ui.words("Your reflection (optional)", "Suy ngẫm của bạn (không bắt buộc)")
                    color: reader.ui.muted
                }
                LTextArea {
                    id: highlightNote
                    objectName: "highlightNoteInput"
                    Layout.fillWidth: true
                    implicitHeight: 100
                    wrapMode: TextEdit.Wrap
                    textFormat: TextEdit.PlainText
                    selectByMouse: true
                    placeholderText: reader.ui.words("What stays with you?", "Điều gì đọng lại trong bạn?")
                    Accessible.name: reader.ui.words("Reflection for the highlighted passage", "Suy ngẫm cho đoạn tô sáng")
                    padding: 12
                    background: Rectangle {
                        color: highlightNote.palette.base
                        radius: 12
                        border.width: highlightNote.activeFocus ? 2 : 1
                        border.color: highlightNote.activeFocus ? "#a7834d" : reader.ui.storeDark ? "#526779" : "#cbd7e1"
                    }
                }
                LLabel {
                    text: highlightEditor.validationMessage
                    textFormat: Text.PlainText
                    visible: text.length > 0
                    color: reader.ui.storeDark ? "#ffc2b7" : "#a34e45"
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
            }
        }
        footer: Item {
            implicitHeight: editorActions.implicitHeight + 24
            RowLayout {
                id: editorActions
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8
                Item {
                    Layout.fillWidth: true
                }
                LButton {
                    text: reader.ui.words("Cancel", "Hủy")
                    onClicked: highlightEditor.close()
                }
                LButton {
                    text: reader.ui.words("Listen to passage", "Nghe đoạn này")
                    onClicked: {
                        const passage = highlights.selection.text;
                        highlightEditor.close();
                        listenPanel.open(passage);
                    }
                }
                LButton {
                    objectName: "saveHighlightButton"
                    text: reader.ui.words("Save highlight", "Lưu tô sáng")
                    highlighted: true
                    onClicked: {
                        if (reader.library.saveHighlight(highlights.selection, ["amber", "sage", "rose"][highlightColor.currentIndex], highlightNote.text)) {
                            highlights.selecting = false;
                            highlightEditor.close();
                        } else {
                            highlightEditor.validationMessage = reader.library.error;
                            Qt.callLater(function () {
                                editorScroll.contentItem.contentY = Math.max(0, editorScroll.contentHeight - editorScroll.availableHeight);
                            });
                        }
                    }
                }
            }
        }
    }
    LDialog {
        id: textDialog
        property int cachedStart: -1
        property int cachedEnd: -1
        function rememberSelection() {
            if (extractedText.activeFocus && extractedText.selectionEnd > extractedText.selectionStart) {
                cachedStart = extractedText.selectionStart;
                cachedEnd = extractedText.selectionEnd;
            }
        }
        objectName: "pdfTextDialog"
        title: reader.ui.words("Select from the text layer", "Chọn từ bản chữ")
        modal: true
        anchors.centerIn: parent
        width: Math.min(700, reader.ui.width - 48)
        height: Math.min(640, reader.ui.height - 48)
        onOpened: {
            cachedStart = -1;
            cachedEnd = -1;
            highlights.feedback = "";
            extractedText.forceActiveFocus();
            extractedText.deselect();
        }
        ScrollView {
            id: textScroll
            anchors.fill: parent
            clip: true
            contentWidth: availableWidth
            LTextArea {
                id: extractedText
                objectName: "pdfExtractedText"
                width: textScroll.availableWidth
                text: reader.library.selectionPageText
                textFormat: TextEdit.PlainText
                readOnly: true
                selectByMouse: true
                selectByKeyboard: true
                persistentSelection: true
                onSelectionStartChanged: textDialog.rememberSelection()
                onSelectionEndChanged: textDialog.rememberSelection()
                Keys.onReleased: event => {
                    if (selectionStart === selectionEnd) {
                        textDialog.cachedStart = -1;
                        textDialog.cachedEnd = -1;
                    }
                    event.accepted = false;
                }
                TapHandler {
                    onTapped: {
                        if (extractedText.selectionStart === extractedText.selectionEnd) {
                            textDialog.cachedStart = -1;
                            textDialog.cachedEnd = -1;
                        }
                    }
                }
                wrapMode: TextEdit.Wrap
                font.pixelSize: 17
                placeholderText: reader.ui.words("No text layer on this page. OCR is not available yet.", "Trang này chưa có lớp chữ. OCR chưa được hỗ trợ.")
                Accessible.name: reader.ui.words("Page text. Use Shift and arrow keys to select a passage.", "Bản chữ trang này. Dùng Shift và phím mũi tên để chọn đoạn.")
            }
        }
        footer: Item {
            implicitHeight: textActions.implicitHeight + 24
            ColumnLayout {
                id: textActions
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8
                LLabel {
                    visible: highlights.feedback === "unavailable"
                    text: reader.ui.words("This selection has no visible text positions. Select letters from another passage; image-only text needs OCR.", "Đoạn chọn chưa có vị trí chữ hiển thị. Hãy chọn chữ ở đoạn khác; chữ trong ảnh cần OCR.")
                    textFormat: Text.PlainText
                    color: reader.ui.storeDark ? "#ffc2b7" : "#a34e45"
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                RowLayout {
                    Layout.fillWidth: true
                    Item {
                        Layout.fillWidth: true
                    }
                    LButton {
                        text: reader.ui.words("Close", "Đóng")
                        onClicked: textDialog.close()
                    }
                    LButton {
                        text: reader.ui.words("Listen to selection", "Nghe đoạn đã chọn")
                        enabled: textDialog.cachedEnd > textDialog.cachedStart && textDialog.cachedStart >= 0
                        onClicked: {
                            const passage = extractedText.text.substring(textDialog.cachedStart, textDialog.cachedEnd).trim();
                            if (passage.length > 0) {
                                textDialog.close();
                                listenPanel.open(passage);
                            }
                        }
                    }
                    LButton {
                        objectName: "useTextSelectionButton"
                        text: reader.ui.words("Highlight selection", "Tô sáng đoạn đã chọn")
                        enabled: textDialog.cachedEnd > textDialog.cachedStart && textDialog.cachedStart >= 0
                        onClicked: {
                            highlights.selectOffsets(textDialog.cachedStart, textDialog.cachedEnd);
                            if (highlights.selection.text) {
                                textDialog.close();
                                highlightEditor.open();
                            }
                        }
                    }
                }
            }
        }
    }
    LDialog {
        id: savedDialog
        title: reader.ui.words("Highlights on this page", "Các đoạn đã lưu ở trang này")
        modal: true
        anchors.centerIn: parent
        width: Math.min(600, reader.ui.width - 48)
        height: Math.min(640, reader.ui.height - 48)
        standardButtons: Dialog.Close
        ScrollView {
            id: savedScroll
            anchors.fill: parent
            clip: true
            contentWidth: availableWidth
            ColumnLayout {
                width: savedScroll.availableWidth
                spacing: 12
                LLabel {
                    visible: reader.library.pageHighlights.length === 0
                    text: reader.ui.words("Select a passage to keep it here, with an optional reflection.", "Chọn một đoạn để lưu tại đây, kèm suy ngẫm nếu muốn.")
                    color: reader.ui.muted
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                Repeater {
                    model: reader.library.pageHighlights
                    delegate: HighlightCard {
                        required property var modelData
                        ui: reader.ui
                        entry: modelData
                        editable: true
                        Layout.fillWidth: true
                        onEditRequested: {
                            highlights.selection = modelData;
                            savedDialog.close();
                            highlightEditor.open();
                        }
                        onRemoveRequested: {
                            removeDialog.uid = modelData.uid;
                            removeDialog.open();
                        }
                    }
                }
            }
        }
    }
    LDialog {
        id: removeDialog
        property string uid: ""
        title: reader.ui.words("Remove this highlight and its reflection?", "Xóa đoạn tô sáng và suy ngẫm kèm theo?")
        modal: true
        anchors.centerIn: parent
        width: Math.min(480, reader.ui.width - 48)
        standardButtons: Dialog.Yes | Dialog.Cancel
        onAccepted: reader.library.removeHighlight(uid)
    }
    ReadingNavigator {
        id: navigator
        ui: reader.ui
        library: reader.library
    }
}
