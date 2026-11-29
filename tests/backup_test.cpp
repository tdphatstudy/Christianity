#include "AppStore.h"
#include "BackupArchive.h"
#include "BackupArchive_p.h"
#include "LibraryStore.h"
#include "WorshipStore.h"
#include <QCryptographicHash>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLockFile>
#include <QPainter>
#include <QPdfWriter>
#include <QProcess>
#include <QSettings>
#include <QTemporaryDir>
#include <QUuid>
#include <QtTest>
#ifdef Q_OS_WIN
#include <QtCore/qt_windows.h>
#endif

namespace
{
QJsonObject readObject(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}
bool writeObject(const QString &path, const QJsonObject &object)
{
    QFile file(path);
    const auto bytes = QJsonDocument(object).toJson();
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}
QByteArray bytes(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}
bool writeBytes(const QString &path, const QByteArray &data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}
bool writeBackupObject(const QString &folder, const QJsonObject &object)
{
    if (!writeObject(folder + "/lumen-backup.json", object))
        return false;
    const auto hash =
        QCryptographicHash::hash(bytes(folder + "/lumen-backup.json"), QCryptographicHash::Sha256).toHex();
    return writeBytes(folder + "/lumen-backup.sha256", hash + '\n');
}
const QStringList managed{"books",
                          "audio",
                          "library.sqlite",
                          "lumen.sqlite",
                          "worship.json",
                          "library.sqlite-wal",
                          "library.sqlite-shm",
                          "library.sqlite-journal",
                          "lumen.sqlite-wal",
                          "lumen.sqlite-shm",
                          "lumen.sqlite-journal"};
QProcessEnvironment applicationEnvironment(const QString &directory)
{
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert("LUMEN_DATA_DIR", directory);
    environment.insert("QT_QUICK_BACKEND", "software");
    environment.insert("QT_QPA_PLATFORM", "offscreen");
    environment.insert("QT_FORCE_STDERR_LOGGING", "1");
#ifdef Q_OS_WIN
    environment.insert("QT_QPA_FONTDIR", qEnvironmentVariable("WINDIR") + "/Fonts");
#endif
    return environment;
}
} // namespace

