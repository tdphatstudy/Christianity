#include "AppStore.h"
#include "BackupController.h"
#include "FaithContent.h"
#include "LibraryStore.h"
#include "PdfImages.h"
#include "RosaryController.h"
#include "SpeechController.h"
#include "WorshipStore.h"
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QLockFile>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickImageProvider>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle("Basic");
    QCoreApplication::setOrganizationName("LumenCommunity");
    QCoreApplication::setApplicationName("Lumen");
    app.setWindowIcon(QIcon(QStringLiteral(":/assets/logo.svg")));
    const auto args = app.arguments();
    if (args.contains("--capture"))
    {
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope,
                           qEnvironmentVariable("LUMEN_DATA_DIR", QStandardPaths::writableLocation(
                                                                      QStandardPaths::TempLocation)) +
                               "/capture-settings");
    }
    const auto dataDirectory = qEnvironmentVariable(
        "LUMEN_DATA_DIR", QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    const bool dataFolderAvailable = QDir().mkpath(dataDirectory);
    QLockFile sessionLock(dataDirectory + "/lumen-session.lock");
    sessionLock.setStaleLockTime(0);
    QString startupError;
    if (!dataFolderAvailable)
        startupError = "Cannot create Lumen's library folder. Check folder permissions and available space.";
    else if (QDir(QFileInfo(dataDirectory).canonicalFilePath()).isRoot())
        startupError = "Choose a dedicated Lumen data folder, not the root of a drive.";
    else if (!sessionLock.tryLock())
        startupError =
            sessionLock.error() == QLockFile::LockFailedError
                ? "Lumen is already using this library. Close the other Lumen window before opening it again."
                : "Cannot lock the library folder. Check folder permissions before trying again.";
    else
    {
        QSettings settings;
        startupError = BackupArchive::applyPending(dataDirectory, settings);
    }
    if (!startupError.isEmpty())
    {
        qCritical().noquote() << startupError;
        BackupController recoveryAction(dataDirectory);
        QQmlApplicationEngine recovery;
        recovery.rootContext()->setContextProperty("startupError", startupError);
        recovery.rootContext()->setContextProperty("recoveryAction", &recoveryAction);
        recovery.rootContext()->setContextProperty(
            "canDiscardRestore", sessionLock.isLocked() && BackupArchive::hasPending(dataDirectory) &&
                                     !QFileInfo::exists(dataDirectory + "/restore-journal.json"));
        recovery.rootContext()->setContextProperty(
            "dataFolderUrl",
            QUrl::fromLocalFile(QFileInfo(dataDirectory).isDir() ? dataDirectory
                                                                 : QFileInfo(dataDirectory).absolutePath()));
        recovery.loadData(R"(
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
ApplicationWindow {
    visible: true; width: 680; height: 420; title: "Lumen · Library recovery"
    font.family: "Segoe UI"
    ColumnLayout {
        anchors.fill: parent; anchors.margins: 28; spacing: 20
        Label { text: "Your library needs attention / Cần kiểm tra thư viện"; font.pixelSize: 20; wrapMode: Text.Wrap; Layout.fillWidth: true }
        ScrollView {
            Layout.fillWidth: true; Layout.fillHeight: true; contentWidth: availableWidth; clip: true
            Label { width: parent.width; text: startupError; textFormat: Text.PlainText; wrapMode: Text.Wrap }
        }
        Flow {
            Layout.fillWidth: true; spacing: 8
            Button { visible: canDiscardRestore; text: "Cancel restore and close / Hủy khôi phục và đóng"; onClicked: { if (recoveryAction.cancelPreparedRestore()) Qt.quit(); } }
            Button { text: "Open data folder / Mở thư mục dữ liệu"; onClicked: Qt.openUrlExternally(dataFolderUrl) }
            Button { text: "Close / Đóng"; onClicked: Qt.quit() }
        }
    }
}
)");
        const int errorCapture = args.indexOf("--capture");
        if (errorCapture > 0 && errorCapture + 1 < args.size() && !recovery.rootObjects().isEmpty())
        {
            auto *window = qobject_cast<QQuickWindow *>(recovery.rootObjects().first());
            QTimer::singleShot(1500, &app, [window, &app, args, errorCapture] {
                app.exit(window && window->grabWindow().save(args[errorCapture + 1]) ? 3 : 4);
            });
        }
        return recovery.rootObjects().isEmpty() ? 3 : app.exec();
    }
    BackupController backup(dataDirectory);
    AppStore store;
    if (args.contains("--capture"))
    {
        store.setDark(args.contains("--dark"));
        store.setLargeText(args.contains("--large-text"));
        const int journey = args.indexOf("--journey");
        store.setJourney(journey > 0 && journey + 1 < args.size() ? args[journey + 1] : "daily");
        const int language = args.indexOf("--language");
        store.setLanguage(language > 0 && language + 1 < args.size() ? args[language + 1] : "en");
    }
    LibraryStore library;
    FaithContent faith;
    WorshipStore worship;
    SpeechController speech;
    RosaryController rosary;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("store", &store);
    engine.rootContext()->setContextProperty("library", &library);
    engine.rootContext()->setContextProperty("faith", &faith);
    engine.rootContext()->setContextProperty("worship", &worship);
    engine.rootContext()->setContextProperty("speech", &speech);
    engine.rootContext()->setContextProperty("backup", &backup);
    engine.rootContext()->setContextProperty("rosary", &rosary);
    engine.addImageProvider("pdf", new PdfImages(&library));
    engine.load(QUrl(QStringLiteral("qrc:/Lumen/qml/Main.qml")));
    const int capture = args.indexOf("--capture");
    if (capture > 0 && capture + 1 < args.size() && !engine.rootObjects().isEmpty())
    {
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        const int page = args.indexOf("--page");
        if (page > 0 && page + 1 < args.size())
            window->setProperty("page", args[page + 1].toInt());
        const int bookLanguage = args.indexOf("--book-language");
        const QString selectedLanguage =
            bookLanguage > 0 && bookLanguage + 1 < args.size() ? args[bookLanguage + 1] : "all";
        window->setProperty("bookLanguage", selectedLanguage);
        const int size = args.indexOf("--size");
        if (size > 0 && size + 1 < args.size())
        {
            const auto parts = args[size + 1].split('x');
            if (parts.size() == 2)
                window->resize(parts[0].toInt(), parts[1].toInt());
        }
        if (args.contains("--reader") && !library.books().isEmpty())
        {
            auto selectedBook = library.books().first().toMap();
            for (const auto &value : library.books())
            {
                const auto book = value.toMap();
                if (book.value("language").toString() == selectedLanguage)
                {
                    selectedBook = book;
                    break;
                }
            }
            library.openBook(selectedBook.value("id").toString());
            library.setPageNumber(30);
            window->setProperty("reading", true);
        }
        if (args.contains("--service-editor"))
            QMetaObject::invokeMethod(window, "showServiceEditor");
        if (args.contains("--speech-settings"))
            QMetaObject::invokeMethod(window, "showReadAloudSettings");
        if (args.contains("--backup-settings"))
        {
            QMetaObject::invokeMethod(window, "showBackupSettings");
            QTimer::singleShot(200, window,
                               [window] { QMetaObject::invokeMethod(window, "showBackupSettings"); });
        }
        if (args.contains("--rosary"))
            window->setProperty("page", 6);
        // Hidden capture processes need a first frame to polish layouts before the
        // debounced PDF raster request can use the final viewport dimensions.
        QTimer::singleShot(0, window, [window] { window->grabWindow(); });
        QTimer::singleShot(1500, &app, [window, &app, args, capture] {
            if (args.contains("--reader"))
            {
                QList<QQuickItem *> pending{window->contentItem()};
                while (!pending.isEmpty())
                {
                    auto *item = pending.takeLast();
                    if (item->objectName() == "pdfPageImage")
                        qInfo() << "PDF capture resolution:" << item->property("sourceSize")
                                << "target:" << item->property("renderWidth")
                                << "display width:" << item->width();
                    pending.append(item->childItems());
                }
            }
            app.exit(window->grabWindow().save(args[capture + 1]) ? 0 : 2);
        });
    }
    return engine.rootObjects().isEmpty() ? -1 : app.exec();
}
