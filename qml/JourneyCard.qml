import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The everyday tasks, one tap each. No mode to choose first.
GridLayout {
    id: card
    required property var ui
    required property var rosary
    required property var planner
    required property int bookCount
    columns: width > 860 ? 4 : width > 400 ? 2 : 1
    rowSpacing: 14
    columnSpacing: 14
    function todaysMysteries() {
        const today = rosary.sets(ui.language).find(set => set.id === rosary.suggestion());
        return ui.words("Today: ", "Hôm nay: ") + (today ? today.title : "");
    }
    Repeater {
        model: [
            {
                key: "rosary",
                page: 6,
                icon: "rosary",
                title: card.ui.words("Pray the Rosary", "Lần chuỗi Mân Côi"),
                detail: card.todaysMysteries()
            },
            {
                key: "books",
                page: 1,
                icon: "book",
                title: card.ui.words("Read and listen", "Đọc & nghe kinh sách"),
                detail: card.bookCount + card.ui.words(" books on this device", " cuốn sách trên máy")
            },
            {
                key: "church",
                page: 4,
                icon: "church",
                title: card.ui.words("Going to church", "Đi lễ"),
                detail: card.planner.services.length ? card.planner.services[0].name + " · " + Qt.formatDateTime(new Date(card.planner.services[0].nextStart), "dd/MM · HH:mm") : card.ui.words("Save your service times", "Lưu giờ lễ của bạn")
            },
            {
                key: "saints",
                page: 5,
                icon: "saint",
                title: card.ui.words("Lives of saints", "Cuộc đời các thánh"),
                detail: card.ui.words("Stories with sources", "Tiểu sử kèm nguồn")
            }
        ]
        delegate: Button {
            id: tile
            required property var modelData
            objectName: "quick_" + modelData.key
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            implicitHeight: Math.max(96, body.implicitHeight + 28)
            padding: 14
            Accessible.name: modelData.title + ". " + modelData.detail
            onClicked: card.ui.page = modelData.page
            background: GlassPanel {
                dark: card.ui.storeDark
                border.width: tile.visualFocus || tile.hovered ? 2 : 1
                border.color: tile.visualFocus ? "#b68c42" : tile.hovered ? card.ui.accent : card.ui.storeDark ? "#30ffffff" : "#cbd7e1"
            }
            contentItem: RowLayout {
                id: body
                spacing: 12
                Image {
                    source: "qrc:/assets/icons/" + tile.modelData.icon + (card.ui.storeDark ? "-light.svg" : ".svg")
                    Layout.preferredWidth: 30
                    Layout.preferredHeight: 30
                    Layout.alignment: Qt.AlignTop
                    sourceSize: Qt.size(60, 60)
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    spacing: 4
                    LLabel {
                        text: tile.modelData.title
                        color: card.ui.ink
                        font.bold: true
                        font.pixelSize: card.ui.font.pixelSize + 2
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    LLabel {
                        text: tile.modelData.detail
                        color: card.ui.muted
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                }
            }
        }
    }
}