class BackupTest : public QObject
{
    Q_OBJECT
    QTemporaryDir source, destination;
    QString archivePath, bookId;
    QJsonObject archive;
    QJsonObject preferences;
    QByteArray audioFixture;
  private slots:
    void initTestCase()
    {
        QVERIFY(source.isValid() && destination.isValid());
        QCoreApplication::setOrganizationName("LumenBackupTests");
        QCoreApplication::setApplicationName("BackupTests");
        qputenv("LUMEN_DATA_DIR", source.path().toUtf8());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, source.path());
        AppStore text;
        LibraryStore library;
        WorshipStore worship(source.path());
        QVERIFY2(text.error().isEmpty(), qPrintable(text.error()));
        QVERIFY2(library.error().isEmpty(), qPrintable(library.error()));
        text.setLanguage("vi");
        text.setContentLanguage("vi");
        text.setDark(true);
        text.setReaderFit("width");
        QVERIFY(text.openItem("morning"));
        text.saveProgress(12);
        text.toggleBookmark();
        text.addHighlight(0, 8, text.currentBody().left(8), QString::fromUtf8("Ghi chú kinh sáng"));
        bookId = library.books().first().toMap()["id"].toString();
        QVERIFY(library.openBook(bookId));
        library.setPageNumber(30);
        library.savePageNote(QString::fromUtf8("Đọc lại cùng gia đình — ghi chú riêng tư"));
        QVERIFY(library.toggleBookmark());
        const auto selected = library.selectTextOffsets(1, 25);
        QVERIFY(!selected.isEmpty());
        QVERIFY(library.saveHighlight(selected, "sage", QString::fromUtf8("Cầu nguyện và suy ngẫm")));
        QVERIFY(worship.saveService(QString::fromUtf8("Giáo xứ gia đình"), 7, "08:00", "Local address",
                                    "Parish bulletin"));
        const auto personalPath = source.filePath(QString::fromUtf8("Sách gia đình — bản riêng.pdf"));
        {
            QPdfWriter writer(personalPath);
            writer.setPageSize(QPageSize(QPageSize::A4));
            QPainter painter(&writer);
            painter.drawText(100, 100, "Personal library backup fixture");
        }
        QVERIFY(library.importPdf(personalPath));
        audioFixture = QByteArray(3200, 0);
        QByteArray wave;
        QDataStream header(&wave, QIODevice::WriteOnly);
        header.setByteOrder(QDataStream::LittleEndian);
        header.writeRawData("RIFF", 4);
        header << quint32(audioFixture.size() + 36);
        header.writeRawData("WAVEfmt ", 8);
        header << quint32(16) << quint16(1) << quint16(1) << quint32(16000) << quint32(32000) << quint16(2)
               << quint16(16);
        header.writeRawData("data", 4);
        header << quint32(audioFixture.size());
        wave.append(audioFixture);
        audioFixture = wave;
        const auto audioPath = source.filePath(QString::fromUtf8("Bản thu cầu nguyện.wav"));
        QVERIFY(writeBytes(audioPath, audioFixture));
        QVERIFY(text.addLocalAudio(audioPath)); // Register only; never play sound in this suite.
        QSettings settings;
        settings.setValue("speech/voice/vi", "vivos:2");
        settings.setValue("speech/volume", .5);
        settings.setValue("speech/curatedVoice/vi", true);
        settings.setValue("rosary/set-v1", "luminous");
        settings.setValue("rosary/step-v1/luminous", 35);
        settings.setValue("rosary/step-v1/joyful", 74);
        preferences = BackupArchive::settingsSnapshot(settings);
        const auto result = BackupArchive::create(source.path(), destination.path(), preferences);
        QVERIFY2(result.ok(), qPrintable(result.error));
        archivePath = result.path;
        archive = readObject(archivePath + "/lumen-backup.json");
        QCOMPARE(archive["version"].toInt(), 1);
    }
    void fullRoundTripIsPortableAndLossless()
    {
        QTemporaryDir target, reexport;
        QVERIFY(target.isValid() && reexport.isValid());
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, target.path());
        QSettings settings;
        settings.setValue("language", "en");
        settings.setValue("unrelated-key", "keep");
        settings.sync();
        QVERIFY2(settings.status() == QSettings::NoError, qPrintable(settings.fileName()));
        QString error;
        const auto summary = BackupArchive::inspect(archivePath, &error);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QCOMPARE(summary["books"].toInt(), 9);
        QCOMPARE(summary["highlights"].toInt(), 1);
        QCOMPARE(summary["bookmarks"].toInt(), 1);
        QCOMPARE(summary["services"].toInt(), 1);
        QCOMPARE(summary["textAnnotations"].toInt(), 1);
        QCOMPARE(summary["textBookmarks"].toInt(), 1);
        QCOMPARE(summary["audioFiles"].toInt(), 1);
        const auto prepared = BackupArchive::prepare(archivePath, target.path());
        QVERIFY2(prepared.ok(), qPrintable(prepared.error));
        QVERIFY(BackupArchive::hasPending(target.path()));
        QVERIFY(!QFile::exists(target.filePath("library.sqlite")));
        const auto applied = BackupArchive::applyPending(target.path(), settings);
        QVERIFY2(applied.isEmpty(), qPrintable(applied));
        QVERIFY(!BackupArchive::hasPending(target.path()));
        QCOMPARE(settings.value("language").toString(), QString("vi"));
        QCOMPARE(settings.value("speech/voice/vi").toString(), QString("vivos:2"));
        QVERIFY(settings.value("speech/curatedVoice/vi").toBool());
        QCOMPARE(settings.value("rosary/set-v1").toString(), QString("luminous"));
        QCOMPARE(settings.value("rosary/step-v1/luminous").toInt(), 35);
        QCOMPARE(settings.value("rosary/step-v1/joyful").toInt(), 74);
        QCOMPARE(settings.value("unrelated-key").toString(), QString("keep"));
        const auto exported =
            BackupArchive::create(target.path(), reexport.path(), BackupArchive::settingsSnapshot(settings));
        QVERIFY2(exported.ok(), qPrintable(exported.error));
        const auto restored = readObject(exported.path + "/lumen-backup.json");
        QCOMPARE(restored["databases"], archive["databases"]);
        QCOMPARE(restored["worship"], archive["worship"]);
        QCOMPARE(restored["settings"], archive["settings"]);
        QCOMPARE(restored["files"], archive["files"]);
        qputenv("LUMEN_DATA_DIR", target.path().toUtf8());
        {
            AppStore text;
            LibraryStore library;
            WorshipStore worship(target.path());
            QCOMPARE(library.books().size(), 9);
            QVERIFY(library.openBook(bookId));
            QCOMPARE(library.pageNumber(), 30);
            QVERIFY(library.pageBookmarked());
            QCOMPARE(library.pageNotes().first().toMap()["note"].toString(),
                     QString::fromUtf8("Đọc lại cùng gia đình — ghi chú riêng tư"));
            QCOMPARE(library.pageHighlights().size(), 1);
            QVERIFY(library.pageHighlights().first().toMap()["verified"].toBool());
            QCOMPARE(worship.services().first().toMap()["name"].toString(),
                     QString::fromUtf8("Giáo xứ gia đình"));
            QVERIFY(text.openItem("morning"));
            QCOMPARE(text.progress(), 12);
            QVERIFY(text.bookmarked());
            QCOMPARE(text.highlights().size(), 1);
            QCOMPARE(text.audioItems().size(), 1);
            const auto restoredAudio = text.audioItems().first().toMap();
            QVERIFY(restoredAudio["available"].toBool());
            QVERIFY(restoredAudio["path"].toString().startsWith(target.path() + "/audio/"));
            QCOMPARE(bytes(restoredAudio["path"].toString()), audioFixture);
        }
    }
    void invalidMetadataNeverChangesCurrentData_data()
    {
        QTest::addColumn<QString>("kind");
        for (const auto &kind : {"future-version", "path-traversal", "duplicate-file", "invalid-settings",
                                 "invalid-schedule", "invalid-book-page", "extra-table"})
            QTest::newRow(kind) << QString(kind);
    }
    void invalidMetadataNeverChangesCurrentData()
    {
        QFETCH(QString, kind);
        QTemporaryDir bad, target;
        auto modified = archive;
        if (kind == "future-version")
            modified["version"] = 9;
        if (kind == "path-traversal" || kind == "duplicate-file")
        {
            auto files = modified["files"].toArray();
            if (kind == "path-traversal")
            {
                auto file = files[0].toObject();
                file["path"] = "../outside.pdf";
                files[0] = file;
            }
            else
                files.append(files[0]);
            modified["files"] = files;
        }
        if (kind == "invalid-settings")
            modified["settings"] = QJsonObject{{"fontSize", 1000000}};
        if (kind == "invalid-schedule")
            modified["worship"] = QJsonObject{{"format", 1}, {"services", QJsonArray{42}}};
        if (kind == "invalid-book-page" || kind == "extra-table")
        {
            auto databases = modified["databases"].toObject();
            auto library = databases["library.sqlite"].toObject();
            if (kind == "extra-table")
                library["run_this_sql"] = QJsonArray{};
            else
            {
                auto rows = library["books"].toArray();
                auto row = rows[0].toArray();
                row[4] = 99999999;
                rows[0] = row;
                library["books"] = rows;
            }
            databases["library.sqlite"] = library;
            modified["databases"] = databases;
        }
        QVERIFY(writeBackupObject(bad.path(), modified));
        QVERIFY(writeBytes(target.filePath("library.sqlite"), "keep-current-data"));
        const auto result = BackupArchive::prepare(bad.path(), target.path());
        QVERIFY(!result.ok());
        QCOMPARE(bytes(target.filePath("library.sqlite")), QByteArray("keep-current-data"));
        QVERIFY(!BackupArchive::hasPending(target.path()));
    }
    void missingOrChangedAssetIsRejected_data()
    {
        QTest::addColumn<bool>("changed");
        QTest::newRow("missing") << false;
        QTest::newRow("changed-same-size") << true;
    }
    void missingOrChangedAssetIsRejected()
    {
        QFETCH(bool, changed);
        QTemporaryDir bad, target;
        QVERIFY(writeBackupObject(bad.path(), archive));
        if (changed)
        {
            const auto relative = archive["files"].toArray()[0].toObject()["path"].toString();
            auto data = bytes(archivePath + "/" + relative);
            QVERIFY(data.size() > 100);
            data[100] = char(data[100] ^ 1);
            QVERIFY(writeBytes(bad.filePath(relative), data));
        }
        const auto result = BackupArchive::prepare(bad.path(), target.path());
        QVERIFY(!result.ok());
        QVERIFY(!BackupArchive::hasPending(target.path()));
        QVERIFY(!QFile::exists(target.filePath("library.sqlite")));
    }
    void cancellationNeverPublishesPartialArchive()
    {
        QTemporaryDir output;
        std::atomic_bool cancel(true);
        const auto result = BackupArchive::create(source.path(), output.path(), preferences, {}, &cancel);
        QVERIFY(!result.ok());
        QVERIFY(
            QDir(output.path()).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot).isEmpty());
    }
    void failedWriteNeverPublishesAnIncompleteLibrary()
    {
        QTemporaryDir output;
        bool blocked = false;
        const auto obstruct = [&](int) {
            if (blocked)
                return;
            const auto work =
                QDir(output.path())
                    .entryList({".Lumen-backup-*.writing"}, QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot);
            if (!work.isEmpty())
                blocked = writeBytes(output.filePath(work.first() + "/audio"), "not-a-directory");
        };
        const auto result = BackupArchive::create(source.path(), output.path(), preferences, obstruct);
        QVERIFY(blocked);
        QVERIFY(!result.ok());
        QVERIFY(result.error.contains("Cannot back up"));
        QVERIFY(
            QDir(output.path()).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot).isEmpty());
    }
    void changedMetadataFailsItsChecksum()
    {
        QTemporaryDir bad, target;
        QVERIFY(writeBackupObject(bad.path(), archive));
        auto modified = archive;
        modified["created"] = "changed-after-export";
        QVERIFY(writeObject(bad.filePath("lumen-backup.json"), modified));
        const auto result = BackupArchive::prepare(bad.path(), target.path());
        QVERIFY(!result.ok());
        QVERIFY(result.error.contains("checksum"));
        QVERIFY(!BackupArchive::hasPending(target.path()));
    }
    void preparedRestoreCanBeCancelled()
    {
        QTemporaryDir target;
        QVERIFY(writeBytes(target.filePath("library.sqlite"), "unchanged"));
        const auto prepared = BackupArchive::prepare(archivePath, target.path());
        QVERIFY2(prepared.ok(), qPrintable(prepared.error));
        QVERIFY(BackupArchive::cancelPending(target.path()));
        QVERIFY(!BackupArchive::hasPending(target.path()));
        QVERIFY(!QFileInfo::exists(prepared.path));
        QCOMPARE(bytes(target.filePath("library.sqlite")), QByteArray("unchanged"));
    }
    void changedPreparedRestoreIsNotApplied()
    {
        QTemporaryDir target;
        QVERIFY(writeBytes(target.filePath("library.sqlite"), "old-library"));
        const auto prepared = BackupArchive::prepare(archivePath, target.path());
        QVERIFY2(prepared.ok(), qPrintable(prepared.error));
        QVERIFY(writeBytes(prepared.path + "/library.sqlite", "changed-staged-database"));
        QSettings settings(target.filePath("settings.ini"), QSettings::IniFormat);
        QVERIFY(!BackupArchive::applyPending(target.path(), settings).isEmpty());
        QCOMPARE(bytes(target.filePath("library.sqlite")), QByteArray("old-library"));
        QVERIFY(BackupArchive::cancelPending(target.path()));
    }
    void interruptedCutoverRecoversFilesAndPreferences()
    {
        QTemporaryDir target;
        QVERIFY(writeBytes(target.filePath("books/old.pdf"), "old-book"));
        QVERIFY(writeBytes(target.filePath("library.sqlite"), "old-library"));
        const auto prepared = BackupArchive::prepare(archivePath, target.path());
        QVERIFY2(prepared.ok(), qPrintable(prepared.error));
        const auto recovery = ".restore-recovery-" + QUuid::createUuid().toString(QUuid::Id128);
        QVERIFY(QDir().mkpath(target.filePath(recovery)));
        QJsonObject had;
        for (const auto &name : managed)
            had[name] = QFileInfo::exists(target.filePath(name));
        QVERIFY(writeObject(target.filePath(recovery + "/settings.json"),
                            QJsonObject{{"language", "en"}, {"dark", false}}));
        QVERIFY(writeObject(
            target.filePath("restore-journal.json"),
            QJsonObject{{"version", 1}, {"phase", "moving"}, {"recovery", recovery}, {"had", had}}));
        QVERIFY(QDir(target.path()).rename("books", recovery + "/books"));
        QVERIFY(QDir(target.path()).rename(QFileInfo(prepared.path).fileName() + "/books", "books"));
        QVERIFY(QDir(target.path()).rename("library.sqlite", recovery + "/library.sqlite"));
        QVERIFY(QDir(target.path())
                    .rename(QFileInfo(prepared.path).fileName() + "/library.sqlite", "library.sqlite"));
        QSettings settings(target.filePath("settings.ini"), QSettings::IniFormat);
        settings.setValue("language", "vi");
        settings.setValue("dark", true);
        const auto error = BackupArchive::applyPending(target.path(), settings);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QCOMPARE(bytes(target.filePath("books/old.pdf")), QByteArray("old-book"));
        QCOMPARE(bytes(target.filePath("library.sqlite")), QByteArray("old-library"));
        QCOMPARE(settings.value("language").toString(), QString("en"));
        QVERIFY(!settings.value("dark").toBool());
        QVERIFY(!BackupArchive::hasPending(target.path()));
        QVERIFY(!QFileInfo::exists(target.filePath("restore-journal.json")));
    }
    void completedJournalCleanupNeverReplaysTheRestore_data()
    {
        QTest::addColumn<QString>("phase");
        QTest::newRow("committed") << QString("committed");
        QTest::newRow("rolled-back") << QString("rolled-back");
    }
    void completedJournalCleanupNeverReplaysTheRestore()
    {
        QFETCH(QString, phase);
        QTemporaryDir target;
        QVERIFY(writeBytes(target.filePath("library.sqlite"), "authoritative-current-data"));
        const auto stage = ".restore-stage-" + QUuid::createUuid().toString(QUuid::Id128);
        QVERIFY(QDir().mkpath(target.filePath(stage)));
        QVERIFY(writeObject(target.filePath("restore-request.json"),
                            QJsonObject{{"version", 1}, {"stage", stage}, {"sha256", "old-request"}}));
        QVERIFY(writeObject(target.filePath("restore-journal.json"),
                            QJsonObject{{"version", 1}, {"phase", phase}}));
        QSettings settings(target.filePath("settings.ini"), QSettings::IniFormat);
        settings.setValue("language", "vi");
        const auto error = BackupArchive::applyPending(target.path(), settings);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QCOMPARE(bytes(target.filePath("library.sqlite")), QByteArray("authoritative-current-data"));
        QCOMPARE(settings.value("language").toString(), QString("vi"));
        QVERIFY(!BackupArchive::hasPending(target.path()));
        QVERIFY(!QFile::exists(target.filePath("restore-journal.json")));
        QVERIFY(!QFileInfo::exists(target.filePath(stage)));
    }
    void damagedRequestCanBeQuarantinedWithoutTouchingData()
    {
        QTemporaryDir target;
        QVERIFY(writeBytes(target.filePath("library.sqlite"), "keep-current-library"));
        QVERIFY(writeBytes(target.filePath("restore-request.json"), "damaged-json"));
        QVERIFY(BackupArchive::cancelPending(target.path()));
        QVERIFY(!BackupArchive::hasPending(target.path()));
        QCOMPARE(bytes(target.filePath("library.sqlite")), QByteArray("keep-current-library"));
        QCOMPARE(QDir(target.path()).entryList({"restore-request-rejected-*.json"}, QDir::Files).size(), 1);
    }
    void linkedAssetDirectoryIsRejected()
    {
#ifdef Q_OS_WIN
        QTemporaryDir bad, outside, target;
        QVERIFY(writeBackupObject(bad.path(), archive));
        const auto relative = archive["files"].toArray()[0].toObject()["path"].toString();
        const auto original = bytes(archivePath + "/" + relative);
        QVERIFY(writeBytes(outside.filePath(QFileInfo(relative).fileName()), original));
        const auto link = bad.filePath("books");
        QProcess command;
        command.setCreateProcessArgumentsModifier(
            [](QProcess::CreateProcessArguments *args) { args->flags |= CREATE_NO_WINDOW; });
        command.start("cmd.exe", {"/c", "mklink", "/J", QDir::toNativeSeparators(link),
                                  QDir::toNativeSeparators(outside.path())});
        QVERIFY(command.waitForFinished(5000));
        if (command.exitCode() != 0)
        {
            qInfo().noquote() << command.readAllStandardOutput() << command.readAllStandardError();
            QSKIP("Junction creation failed; see command diagnostic above.");
        }
        QVERIFY(QFileInfo(link).isJunction());
        const auto result = BackupArchive::prepare(bad.path(), target.path());
        const bool detached = QDir().rmdir(link); // Remove the junction itself, never recurse through it.
        QVERIFY(detached);
        QVERIFY(!result.ok());
        QCOMPARE(bytes(outside.filePath(QFileInfo(relative).fileName())), original);
        QVERIFY(!BackupArchive::hasPending(target.path()));
#else
        QTemporaryDir bad, outside, target;
        QVERIFY(writeBackupObject(bad.path(), archive));
        QVERIFY(QFile::link(outside.path(), bad.filePath("books")));
        QVERIFY(!BackupArchive::prepare(bad.path(), target.path()).ok());
        QVERIFY(QFile::remove(bad.filePath("books")));
#endif
    }
    void runningApplicationPreventsRestoreFromASecondInstance()
    {
        QTemporaryDir target;
        QVERIFY(writeBytes(target.filePath("library.sqlite"), "existing-library"));
        QLockFile lock(target.filePath("lumen-session.lock"));
        lock.setStaleLockTime(0);
        QVERIFY(lock.tryLock());
        QProcess app;
        app.setProcessEnvironment(applicationEnvironment(target.path()));
        const auto capture = QCoreApplication::applicationDirPath() + "/locked-library-startup.png";
        app.start(QString::fromUtf8(LUMEN_TEST_APP_PATH), {"--capture", capture});
        QVERIFY(app.waitForFinished(20000));
        QCOMPARE(app.exitCode(), 3);
        const auto diagnostic = app.readAllStandardError();
        QVERIFY2(diagnostic.contains("already using this library"), diagnostic.constData());
        QCOMPARE(bytes(target.filePath("library.sqlite")), QByteArray("existing-library"));
        QVERIFY(!QFile::exists(target.filePath("lumen.sqlite")));
        QVERIFY(QFile::exists(capture));
    }
    void destinationDriveRootHasSafeChildPaths()
    {
        QString path;
        const auto root = QDir::rootPath();
        QVERIFY(BackupDetail::child(root, "Lumen-backup-fixture", &path));
        QCOMPARE(QDir::cleanPath(path), QDir(root).filePath("Lumen-backup-fixture"));
        QVERIFY(!BackupDetail::child(root, "../outside", &path));
        QVERIFY(!BackupDetail::child(root, "folder//outside", &path));
        QVERIFY(!BackupDetail::child(root, "folder:stream", &path));
        QVERIFY(!BackupArchive::cancelPending(root));
    }
    void applicationAppliesPreparedRestoreBeforeOpeningStores()
    {
        QTemporaryDir target;
        const auto prepared = BackupArchive::prepare(archivePath, target.path());
        QVERIFY2(prepared.ok(), qPrintable(prepared.error));
        QProcess app;
        app.setProcessEnvironment(applicationEnvironment(target.path()));
        const auto capture = QCoreApplication::applicationDirPath() + "/restored-application-startup.png";
        app.start(QString::fromUtf8(LUMEN_TEST_APP_PATH),
                  {"--capture", capture, "--language", "vi", "--dark", "--backup-settings"});
        QVERIFY(app.waitForFinished(30000));
        const auto diagnostic = app.readAllStandardError();
        QVERIFY2(app.exitCode() == 0, diagnostic.constData());
        QVERIFY(!BackupArchive::hasPending(target.path()));
        QVERIFY(!QFile::exists(target.filePath("restore-journal.json")));
        QVERIFY(QFile::exists(target.filePath("last-restore.json")));
        qputenv("LUMEN_DATA_DIR", target.path().toUtf8());
        LibraryStore library;
        WorshipStore worship(target.path());
        QCOMPARE(library.books().size(), 9);
        QCOMPARE(library.allNotes().size(), 1);
        QCOMPARE(library.allHighlights().size(), 1);
        QCOMPARE(library.allBookmarks().size(), 1);
        QCOMPARE(worship.services().size(), 1);
        QVERIFY(QFile::exists(capture));
    }
};
QTEST_MAIN(BackupTest)
#include "backup_test.moc"
