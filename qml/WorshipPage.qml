import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: page
    objectName: "worshipPage"
    required property var ui
    required property var planner
    property string editingId: ""
    property string removalId: ""
    readonly property var families: ["catholic", "orthodox", "anglican", "protestant"]
    readonly property bool editorOpened: editor.opened
    spacing: 18
    function edit(item) {
        editingId = item ? item.id : "";
        churchName.text = item ? item.name : "";
        serviceTime.text = item ? item.time : "08:00";
        address.text = item ? item.address : "";
        source.text = item ? item.source : "";
        weekday.currentIndex = item ? item.weekday - 1 : 6;
        family.currentIndex = item ? Math.max(0, families.indexOf(item.tradition)) : 0;
        editor.open();
    }
    Dialog {
        id: editor
        function reveal(item, force) {
            Qt.callLater(function () {
                if (!editor.visible || (!force && !item.activeFocus))
                    return;
                const viewport = editorScroll.contentItem;
                const position = item.mapToItem(form, 0, 0);
                const height = editorScroll.availableHeight;
                let target = viewport.contentY;
                if (position.y < target)
                    target = position.y;
                else if (position.y + item.height > target + height)
                    target = position.y + item.height - height + 8;
                viewport.contentY = Math.max(0, Math.min(Math.max(0, viewport.contentHeight - height), target));
            });
        }
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        closePolicy: Popup.CloseOnEscape
        width: Math.min(540, page.ui.width - 48)
        title: page.ui.words("Your church & weekly service", "Nhà thờ và giờ lễ hằng tuần")
        onOpened: churchName.forceActiveFocus()
        contentItem: ScrollView {
            id: editorScroll
            objectName: "serviceEditorScroll"
            implicitHeight: Math.min(form.implicitHeight, Math.max(180, page.ui.height - 220))
            contentWidth: availableWidth
            rightPadding: 12
            clip: true
            ScrollBar.vertical: ScrollBar {
                objectName: "serviceEditorBar"
                policy: form.implicitHeight > editorScroll.availableHeight ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                contentItem: Rectangle {
                    implicitWidth: 6
                    radius: 3
                    color: page.ui.accent
                }
            }
            ColumnLayout {
                id: form
                width: editorScroll.availableWidth
                spacing: 12
                LLabel {
                    text: page.ui.words("Church name", "Tên nhà thờ")
                    color: page.ui.ink
                }
                LField {
                    id: churchName
                    objectName: "churchNameInput"
                    Layout.fillWidth: true
                    placeholderText: page.ui.words("e.g. St Joseph's parish", "Ví dụ: Giáo xứ Thánh Giuse")
                    onActiveFocusChanged: if (activeFocus)
                        editor.reveal(churchName, false)
                }
                RowLayout {
                    Layout.fillWidth: true
                    LCombo {
                        id: weekday
                        onActiveFocusChanged: if (activeFocus)
                            editor.reveal(weekday, false)
                        Layout.fillWidth: true
                        model: page.ui.vi ? ["Thứ Hai", "Thứ Ba", "Thứ Tư", "Thứ Năm", "Thứ Sáu", "Thứ Bảy", "Chúa nhật"] : ["Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"]
                    }
                    LField {
                        id: serviceTime
                        onActiveFocusChanged: if (activeFocus)
                            editor.reveal(serviceTime, false)
                        Layout.preferredWidth: 100
                        placeholderText: "HH:mm"
                        maximumLength: 5
                        Accessible.name: page.ui.words("Service time", "Giờ lễ")
                    }
                }
                LCombo {
                    id: family
                    onActiveFocusChanged: if (activeFocus)
                        editor.reveal(family, false)
                    Layout.fillWidth: true
                    model: page.ui.vi ? ["Công giáo", "Chính Thống", "Anh giáo", "Tin Lành"] : ["Roman Catholic", "Eastern Orthodox", "Anglican", "Protestant"]
                }
                LField {
                    id: address
                    onActiveFocusChanged: if (activeFocus)
                        editor.reveal(address, false)
                    Layout.fillWidth: true
                    placeholderText: page.ui.words("Address or a travel note", "Địa chỉ hoặc ghi chú đường đi")
                }
                LLabel {
                    text: page.ui.words("Where did you confirm this time?", "Bạn xác nhận giờ này từ đâu?")
                    color: page.ui.ink
                }
                LField {
                    id: source
                    objectName: "serviceSourceInput"
                    onActiveFocusChanged: if (activeFocus)
                        editor.reveal(source, false)
                    Layout.fillWidth: true
                    placeholderText: page.ui.words("Parish website, bulletin, or parish office", "Website, bản tin hoặc văn phòng giáo xứ")
                }
                LLabel {
                    id: validationMessage
                    text: page.planner.error
                    visible: text.length > 0
                    color: "#ac5649"
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                }
            }
        }
        footer: Item {
            implicitHeight: 68
            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10
                Item {
                    Layout.fillWidth: true
                }
                LButton {
                    text: page.ui.words("Cancel", "Hủy")
                    onClicked: editor.reject()
                }
                LButton {
                    objectName: "saveServiceButton"
                    text: page.ui.words("Save schedule", "Lưu lịch")
                    highlighted: true
                    onClicked: {
                        if (page.planner.saveService(churchName.text, weekday.currentIndex + 1, serviceTime.text, address.text, source.text, page.families[family.currentIndex], page.editingId))
                            editor.close();
                        else
                            editor.reveal(validationMessage, true);
                    }
                }
            }
        }
    }
    Dialog {
        id: removal
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        title: page.ui.words("Remove this saved schedule?", "Xóa lịch đã lưu này?")
        standardButtons: Dialog.Yes | Dialog.Cancel
        onAccepted: page.planner.removeService(page.removalId)
    }
    GlassPanel {
        dark: page.ui.storeDark
        Layout.fillWidth: true
        implicitHeight: introduction.implicitHeight + 40
        ColumnLayout {
            id: introduction
            anchors.fill: parent
            anchors.margins: 20
            spacing: 12
            LLabel {
                text: page.ui.words("Make room for worship", "Dành thời gian cho việc đi lễ")
                font.family: "Georgia"
                font.pixelSize: 24
                color: page.ui.ink
                Layout.fillWidth: true
                wrapMode: Text.Wrap
            }
            LLabel {
                text: page.ui.words("Keep a church and time you have checked. Lumen shows the next weekly service in your device's local time.", "Lưu nhà thờ và giờ lễ bạn đã xác nhận. Lumen tính lần tham dự kế tiếp theo giờ địa phương của thiết bị.")
                color: page.ui.muted
                Layout.fillWidth: true
                wrapMode: Text.Wrap
            }
            LButton {
                objectName: "addServiceButton"
                text: page.ui.words("Add my church", "Thêm nhà thờ của tôi")
                highlighted: true
                onClicked: page.edit(null)
            }
        }
    }
    Repeater {
        model: page.planner.services
        delegate: GlassPanel {
            required property var modelData
            dark: page.ui.storeDark
            Layout.fillWidth: true
            implicitHeight: eventBody.implicitHeight + 40
            ColumnLayout {
                id: eventBody
                anchors.fill: parent
                anchors.margins: 20
                spacing: 10
                LLabel {
                    text: modelData.name
                    color: page.ui.ink
                    font.pixelSize: 21
                    font.bold: true
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                LLabel {
                    text: Qt.formatDateTime(new Date(modelData.nextStart), "dddd, dd MMM · HH:mm")
                    color: page.ui.accent
                    font.pixelSize: 18
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                LLabel {
                    text: modelData.address
                    visible: text.length > 0
                    color: page.ui.muted
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                LLabel {
                    text: page.ui.words("Checked ", "Đã xác nhận ") + modelData.verifiedOn + " · " + modelData.source
                    color: page.ui.muted
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                RowLayout {
                    LButton {
                        text: page.ui.words("Edit", "Sửa lịch")
                        onClicked: page.edit(modelData)
                    }
                    LButton {
                        text: page.ui.words("Remove", "Xóa")
                        flat: true
                        onClicked: {
                            page.removalId = modelData.id;
                            removal.open();
                        }
                    }
                }
            }
        }
    }
    LLabel {
        text: page.ui.words("Before you go", "Trước khi đi")
        color: page.ui.ink
        font.pixelSize: 20
        font.bold: true
    }
    Repeater {
        model: page.ui.vi ? ["Kiểm tra lại giờ trên nguồn của giáo xứ, nhất là ngày lễ.", "Dự tính đường đi và dành vài phút ổn định trước giờ bắt đầu.", "Nếu mới tham dự, có thể hỏi người đón tiếp hoặc văn phòng giáo xứ."] : ["Recheck the parish's published time, especially around holidays.", "Plan your journey and allow a few quiet minutes before the service.", "If you are visiting for the first time, ask a welcomer or the parish office."]
        delegate: LCheck {
            required property string modelData
            text: modelData
            Layout.fillWidth: true
            Accessible.name: modelData
        }
    }
    LLabel {
        text: page.planner.error
        visible: text.length > 0
        color: "#ac5649"
        Layout.fillWidth: true
        wrapMode: Text.Wrap
    }
}
