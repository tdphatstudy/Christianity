import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GlassPanel {
    id: card
    required property var ui
    required property var preferences
    readonly property var ids: ["daily", "discover", "family", "study"]
    readonly property var descriptions: ui.vi ? {
        daily: "Tiếp tục đọc một đoạn ngắn, dành thời gian cầu nguyện và chuẩn bị cho lần đi lễ tiếp theo.",
        discover: "Bạn có thể bắt đầu từ một cuộc đời, một câu hỏi hoặc lần đến nhà thờ đầu tiên. Không cần biết hết mọi điều trước khi bắt đầu.",
        family: "Chọn một đoạn ngắn để đọc cùng nhau. Mỗi người có thể chia sẻ một điều biết ơn hoặc một ý nguyện, nếu muốn.",
        study: "Đối chiếu truyền thống, ngôn ngữ và ấn bản trước khi đọc. Ghi lại nhận xét theo trang để có thể trở về đúng nguồn."
    } : {
        daily: "Return to a short reading, make time for prayer, and prepare for your next church visit.",
        discover: "Begin with a life, a question, or a first visit to church. You do not need to know everything before you begin.",
        family: "Choose a short passage to read together. Each person may share something they are grateful for or a prayer intention, if they wish.",
        study: "Check a book's tradition, language and edition before reading. Keep page notes so you can return to the original source."
    }
    dark: ui.storeDark
    implicitHeight: body.implicitHeight + 36
    ColumnLayout {
        id: body
        anchors.fill: parent
        anchors.margins: 18
        spacing: 14
        LLabel {
            text: card.ui.words("What would help you today?", "Hôm nay bạn muốn bắt đầu từ đâu?")
            color: card.ui.ink
            font.family: "Georgia"
            font.pixelSize: 23
            Layout.fillWidth: true
            wrapMode: Text.Wrap
        }
        LCombo {
            objectName: "journeySelector"
            Layout.fillWidth: true
            model: card.ui.vi ? ["Cầu nguyện hằng ngày", "Tôi đang tìm hiểu đức tin", "Đọc và cầu nguyện cùng gia đình", "Đọc sâu và tra cứu"] : ["Daily prayer", "I am exploring faith", "Read and pray as a family", "Study and research"]
            currentIndex: Math.max(0, card.ids.indexOf(card.preferences.journey))
            onActivated: card.preferences.journey = card.ids[currentIndex]
        }
        LLabel {
            text: card.descriptions[card.preferences.journey] || card.descriptions.daily
            color: card.ui.muted
            Layout.fillWidth: true
            wrapMode: Text.Wrap
        }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            LButton {
                text: card.preferences.journey === "discover" ? card.ui.words("Explore a life", "Tìm hiểu một cuộc đời") : card.ui.words("Choose a reading", "Chọn một đoạn đọc")
                onClicked: card.ui.page = card.preferences.journey === "discover" ? 5 : 1
            }
            LButton {
                visible: card.preferences.journey !== "study"
                text: card.ui.words("Prepare a church visit", "Chuẩn bị đi lễ")
                flat: true
                onClicked: card.ui.page = 4
            }
        }
    }
}
