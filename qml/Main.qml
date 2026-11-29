import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "I18n.js" as I18n

ApplicationWindow {
    id: root
    width: 1280
    height: 860
    minimumWidth: 620
    minimumHeight: 540
    visible: true
    title: "Lumen · A quiet place for faith"
    font.family: "Segoe UI"
    font.pixelSize: store.largeText ? 17 : 14
    property int page: 0
    onPageChanged: {
        // A voice started on one page should not follow the user to another.
        speech.stop();
        Qt.callLater(function () {
            if (scroll.contentItem)
                scroll.contentItem.contentY = 0;
        });
    }
    onReadingChanged: speech.stop()
    property bool reading: false
    property bool focusReading: false
    property real zoom: 1
    property int notesRevision: 0
    property string filter: ""
    property var edition: ({})
    property string bookTradition: "all"
    property string bookLanguage: "all"
    readonly property bool storeDark: store.dark
    readonly property string language: store.language
    readonly property var bookStore: library
    readonly property var speechController: speech
    readonly property var rosaryGuide: rosary
    readonly property var worshipPlanner: worship
    readonly property string readerFit: store.readerFit
    function setReaderFit(value) {
        store.readerFit = value;
    }
    readonly property bool compact: width < (store.largeText ? 1100 : 950)
    readonly property bool vi: store.language === "vi"
    readonly property color ink: store.dark ? "#edf1f7" : "#23364c"
    readonly property color muted: store.dark ? "#a8b8ca" : "#5e6f83"
    readonly property color surface: store.dark ? "#243346" : "#ffffff"
    readonly property color accent: store.dark ? "#b0c9de" : "#355d7a"
    color: store.dark ? "#152131" : "#edf0f4"
    palette.window: root.color
    palette.windowText: ink
    palette.text: ink
    palette.buttonText: ink
    palette.button: surface
    palette.base: surface
    palette.highlight: accent
    palette.highlightedText: "white"
    palette.placeholderText: muted
    function tr(key) {
        return I18n.translate(key, store.language);
    }
    function words(en, vn) {
        return vi ? vn : en;
    }
    function isWebSource(value) {
        return /^https?:\/\/[^\s\/]+(?:[\/?#][^\s]*)?$/i.test(String(value || "").trim());
    }
    function openWebSource(value) {
        const source = String(value || "").trim();
        if (isWebSource(source))
            Qt.openUrlExternally(source);
    }
    function revealContent(item, force) {
        Qt.callLater(function () {
            if ((!force && !item.activeFocus) || !scroll.contentItem || !scroll.contentItem.contentItem)
                return;
            const viewport = scroll.contentItem;
            let ancestor = item;
            while (ancestor && ancestor !== viewport.contentItem)
                ancestor = ancestor.parent;
            if (!ancestor)
                return;
            const position = item.mapToItem(viewport.contentItem, 0, 0);
            let target = viewport.contentY;
            if (position.y < target)
                target = position.y;
            else if (position.y + item.height > target + scroll.availableHeight)
                target = position.y + item.height - scroll.availableHeight + 12;
            viewport.contentY = Math.max(0, Math.min(Math.max(0, viewport.contentHeight - scroll.availableHeight), target));
        });
    }
    Timer {
        id: focusRevealDelay
        interval: 30
        onTriggered: if (root.activeFocusItem)
            root.revealContent(root.activeFocusItem)
    }
    Connections {
        target: root
        function onActiveFocusItemChanged() {
            focusRevealDelay.restart();
        }
    }
    Connections {
        target: scroll.contentItem
        function onContentHeightChanged() {
            focusRevealDelay.restart();
        }
    }
    function openBook(id) {
        if (library.openBook(id)) {
            reading = true;
            zoom = 1;
            return true;
        }
        return false;
    }
    function showServiceEditor() {
        page = 4;
        worshipPage.edit(null);
    }
    function showReadAloudSettings() {
        readerPage.showReadAloudSettings();
    }
    function showBackupSettings() {
        root.reading = false;
        root.page = 3;
        Qt.callLater(() => backupSettings.focusRestore());
    }
    function openPrayerBook() {
        let book = library.books.find(function (b) {
            return b.title.indexOf("Manual") >= 0;
        });
        if (book)
            root.openBook(book.id);
    }
    function openRosarySource(pdfPage) {
        const source = library.books.find(b => b.id === "de25a84514bcbb9755de4d5be4d1439e71972339f4ad23d0a42e75948f7f05a1");
        if (source && root.openBook(source.id))
            library.pageNumber = pdfPage - 1;
    }
    function filteredBooks() {
        return library.books.filter(function (b) {
            return root.page !== 1 || (b.title.normalize("NFC").toLowerCase().indexOf(filter.normalize("NFC").trim().toLowerCase()) >= 0 && (root.bookTradition === "all" || b.tradition === root.bookTradition) && (root.bookLanguage === "all" || b.language === root.bookLanguage));
        });
    }
    // Books already being read come first, then books in the reader's language.
    function shelfBooks() {
        const preferred = root.vi ? "Tiếng Việt" : "English";
        const rank = b => b.lastRead ? 0 : b.language === preferred ? 1 : 2;
        const books = filteredBooks().map((book, order) => ({
                    book: book,
                    order: order
                }));
        books.sort((a, b) => rank(a.book) - rank(b.book) || a.order - b.order);
        const sorted = books.map(entry => entry.book);
        return root.page === 0 ? sorted.slice(0, 3) : sorted;
    }
    function traditionName(value) {
        let names = vi ? {
            catholic: "Công giáo",
            orthodox: "Chính Thống",
            anglican: "Anh giáo",
            protestant: "Tin Lành",
            shared: "Di sản chung",
            personal: "Sách cá nhân"
        } : {
            catholic: "Roman Catholic",
            orthodox: "Eastern Orthodox",
            anglican: "Anglican",
            protestant: "Protestant",
            shared: "Shared heritage",
            personal: "Personal import"
        };
        return names[value] || value;
    }
    Connections {
        target: library
        function onNotesChanged() {
            root.notesRevision++;
        }
        function onHighlightsChanged() {
            root.notesRevision++;
        }
        function onBookmarksChanged() {
            root.notesRevision++;
        }
    }
    FileDialog {
        id: importDialog
        title: root.words("Add a book", "Thêm sách")
        nameFilters: ["PDF documents (*.pdf)"]
        onAccepted: {
            if (library.importPdf(selectedFile.toString())) {
                root.page = 1;
                root.reading = false;
            }
        }
    }
    Dialog {
        id: editionDialog
        objectName: "editionDialog"
        modal: true
        title: root.words("About this edition", "Thông tin ấn bản")
        anchors.centerIn: parent
        width: Math.min(480, root.width - 48)
        height: Math.min(600, root.height - 48)
        standardButtons: Dialog.Close
        ScrollView {
            id: editionScroll
            anchors.fill: parent
            clip: true
            contentWidth: availableWidth
            ColumnLayout {
                width: editionScroll.availableWidth
                spacing: 14
                LLabel {
                    text: root.edition.title || ""
                    color: root.ink
                    font.bold: true
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                LLabel {
                    text: root.traditionName(root.edition.tradition) + " · " + (root.edition.language || "")
                    color: root.accent
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                LButton {
                    objectName: "editionSourceButton"
                    visible: root.isWebSource(root.edition.source)
                    text: root.words("Open source website", "Mở trang nguồn")
                    onClicked: root.openWebSource(root.edition.source)
                }
                LLabel {
                    text: root.edition.source || ""
                    color: root.muted
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                LLabel {
                    text: root.edition.rights || ""
                    color: root.muted
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
            }
        }
    }
    Dialog {
        id: noteDialog
        title: root.words("A note for this page", "Ghi chú cho trang này")
        modal: true
        anchors.centerIn: parent
        width: Math.min(480, root.width - 48)
        standardButtons: Dialog.Save | Dialog.Cancel
        LTextArea {
            id: noteField
            anchors.fill: parent
            placeholderText: root.words("What would you like to remember?", "Bạn muốn lưu lại điều gì?")
            wrapMode: TextEdit.Wrap
            implicitHeight: 150
        }
        onAccepted: {
            library.savePageNote(noteField.text);
            noteField.clear();
        }
    }
    LDialog {
        id: removeSavedHighlight
        property string uid: ""
        title: root.words("Remove this highlight and its reflection?", "Xóa đoạn tô sáng và suy ngẫm kèm theo?")
        modal: true
        anchors.centerIn: parent
        width: Math.min(480, root.width - 48)
        standardButtons: Dialog.Yes | Dialog.Cancel
        onAccepted: library.removeHighlight(uid)
    }
    Rectangle {
        x: root.width * .35
        y: -160
        width: root.width * .8
        height: 480
        radius: 240
        rotation: -18
        opacity: store.dark ? .12 : .5
        gradient: Gradient {
            GradientStop {
                position: 0
                color: "#c2dbe9"
            }
            GradientStop {
                position: 1
                color: "#edf0f4"
            }
        }
    }
    Rectangle {
        x: root.width - 390
        y: root.height - 320
        width: 500
        height: 500
        radius: 250
        color: "#dfcdb7"
        opacity: store.dark ? .06 : .22
    }
    RowLayout {
        anchors.fill: parent
        anchors.margins: root.compact ? 12 : 20
        spacing: 20
        GlassPanel {
            visible: !root.focusReading
            dark: store.dark
            Layout.preferredWidth: root.compact ? 72 : store.largeText ? 280 : 222
            Layout.fillHeight: true
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: root.compact ? 12 : 20
                spacing: 8
                RowLayout {
                    Layout.topMargin: 6
                    Layout.bottomMargin: 35
                    spacing: 10
                    Image {
                        source: "qrc:/assets/logo.svg"
                        Layout.preferredWidth: 36
                        Layout.preferredHeight: 36
                    }
                    Column {
                        visible: !root.compact
                        spacing: 1
                        Text {
                            textFormat: Text.PlainText
                            text: "lumen"
                            color: root.ink
                            font.family: "Georgia"
                            font.pixelSize: 28
                        }
                        Text {
                            textFormat: Text.PlainText
                            text: "A SPACE FOR FAITH"
                            color: root.muted
                            font.pixelSize: 8
                            font.letterSpacing: 1.6
                        }
                    }
                }
                Repeater {
                    model: [
                        {
                            label: root.tr("Today"),
                            icon: "home",
                            page: 0
                        },
                        {
                            label: root.words("Books & prayers", "Kinh sách"),
                            icon: "book",
                            page: 1
                        },
                        {
                            label: root.words("Church & worship", "Đi lễ & cộng đoàn"),
                            icon: "church",
                            page: 4
                        },
                        {
                            label: root.words("Guided Rosary", "Cùng đọc Mân Côi"),
                            icon: "rosary",
                            page: 6
                        },
                        {
                            label: root.words("Lives of saints", "Cuộc đời các thánh"),
                            icon: "saint",
                            page: 5
                        },
                        {
                            label: root.words("Reading notes", "Ghi chú đọc sách"),
                            icon: "bookmark",
                            page: 2
                        }
                    ]
                    delegate: LButton {
                        required property var modelData
                        required property int index
                        objectName: "nav" + modelData.page
                        Layout.fillWidth: true
                        Layout.preferredHeight: 48
                        highlighted: root.page === modelData.page && !root.reading
                        flat: true
                        text: root.compact ? "" : modelData.label
                        leading: true
                        icon.source: "qrc:/assets/icons/" + modelData.icon + ".svg"
                        Accessible.name: modelData.label
                        ToolTip.visible: hovered && root.compact
                        ToolTip.text: modelData.label
                        onClicked: {
                            root.page = modelData.page;
                            root.reading = false;
                        }
                    }
                }
                Item {
                    Layout.fillHeight: true
                }
                LLabel {
                    visible: !root.compact
                    text: root.words("Your books. Your own pace.", "Sách của bạn. Nhịp đọc của bạn.")
                    color: root.muted
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                    font.pixelSize: 12
                    Layout.bottomMargin: 10
                }
                LButton {
                    objectName: "settingsButton"
                    Layout.fillWidth: true
                    text: root.compact ? "" : root.tr("Settings")
                    leading: true
                    icon.source: "qrc:/assets/icons/settings.svg"
                    Accessible.name: root.tr("Settings")
                    flat: true
                    highlighted: root.page === 3 && !root.reading
                    onClicked: {
                        root.page = 3;
                        root.reading = false;
                    }
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 20
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 4
                visible: !root.reading || !root.focusReading
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 3
                    LLabel {
                        text: root.reading ? root.words("READING ROOM", "PHÒNG ĐỌC") : root.words("YOUR DAILY COMPANION", "ĐỒNG HÀNH MỖI NGÀY")
                        color: root.muted
                        font.pixelSize: 10
                        font.letterSpacing: 1.8
                    }
                    LLabel {
                        text: root.reading ? library.title : [root.words("A little space for the soul", "Một khoảng lặng cho tâm hồn"), root.words("Books & prayers", "Thư viện kinh sách"), root.words("Words to come back to", "Những điều muốn ghi nhớ"), root.tr("Settings"), root.words("Church & worship", "Đi lễ & cộng đoàn"), root.words("Lives of saints", "Cuộc đời các thánh"), root.words("Guided Rosary", "Cùng đọc Mân Côi")][root.page]
                        color: root.ink
                        font.family: "Georgia"
                        font.pixelSize: root.reading ? (root.compact ? 20 : 24) : (root.compact ? 24 : 30)
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }
                LButton {
                    visible: !root.reading && (root.page === 0 || root.page === 1)
                    text: root.compact ? "PDF" : root.words("Add a PDF", "Thêm sách PDF")
                    icon.source: "qrc:/assets/icons/plus.svg"
                    onClicked: importDialog.open()
                }
                LButton {
                    visible: root.reading
                    text: root.words("Library", "Thư viện")
                    onClicked: {
                        root.reading = false;
                        root.focusReading = false;
                        root.page = 1;
                    }
                }
            }
            ScrollView {
                id: scroll
                objectName: "mainContentScroll"
                onAvailableHeightChanged: focusRevealDelay.restart()
                visible: !root.reading && root.page !== 6
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentWidth: availableWidth
                ColumnLayout {
                    width: scroll.availableWidth
                    spacing: 22
                    GlassPanel {
                        id: quoteCard
                        visible: root.page === 0
                        dark: store.dark
                        Layout.fillWidth: true
                        implicitHeight: quoteColumn.implicitHeight + 40
                        readonly property var quote: {
                            library.dailyQuote;
                            return library.quoteIn(root.vi ? "vi" : "en");
                        }
                        ColumnLayout {
                            id: quoteColumn
                            anchors.fill: parent
                            anchors.margins: 20
                            spacing: 10
                            LLabel {
                                text: root.words("TODAY'S PRAYER · CATHOLIC TRADITION", "LỜI NGUYỆN HÔM NAY · TRUYỀN THỐNG CÔNG GIÁO")
                                color: root.accent
                                font.pixelSize: 11
                                font.letterSpacing: 1
                                font.bold: true
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                            Text {
                                textFormat: Text.PlainText
                                text: "“" + quoteCard.quote.text + "”"
                                color: root.ink
                                font.family: "Georgia"
                                font.pixelSize: root.compact ? 22 : 28
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                            LLabel {
                                text: quoteCard.quote.prayer + " · " + quoteCard.quote.source
                                color: root.muted
                                wrapMode: Text.Wrap
                                font.pixelSize: 12
                                Layout.fillWidth: true
                            }
                            Flow {
                                Layout.fillWidth: true
                                spacing: 8
                                LButton {
                                    objectName: "quoteListen"
                                    text: speech.active ? root.words("Stop voice", "Dừng đọc") : root.words("Listen", "Nghe lời nguyện")
                                    highlighted: true
                                    onClicked: {
                                        if (speech.active) {
                                            speech.stop();
                                            return;
                                        }
                                        speech.prepareLanguage(quoteCard.quote.locale);
                                        speech.read(quoteCard.quote.text);
                                    }
                                }
                                LButton {
                                    text: root.words("Another passage", "Trích đoạn khác")
                                    onClicked: {
                                        speech.stop();
                                        library.anotherQuote();
                                    }
                                }
                                LButton {
                                    objectName: "openPrayerBook"
                                    text: root.words("Explore the prayer book", "Sách kinh (tiếng Anh)")
                                    flat: true
                                    enabled: library.books.length > 0
                                    onClicked: root.openPrayerBook()
                                }
                                LLabel {
                                    visible: speech.error.length > 0 || speech.preparing
                                    text: speech.error || root.words("Preparing voice…", "Đang chuẩn bị giọng đọc…")
                                    color: root.muted
                                    height: 42
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }
                    }
                    JourneyCard {
                        visible: root.page === 0
                        Layout.fillWidth: true
                        ui: root
                        rosary: root.rosaryGuide
                        planner: root.worshipPlanner
                        bookCount: library.books.length
                    }
                    RowLayout {
                        visible: root.page === 0 || root.page === 1
                        Layout.fillWidth: true
                        LLabel {
                            readonly property bool resuming: library.books.some(b => !!b.lastRead)
                            text: root.page === 1 ? root.words("Saved on this device", "Đã lưu trên thiết bị") : resuming ? root.words("Continue reading", "Đọc tiếp") : root.words("Start with a book", "Bắt đầu với một cuốn sách")
                            color: root.ink
                            font.pixelSize: 19
                            font.bold: true
                            Layout.fillWidth: true
                        }
                        LLabel {
                            visible: root.page === 1
                            text: root.filteredBooks().length + root.words(" books", " cuốn sách")
                            color: root.muted
                            font.pixelSize: 12
                        }
                        LButton {
                            objectName: "allBooksButton"
                            visible: root.page === 0
                            flat: true
                            text: root.words("All books", "Xem tất cả sách")
                            onClicked: root.page = 1
                        }
                    }
                    GridLayout {
                        visible: root.page === 1
                        Layout.fillWidth: true
                        columns: width > 760 ? 3 : 1
                        columnSpacing: 12
                        rowSpacing: 10
                        LField {
                            Layout.fillWidth: true
                            placeholderText: root.words("Search your books…", "Tìm sách trong thư viện…")
                            onTextChanged: root.filter = text
                            Accessible.name: placeholderText
                        }
                        LCombo {
                            objectName: "bookTraditionFilter"
                            model: root.vi ? ["Tất cả truyền thống", "Công giáo", "Chính Thống", "Anh giáo", "Tin Lành", "Sách cá nhân"] : ["All traditions", "Roman Catholic", "Eastern Orthodox", "Anglican", "Protestant", "Personal imports"]
                            currentIndex: ["all", "catholic", "orthodox", "anglican", "protestant", "personal"].indexOf(root.bookTradition)
                            onActivated: root.bookTradition = ["all", "catholic", "orthodox", "anglican", "protestant", "personal"][currentIndex]
                            Accessible.name: root.words("Book tradition", "Truyền thống sách")
                        }
                        LCombo {
                            objectName: "bookLanguageFilter"
                            model: [root.words("All book languages", "Tất cả ngôn ngữ sách"), "Tiếng Việt", "English", root.words("Unknown", "Chưa rõ")]
                            currentIndex: ["all", "Tiếng Việt", "English", "Unknown"].indexOf(root.bookLanguage)
                            onActivated: root.bookLanguage = ["all", "Tiếng Việt", "English", "Unknown"][currentIndex]
                            Accessible.name: root.words("Book language", "Ngôn ngữ sách")
                        }
                    }
                    LLabel {
                        objectName: "noMatchingBooks"
                        visible: root.page === 1 && library.books.length > 0 && root.filteredBooks().length === 0
                        text: root.words("No books match these filters. Change the language or tradition, clear your search, or add your own PDF.", "Chưa có sách phù hợp. Hãy đổi ngôn ngữ hoặc truyền thống, xóa từ tìm kiếm, hoặc thêm PDF của bạn.")
                        color: root.muted
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    GridLayout {
                        visible: root.page === 0 || root.page === 1
                        columns: width > (root.page === 0 ? 860 : 1000) ? 3 : width > 650 ? 2 : 1
                        Layout.fillWidth: true
                        columnSpacing: 18
                        rowSpacing: 18
                        Repeater {
                            model: {
                                let books = library.books;
                                return root.shelfBooks();
                            }
                            delegate: GlassPanel {
                                required property var modelData
                                dark: store.dark
                                Layout.fillWidth: true
                                Layout.minimumWidth: 240
                                Layout.preferredWidth: 1
                                Layout.fillHeight: true
                                implicitHeight: Math.max(root.page === 0 ? 180 : 224, bookDetails.implicitHeight) + 40
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 20
                                    spacing: 20
                                    BookCover {
                                        Layout.preferredWidth: root.page === 0 ? 92 : 112
                                        Layout.preferredHeight: root.page === 0 ? 142 : 172
                                        warm: modelData.title.indexOf("Imitation") >= 0
                                        bookTitle: modelData.title.indexOf("Manual") >= 0 ? "A Manual\nof Prayers" : modelData.title.replace(" · 1888", "")
                                        subtitle: (modelData.year || "PDF") + " · " + modelData.language
                                    }
                                    ColumnLayout {
                                        id: bookDetails
                                        Layout.fillWidth: true
                                        spacing: 10
                                        LLabel {
                                            text: "PDF · " + modelData.pages + root.words(" pages", " trang")
                                            color: root.muted
                                            font.pixelSize: root.font.pixelSize - 2
                                        }
                                        LLabel {
                                            text: root.traditionName(modelData.tradition) + " · " + modelData.language
                                            color: root.accent
                                            font.pixelSize: root.font.pixelSize - 1
                                            wrapMode: Text.Wrap
                                            Layout.fillWidth: true
                                        }
                                        LLabel {
                                            text: modelData.title
                                            color: root.ink
                                            font.pixelSize: 17
                                            font.bold: true
                                            wrapMode: Text.Wrap
                                            Layout.fillWidth: true
                                        }
                                        LLabel {
                                            text: modelData.lastRead ? root.words("Continue at page ", "Đọc tiếp trang ") + (modelData.page + 1) : root.words("Ready to read offline", "Sẵn sàng đọc ngoại tuyến")
                                            color: root.muted
                                            font.pixelSize: root.font.pixelSize - 1
                                            wrapMode: Text.Wrap
                                            Layout.fillWidth: true
                                        }
                                        ProgressBar {
                                            id: bookProgress
                                            visible: !!modelData.lastRead
                                            Layout.fillWidth: true
                                            value: modelData.lastRead ? (modelData.page + 1) / modelData.pages : 0
                                            implicitHeight: 4
                                            background: Rectangle {
                                                color: "#dce4ed"
                                                radius: 2
                                            }
                                            contentItem: Item {
                                                Rectangle {
                                                    height: 4
                                                    width: parent.width * bookProgress.visualPosition
                                                    radius: 2
                                                    color: root.accent
                                                }
                                            }
                                        }
                                        LButton {
                                            text: modelData.lastRead ? root.tr("Continue reading") : root.words("Open book", "Mở sách")
                                            onClicked: root.openBook(modelData.id)
                                        }
                                        LButton {
                                            text: root.words("Edition & source", "Ấn bản & nguồn")
                                            flat: true
                                            onClicked: {
                                                root.edition = modelData;
                                                editionDialog.open();
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    WorshipPage {
                        id: worshipPage
                        visible: root.page === 4
                        Layout.fillWidth: true
                        ui: root
                        planner: worship
                    }
                    SaintsPage {
                        visible: root.page === 5
                        Layout.fillWidth: true
                        ui: root
                        content: faith
                    }
                    GlassPanel {
                        visible: (root.page === 0 || root.page === 1) && library.books.length === 0
                        dark: store.dark
                        Layout.fillWidth: true
                        implicitHeight: 160
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 24
                            LLabel {
                                text: root.words("Build your own prayer library", "Tạo thư viện kinh sách của bạn")
                                color: root.ink
                                font.pixelSize: 20
                            }
                            LLabel {
                                text: root.words("Add a PDF. Lumen keeps a copy ready for offline reading.", "Thêm tệp PDF. Lumen lưu bản sao để bạn đọc cả khi không có mạng.")
                                color: root.muted
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                            LButton {
                                text: root.words("Add your first book", "Thêm cuốn sách đầu tiên")
                                onClicked: importDialog.open()
                            }
                        }
                    }
                    LLabel {
                        visible: root.page === 1
                        text: root.words("Each book keeps its original language and tradition. The Vietnamese Bible is a Protestant translation. Historical prayer books are not current local liturgical editions.", "Mỗi sách giữ ngôn ngữ và truyền thống riêng. Kinh Thánh tiếng Việt trong thư viện là bản dịch Tin Lành. Sách kinh lịch sử không phải ấn bản phụng vụ hiện hành tại giáo xứ.")
                        color: root.muted
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                        font.pixelSize: 12
                    }
                    ColumnLayout {
                        id: notesPage
                        visible: root.page === 2
                        Layout.fillWidth: true
                        spacing: 14
                        readonly property var notes: {
                            let revision = root.notesRevision;
                            return library.allNotes();
                        }
                        readonly property var highlights: {
                            let revision = root.notesRevision;
                            return library.allHighlights();
                        }
                        readonly property var bookmarks: {
                            let revision = root.notesRevision;
                            return library.allBookmarks();
                        }
                        readonly property bool empty: !notes.length && !highlights.length && !bookmarks.length
                        GlassPanel {
                            objectName: "notesEmptyState"
                            visible: notesPage.empty
                            dark: store.dark
                            Layout.fillWidth: true
                            implicitHeight: emptyNotes.implicitHeight + 40
                            ColumnLayout {
                                id: emptyNotes
                                anchors.fill: parent
                                anchors.margins: 20
                                spacing: 12
                                LLabel {
                                    text: root.words("Nothing saved yet", "Chưa có điều gì được lưu")
                                    color: root.ink
                                    font.pixelSize: 20
                                    font.family: "Georgia"
                                    wrapMode: Text.Wrap
                                    Layout.fillWidth: true
                                }
                                LLabel {
                                    text: root.words("While reading, press Bookmark to keep a page or Note to write about it. To highlight a passage, open Tools and choose Select text.", "Khi đọc sách, bấm “Đánh dấu” để giữ lại trang hoặc “Ghi chú” để viết vài dòng. Muốn tô sáng một đoạn, mở “Công cụ” rồi chọn “Chọn chữ”.")
                                    color: root.muted
                                    wrapMode: Text.Wrap
                                    Layout.fillWidth: true
                                }
                                LButton {
                                    text: root.words("Open the library", "Mở thư viện")
                                    highlighted: true
                                    onClicked: root.page = 1
                                }
                            }
                        }
                        LLabel {
                            visible: notesPage.notes.length > 0
                            text: root.words("Page notes", "Ghi chú theo trang")
                            color: root.ink
                            font.pixelSize: 20
                            Layout.fillWidth: true
                        }
                        Repeater {
                            model: notesPage.notes
                            delegate: GlassPanel {
                                required property var modelData
                                Layout.fillWidth: true
                                dark: store.dark
                                implicitHeight: noteContent.implicitHeight + 32
                                ColumnLayout {
                                    id: noteContent
                                    anchors.fill: parent
                                    anchors.margins: 16
                                    LLabel {
                                        text: modelData.title + " · " + root.words("Page ", "Trang ") + (modelData.page + 1)
                                        color: root.muted
                                        wrapMode: Text.Wrap
                                        Layout.fillWidth: true
                                    }
                                    LLabel {
                                        text: modelData.note
                                        textFormat: Text.PlainText
                                        color: root.ink
                                        wrapMode: Text.Wrap
                                        Layout.fillWidth: true
                                    }
                                    LButton {
                                        text: root.words("Return to page", "Đến trang")
                                        onClicked: {
                                            const target = modelData.page;
                                            if (root.openBook(modelData.id))
                                                library.pageNumber = target;
                                        }
                                    }
                                }
                            }
                        }
                        LLabel {
                            visible: notesPage.bookmarks.length > 0
                            text: root.words("Bookmarked pages", "Trang đã đánh dấu")
                            color: root.ink
                            font.pixelSize: 20
                            Layout.fillWidth: true
                        }
                        Repeater {
                            model: notesPage.bookmarks
                            delegate: LButton {
                                required property var modelData
                                Layout.fillWidth: true
                                leading: true
                                text: modelData.title + root.words(" · Page ", " · Trang ") + (modelData.page + 1)
                                onClicked: {
                                    const target = modelData.page;
                                    if (root.openBook(modelData.id))
                                        library.pageNumber = target;
                                }
                            }
                        }
                        LLabel {
                            visible: notesPage.highlights.length > 0
                            text: root.words("Your highlighted passages", "Những đoạn bạn đã tô sáng")
                            color: root.ink
                            font.pixelSize: 20
                            Layout.fillWidth: true
                        }
                        Repeater {
                            model: notesPage.highlights
                            delegate: HighlightCard {
                                required property var modelData
                                Layout.fillWidth: true
                                ui: root
                                entry: modelData
                                onOpenRequested: {
                                    const target = modelData.page;
                                    if (root.openBook(modelData.id))
                                        library.pageNumber = target;
                                }
                                onRemoveRequested: {
                                    removeSavedHighlight.uid = modelData.uid;
                                    removeSavedHighlight.open();
                                }
                            }
                        }
                    }
                    GlassPanel {
                        visible: root.page === 3
                        dark: store.dark
                        Layout.fillWidth: true
                        implicitHeight: settingsContent.implicitHeight + 48
                        ColumnLayout {
                            id: settingsContent
                            anchors.fill: parent
                            anchors.margins: 24
                            spacing: 22
                            LLabel {
                                text: root.words("Make this space yours", "Không gian đọc của bạn")
                                color: root.ink
                                font.pixelSize: 21
                                font.family: "Georgia"
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    LLabel {
                                        text: root.tr("Dark mode")
                                        color: root.ink
                                        font.bold: true
                                    }
                                    LLabel {
                                        text: root.words("A softer reading space after sunset", "Dịu mắt hơn khi đọc vào buổi tối")
                                        color: root.muted
                                        wrapMode: Text.Wrap
                                        Layout.fillWidth: true
                                    }
                                }
                                GlassToggle {
                                    objectName: "darkToggle"
                                    checked: store.dark
                                    Accessible.name: root.tr("Dark mode")
                                    onToggled: store.dark = checked
                                }
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    LLabel {
                                        text: root.words("Larger interface text", "Chữ giao diện lớn hơn")
                                        color: root.ink
                                        font.bold: true
                                    }
                                    LLabel {
                                        text: root.words("Enlarge menus and controls. PDF pages have their own zoom.", "Tăng cỡ chữ cho menu và điều khiển. Trang PDF có mức phóng to riêng.")
                                        color: root.muted
                                        wrapMode: Text.Wrap
                                        Layout.fillWidth: true
                                    }
                                }
                                GlassToggle {
                                    objectName: "largeTextToggle"
                                    checked: store.largeText
                                    Accessible.name: root.words("Larger interface text", "Chữ giao diện lớn hơn")
                                    onToggled: store.largeText = checked
                                }
                            }
                            RowLayout {
                                LLabel {
                                    text: root.tr("Language")
                                    color: root.ink
                                    Layout.fillWidth: true
                                }
                                LCombo {
                                    objectName: "interfaceLanguageSelector"
                                    model: [
                                        {
                                            code: "en",
                                            name: "English"
                                        },
                                        {
                                            code: "es",
                                            name: "Español"
                                        },
                                        {
                                            code: "pt",
                                            name: "Português"
                                        },
                                        {
                                            code: "fr",
                                            name: "Français"
                                        },
                                        {
                                            code: "it",
                                            name: "Italiano"
                                        },
                                        {
                                            code: "de",
                                            name: "Deutsch"
                                        },
                                        {
                                            code: "pl",
                                            name: "Polski"
                                        },
                                        {
                                            code: "fil",
                                            name: "Filipino"
                                        },
                                        {
                                            code: "vi",
                                            name: "Tiếng Việt"
                                        }
                                    ]
                                    textRole: "name"
                                    valueRole: "code"
                                    currentIndex: ["en", "es", "pt", "fr", "it", "de", "pl", "fil", "vi"].indexOf(store.language)
                                    onActivated: store.language = currentValue
                                }
                            }
                            LLabel {
                                text: root.words("PDF files keep the language of their original edition. Daily prayer excerpts currently use traditional English prayers.", "Tệp PDF giữ ngôn ngữ của ấn bản gốc. Trích đoạn hằng ngày hiện lấy từ kinh truyền thống bằng tiếng Anh.")
                                color: root.muted
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                        }
                    }
                    BackupPanel {
                        id: backupSettings
                        visible: root.page === 3 && service !== null
                        Layout.fillWidth: true
                        ui: root
                        service: typeof backup !== "undefined" ? backup : null
                    }
                    LLabel {
                        visible: library.error.length > 0
                        text: library.error
                        color: store.dark ? "#ffc2b7" : "#973c39"
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                    Item {
                        Layout.preferredHeight: 20
                    }
                }
            }
            RosaryPage {
                visible: !root.reading && root.page === 6
                Layout.fillWidth: true
                Layout.fillHeight: true
                ui: root
                controller: rosary
                speech: root.speechController
            }
            ReaderPage {
                id: readerPage
                visible: root.reading
                Layout.fillWidth: true
                Layout.fillHeight: true
                ui: root
                library: root.bookStore
                onNoteRequested: noteDialog.open()
            }
        }
    }
    Shortcut {
        sequence: "Escape"
        enabled: !readerPage.annotationDialogOpen && !backupSettings.modalOpen
        onActivated: {
            if (root.focusReading)
                root.focusReading = false;
            else
                root.reading = false;
        }
    }
    Shortcut {
        sequence: "Ctrl+O"
        enabled: !readerPage.annotationDialogOpen && !backupSettings.modalOpen
        onActivated: importDialog.open()
    }
    onClosing: function (close) {
        if (typeof backup !== "undefined" && backup.busy) {
            close.accepted = false;
            backup.cancel();
        }
    }
}
