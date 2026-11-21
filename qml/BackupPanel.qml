import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

GlassPanel {
    id: panel
    objectName: "backupPanel"
    required property var ui
    required property var service
    property url restoreFolder
    property var preview: ({})
    readonly property bool modalOpen: confirmation.visible || working.visible || exportPicker.visible || restorePicker.visible
    function focusRestore() {
        restoreAction.forceActiveFocus();
        panel.ui.revealContent(restoreAction, true);
    }
    function count(value, english, vietnamese) {
        return (value || 0) + panel.ui.words(english, vietnamese);
    }
    function reviewText() {
        const date = panel.preview.created ? Qt.formatDateTime(new Date(panel.preview.created), panel.ui.vi ? "dd/MM/yyyy HH:mm" : "dd MMM yyyy HH:mm") : "";
        const books = [count(preview.books, " books", " sách"), count(preview.notes, " PDF notes", " ghi chú PDF"), count(preview.highlights, " PDF highlights", " đoạn tô sáng PDF")].join(" · ");
        const saved = [count(preview.bookmarks, " saved pages", " trang lưu"), count(preview.services, " church schedules", " lịch đi lễ")].join(" · ");
        const texts = [count(preview.textAnnotations, " text annotations", " ghi chú bản chữ"), count(preview.textBookmarks, " text bookmarks", " dấu trang bản chữ"), count(preview.audioFiles, " audio files", " tệp âm thanh")].join(" · ");
        const explanation = panel.ui.words("This replaces your library and preferences when you next open Lumen. Preparation checks every file and keeps current data unchanged. You can cancel before closing; the previous data is retained during replacement.", "Bản này sẽ thay thế thư viện và thiết lập khi bạn mở lại Lumen. Bước chuẩn bị kiểm tra từng tệp, chưa đổi dữ liệu hiện tại. Bạn có thể hủy trước khi đóng; bản cũ được giữ lại khi thay thế.");
        return [panel.ui.words("Created: ", "Ngày tạo: ") + date, books + "\n" + saved, texts, explanation].join("\n\n");
    }
    dark: ui.storeDark
    implicitHeight: body.implicitHeight + 48
    FolderDialog {
        id: exportPicker
        title: panel.ui.words("Choose where to keep your backup", "Chọn nơi lưu bản sao lưu")
        onAccepted: panel.service.exportTo(selectedFolder.toString())
    }
    FolderDialog {
        id: restorePicker
        title: panel.ui.words("Choose a Lumen backup folder", "Chọn thư mục sao lưu Lumen")
        onAccepted: {
            panel.restoreFolder = selectedFolder;
            panel.preview = panel.service.inspect(selectedFolder.toString());
            if (panel.preview.books !== undefined)
                confirmation.open();
        }
    }
    LDialog {
        id: confirmation
        objectName: "restoreConfirmation"
        anchors.centerIn: parent
        width: Math.min(560, panel.ui.width - 48)
        height: Math.min(450, panel.ui.height - 48)
        title: panel.ui.words("Review this backup", "Kiểm tra bản sao lưu")
        onOpened: reviewScroll.forceActiveFocus()
        onAccepted: panel.service.prepareRestore(panel.restoreFolder.toString())
        footer: RowLayout {
            Item {
                Layout.fillWidth: true
            }
            LButton {
                text: panel.ui.words("Cancel", "Hủy")
                onClicked: confirmation.reject()
            }
            LButton {
                objectName: "prepareRestoreButton"
                text: panel.ui.words("Prepare restore", "Chuẩn bị khôi phục")
                highlighted: true
                onClicked: confirmation.accept()
            }
        }
        ScrollView {
            id: reviewScroll
            anchors.fill: parent
            contentWidth: availableWidth
            focusPolicy: Qt.StrongFocus
            Accessible.name: panel.ui.words("Backup contents and restore information", "Nội dung sao lưu và thông tin khôi phục")
            LLabel {
                width: parent.width
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                text: panel.reviewText()
                color: panel.ui.ink
                font.pixelSize: Math.max(16, panel.ui.font.pixelSize)
            }
        }
    }
    LDialog {
        id: working
        objectName: "backupProgressDialog"
        anchors.centerIn: parent
        visible: panel.service.busy
        closePolicy: Popup.NoAutoClose
        width: Math.min(470, panel.ui.width - 48)
        title: panel.service.operation === "restore" ? panel.ui.words("Checking and preparing…", "Đang kiểm tra và chuẩn bị…") : panel.ui.words("Saving your library…", "Đang sao lưu thư viện…")
        implicitHeight: workBody.implicitHeight + 110
        ColumnLayout {
            id: workBody
            width: parent.width
            spacing: 18
            ProgressBar {
                Layout.fillWidth: true
                from: 0
                to: 100
                value: panel.service.progress
            }
            LLabel {
                text: panel.service.progress + "%"
                color: panel.ui.muted
            }
            LButton {
                text: panel.ui.words("Cancel", "Hủy")
                onClicked: panel.service.cancel()
            }
        }
    }
    ColumnLayout {
        id: body
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16
        LLabel {
            text: panel.ui.words("Keep your library safe", "Giữ gìn thư viện của bạn")
            color: panel.ui.ink
            font.family: "Georgia"
            font.pixelSize: 21
            Layout.fillWidth: true
            wrapMode: Text.Wrap
        }
        LLabel {
            text: panel.ui.words("Save your PDF files, reading positions, notes, highlights, saved pages, church schedules and preferences together. Keep the entire folder in a private place: backups are not encrypted. Lumen writes directly to the folder you choose.", "Lưu cùng nhau các PDF, vị trí đọc, ghi chú, highlight, trang đánh dấu, lịch đi lễ và thiết lập. Giữ nguyên cả thư mục ở nơi riêng tư: bản sao chưa mã hóa. Lumen lưu trực tiếp vào thư mục bạn chọn.")
            color: panel.ui.muted
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }
        Flow {
            Layout.fillWidth: true
            spacing: 10
            LButton {
                objectName: "exportLibraryButton"
                text: panel.ui.words("Back up library", "Sao lưu thư viện")
                enabled: !panel.service.busy
                highlighted: true
                onClicked: exportPicker.open()
                onActiveFocusChanged: if (activeFocus)
                    panel.ui.revealContent(this)
            }
            LButton {
                id: restoreAction
                objectName: "restoreLibraryButton"
                text: panel.ui.words("Restore from backup", "Khôi phục từ bản sao lưu")
                enabled: !panel.service.busy && !panel.service.pending
                onClicked: restorePicker.open()
                onActiveFocusChanged: if (activeFocus)
                    panel.ui.revealContent(this)
            }
        }
        LLabel {
            visible: panel.service.pending
            text: panel.ui.words("Restore is prepared. Close Lumen and open it again to apply it, or cancel below to keep using this library.", "Đã chuẩn bị xong. Đóng rồi mở lại Lumen để áp dụng, hoặc hủy bên dưới để tiếp tục dùng thư viện hiện tại.")
            color: panel.ui.ink
            font.bold: true
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }
        Flow {
            visible: panel.service.pending
            Layout.fillWidth: true
            spacing: 10
            LButton {
                text: panel.ui.words("Close Lumen", "Đóng Lumen")
                onClicked: Qt.quit()
                onActiveFocusChanged: if (activeFocus)
                    panel.ui.revealContent(this)
            }
            LButton {
                objectName: "cancelPreparedRestoreButton"
                text: panel.ui.words("Cancel prepared restore", "Hủy khôi phục đã chuẩn bị")
                onClicked: panel.service.cancelPreparedRestore()
                onActiveFocusChanged: if (activeFocus)
                    panel.ui.revealContent(this)
            }
        }
        LLabel {
            visible: panel.service.error.length > 0
            text: panel.service.error
            textFormat: Text.PlainText
            color: panel.ui.storeDark ? "#ffc2b7" : "#a34e45"
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }
        LLabel {
            visible: !panel.service.busy && panel.service.operation === "export" && panel.service.resultPath.length > 0
            text: panel.ui.words("Backup saved: ", "Đã lưu bản sao: ") + panel.service.resultPath
            textFormat: Text.PlainText
            color: panel.ui.muted
            wrapMode: Text.WrapAnywhere
            Layout.fillWidth: true
        }
        LButton {
            visible: !panel.service.busy && panel.service.operation === "export" && panel.service.resultPath.length > 0
            text: panel.ui.words("Open backup folder", "Mở thư mục sao lưu")
            onClicked: Qt.openUrlExternally(panel.service.resultUrl)
            onActiveFocusChanged: if (activeFocus)
                panel.ui.revealContent(this)
        }
    }
}
