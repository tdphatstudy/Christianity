import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

LDialog {
    id: navigator
    required property var ui
    required property var library
    property var outline: []
    property var savedPages: []
    property string query: ""
    objectName: "contentsDialog"
    anchors.centerIn: parent
    title: ui.words("Contents & saved pages", "Mục lục & trang đã lưu")
    width: Math.min(620, ui.width - 48)
    height: Math.min(680, ui.height - 48)
    standardButtons: Dialog.Close
    function rows() {
        let result = [
            {
                kind: "heading",
                title: ui.words("Saved pages", "Trang đã đánh dấu")
            }
        ];
        let saved = savedPages.filter(b => b.title.normalize("NFC").toLowerCase().indexOf(query) >= 0);
        saved.forEach(b => result.push({
                kind: "entry",
                title: b.title,
                page: b.page,
                bookId: b.id,
                depth: 0
            }));
        if (!saved.length)
            result.push({
                kind: "message",
                title: ui.words("No saved pages match. Bookmark a page in the reader to return to it here.", "Chưa có trang lưu phù hợp. Đánh dấu trang trong trình đọc để tìm lại tại đây.")
            });
        result.push({
            kind: "heading",
            title: ui.words("Book contents", "Mục lục trong sách")
        });
        let chapters = outline.filter(e => e.title.normalize("NFC").toLowerCase().indexOf(query) >= 0);
        chapters.forEach(e => result.push({
                kind: "entry",
                title: e.title,
                page: e.page,
                bookId: "",
                depth: e.depth
            }));
        if (!chapters.length)
            result.push({
                kind: "message",
                title: outline.length ? ui.words("No chapters match this search.", "Không có chương phù hợp từ tìm kiếm.") : ui.words("This edition has no embedded contents. Use PDF text search or enter a page number.", "Ấn bản này không có mục lục nhúng. Hãy tìm trong bản chữ PDF hoặc nhập số trang.")
            });
        if (outline.length >= 2000)
            result.push({
                kind: "message",
                title: ui.words("Showing the first 2,000 contents entries.", "Đang hiển thị 2.000 mục lục đầu tiên.")
            });
        return result;
    }
    onOpened: {
        outline = library.contents();
        savedPages = library.allBookmarks();
        query = "";
        search.text = "";
    }
    onClosed: {
        outline = [];
        savedPages = [];
    }
    ColumnLayout {
        anchors.fill: parent
        LField {
            id: search
            Layout.fillWidth: true
            placeholderText: navigator.ui.words("Find a chapter or saved book…", "Tìm chương hoặc sách đã lưu…")
            onTextChanged: navigator.query = text.normalize("NFC").toLowerCase().trim()
        }
        ListView {
            objectName: "contentsList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 8
            model: navigator.rows()
            ScrollBar.vertical: ScrollBar {}
            delegate: Item {
                required property var modelData
                width: ListView.view.width
                height: modelData.kind === "entry" ? 44 : label.implicitHeight + 12
                LLabel {
                    id: label
                    visible: modelData.kind !== "entry"
                    width: parent.width
                    text: modelData.title
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    color: modelData.kind === "heading" ? navigator.ui.ink : navigator.ui.muted
                    font.bold: modelData.kind === "heading"
                }
                LButton {
                    id: entryButton
                    visible: modelData.kind === "entry"
                    anchors.fill: parent
                    anchors.leftMargin: Math.min(modelData.depth || 0, 4) * 12
                    enabled: modelData.page >= 0
                    text: modelData.title + (modelData.page >= 0 ? " · PDF " + (modelData.page + 1) : "")
                    contentItem: Text {
                        text: entryButton.text
                        textFormat: Text.PlainText
                        font: entryButton.font
                        color: entryButton.enabled ? navigator.ui.ink : navigator.ui.muted
                        elide: Text.ElideRight
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        const target = modelData.page;
                        const book = modelData.bookId;
                        if (!book || navigator.library.openBook(book))
                            navigator.library.pageNumber = target;
                        navigator.close();
                    }
                }
            }
        }
    }
    Connections {
        target: navigator.library
        function onBookmarksChanged() {
            if (navigator.visible)
                navigator.savedPages = navigator.library.allBookmarks();
        }
    }
}
