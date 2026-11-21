import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GlassPanel {
    id: card
    required property var ui
    required property var entry
    property bool editable: false
    signal openRequested
    signal editRequested
    signal removeRequested
    dark: ui.storeDark
    implicitHeight: content.implicitHeight + 32
    ColumnLayout {
        id: content
        anchors.fill: parent
        anchors.margins: 16
        spacing: 10
        LLabel {
            text: (card.entry.title || card.ui.words("Highlight", "Đoạn đã tô sáng")) + " · " + card.ui.words("Page ", "Trang ") + (card.entry.page + 1)
            textFormat: Text.PlainText
            color: card.ui.muted
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }
        LLabel {
            text: card.entry.text
            textFormat: Text.PlainText
            color: card.ui.ink
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }
        LLabel {
            visible: !!card.entry.note
            text: card.entry.note || ""
            textFormat: Text.PlainText
            color: card.ui.muted
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }
        LLabel {
            visible: card.entry.verified === false
            text: card.ui.words("This passage needs review. Its original text is preserved; its position is not drawn on the page.", "Đoạn này cần kiểm tra lại. Bản chữ đã lưu được giữ nguyên; vị trí chưa được tô trên trang.")
            color: card.ui.muted
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            LButton {
                text: card.editable ? card.ui.words("Edit note / color", "Sửa ghi chú / màu") : card.ui.words("Return to page", "Đến trang")
                enabled: !card.editable || card.entry.verified !== false
                onClicked: card.editable ? card.editRequested() : card.openRequested()
            }
            LButton {
                text: card.ui.words("Remove", "Xóa")
                flat: true
                onClicked: card.removeRequested()
            }
        }
    }
}
