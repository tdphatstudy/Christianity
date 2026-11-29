#include "BackupArchive.h"
#include "BackupArchive_p.h"
#include "FaithContent.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QSqlError>
#include <QSqlQuery>
#include <QTime>
#include <QUrl>
#include <QUuid>
#include <cmath>

namespace BackupDetail
{
const QList<Table> &tables()
{
    static const QList<Table> value{
        {"library.sqlite",
         "books",
         "id TEXT PRIMARY KEY,title TEXT,path TEXT,pages INTEGER,page INTEGER DEFAULT 0,source TEXT,rights "
         "TEXT,last_read TEXT,tradition TEXT,language TEXT,year TEXT,category TEXT",
         {"id", "title", "path", "pages", "page", "source", "rights", "last_read", "tradition", "language",
          "year", "category"}},
        {"library.sqlite",
         "book_notes",
         "uid INTEGER PRIMARY KEY,id TEXT,page INTEGER,note TEXT,created TEXT",
         {"uid", "id", "page", "note", "created"}},
        {"library.sqlite",
         "pdf_highlights",
         "uid TEXT PRIMARY KEY,book_id TEXT NOT NULL,page INTEGER NOT NULL,start INTEGER NOT NULL,count "
         "INTEGER NOT NULL,selected TEXT NOT NULL,rects TEXT NOT NULL,color TEXT NOT NULL,note TEXT NOT "
         "NULL,created TEXT NOT NULL,UNIQUE(book_id,page,start,count)",
         {"uid", "book_id", "page", "start", "count", "selected", "rects", "color", "note", "created"}},
        {"library.sqlite",
         "pdf_bookmarks",
         "book_id TEXT NOT NULL,page INTEGER NOT NULL,created TEXT NOT NULL,PRIMARY KEY(book_id,page)",
         {"book_id", "page", "created"}},
        {"lumen.sqlite",
         "content",
         "id TEXT NOT NULL,lang TEXT NOT NULL,category TEXT NOT NULL,title TEXT NOT NULL,body TEXT NOT "
         "NULL,source TEXT NOT NULL,version INTEGER NOT NULL,PRIMARY KEY(id,lang)",
         {"id", "lang", "category", "title", "body", "source", "version"}},
        {"lumen.sqlite", "progress", "id TEXT PRIMARY KEY,position INTEGER NOT NULL", {"id", "position"}},
        {"lumen.sqlite", "bookmarks", "id TEXT PRIMARY KEY", {"id"}},
        {"lumen.sqlite",
         "highlights",
         "uid INTEGER PRIMARY KEY AUTOINCREMENT,id TEXT NOT NULL,lang TEXT NOT NULL,version INTEGER NOT "
         "NULL,start_pos INTEGER NOT NULL,end_pos INTEGER NOT NULL,selected TEXT NOT NULL,note TEXT NOT NULL",
         {"uid", "id", "lang", "version", "start_pos", "end_pos", "selected", "note"}},
        {"lumen.sqlite",
         "audio",
         "uid INTEGER PRIMARY KEY AUTOINCREMENT,title TEXT NOT NULL,path TEXT NOT NULL UNIQUE",
         {"uid", "title", "path"}}};
    return value;
}

QString localFolder(const QString &value)
{
    const QUrl url(value);
    if (!url.scheme().isEmpty() && !url.isLocalFile() && url.scheme().size() != 1)
        return {};
    const QFileInfo info(url.isLocalFile() ? url.toLocalFile() : value);
    return info.isDir() && !linked(info) ? info.canonicalFilePath() : QString();
}
bool linked(const QFileInfo &info)
{
    return info.isSymLink() || info.isJunction();
}
bool child(const QString &root, const QString &relative, QString *path)
{
    if (relative.isEmpty() || QDir::isAbsolutePath(relative) || relative.contains('\\') ||
        relative.contains(':'))
        return false;
    const auto parts = relative.split('/');
    QString current = QDir(root).absolutePath();
    for (const auto &part : parts)
    {
        if (part.isEmpty() || part == "." || part == "..")
            return false;
        current = QDir(current).filePath(part);
        if (linked(QFileInfo(current)))
            return false;
    }
    auto prefix = QDir(root).absolutePath();
    if (!prefix.endsWith('/'))
        prefix += '/';
    if (!QDir::cleanPath(current).startsWith(prefix))
        return false;
    *path = current;
    return true;
}
bool removeChild(const QString &root, const QString &relative)
{
    QString path;
    if (!child(root, relative, &path))
        return false;
    if (!QFileInfo::exists(path))
        return true;
    if (QFileInfo(path).isDir())
    {
        // Never traverse a linked child, including Windows junctions.
        const auto entries = QDir(path).entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot);
        for (const auto &entry : entries)
            if (linked(entry) || !removeChild(root, relative + "/" + entry.fileName()))
                return false;
        return QDir().rmdir(path);
    }
    return QFile::remove(path);
}
bool writeJson(const QString &path, const QJsonObject &object)
{
    const auto data = QJsonDocument(object).toJson(QJsonDocument::Indented);
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit();
}
QJsonObject readJson(const QString &path, QString *error)
{
    QFile file(path);
    if (linked(QFileInfo(path)) || !file.open(QIODevice::ReadOnly) || file.size() > MetadataLimit)
    {
        *error = "Backup metadata is missing, linked, unreadable or too large.";
        return {};
    }
    QJsonParseError parse;
    const auto bytes = file.read(MetadataLimit + 1);
    if (bytes.size() > MetadataLimit)
    {
        *error = "Backup metadata is too large.";
        return {};
    }
    const auto document = QJsonDocument::fromJson(bytes, &parse);
    if (parse.error != QJsonParseError::NoError || !document.isObject())
        *error = "Backup metadata is damaged.";
    return document.object();
}
QJsonObject readArchive(const QString &folder, QString *error)
{
    QString checksumPath;
    if (!child(folder, "lumen-backup.sha256", &checksumPath))
    {
        *error = "Backup checksum path is invalid.";
        return {};
    }
    QFile receipt(checksumPath);
    if (!receipt.open(QIODevice::ReadOnly) || receipt.size() > 128)
    {
        *error = "Backup metadata checksum is missing or invalid.";
        return {};
    }
    const auto expected = QString::fromLatin1(receipt.readAll().trimmed());
    QFile file(folder + "/lumen-backup.json");
    if (linked(QFileInfo(file.fileName())) || !file.open(QIODevice::ReadOnly))
    {
        *error = "Backup metadata is missing or linked.";
        return {};
    }
    const auto bytes = file.read(MetadataLimit + 1);
    if (bytes.size() > MetadataLimit || !QRegularExpression("^[a-f0-9]{64}$").match(expected).hasMatch() ||
        QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex()) != expected)
    {
        *error = "Backup metadata failed its checksum.";
        return {};
    }
    QJsonParseError parse;
    const auto document = QJsonDocument::fromJson(bytes, &parse);
    if (parse.error != QJsonParseError::NoError || !document.isObject())
        *error = "Backup metadata is damaged.";
    return document.object();
}
QString digest(const QString &path)
{
    QFile file(path);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    return file.open(QIODevice::ReadOnly) && hash.addData(&file) ? QString::fromLatin1(hash.result().toHex())
                                                                 : QString();
}
bool settingKey(const QString &key)
{
    static const QStringList keys{"language",
                                  "contentLanguage",
                                  "dark",
                                  "largeText",
                                  "fontSize",
                                  "lineSpacing",
                                  "readerFit",
                                  "journey",
                                  "speech/rate",
                                  "speech/volume",
                                  "rosary/set-v1",
                                  "rosary/step-v1/joyful",
                                  "rosary/step-v1/luminous",
                                  "rosary/step-v1/sorrowful",
                                  "rosary/step-v1/glorious"};
    return keys.contains(key) ||
           QRegularExpression("^speech/(?:voice|curatedVoice)/[A-Za-z0-9-]{1,30}$").match(key).hasMatch();
}
bool validSettings(const QJsonObject &settings)
{
    if (settings.size() > 50)
        return false;
    for (auto it = settings.begin(); it != settings.end(); ++it)
    {
        if (!settingKey(it.key()) ||
            (!it.value().isBool() && !it.value().isDouble() && !it.value().isString()) ||
            it.value().toString().size() > 200)
            return false;
        const auto key = it.key();
        const auto value = it.value();
        if (key.startsWith("speech/curatedVoice/") && !value.isBool())
            return false;
        if (key == "rosary/set-v1" &&
            !QStringList{"joyful", "luminous", "sorrowful", "glorious"}.contains(value.toString()))
            return false;
        if (key.startsWith("rosary/step-v1/") &&
            (!value.isDouble() || value.toDouble() < 0 || value.toDouble() > 74 ||
             value.toDouble() != std::floor(value.toDouble())))
            return false;
        if ((key == "dark" || key == "largeText") && !value.isBool())
            return false;
        if ((key == "language" || key == "contentLanguage") &&
            !QStringList{"en", "es", "pt", "fr", "it", "de", "pl", "fil", "vi"}.contains(value.toString()))
            return false;
        if (key == "readerFit" && !QStringList{"page", "width"}.contains(value.toString()))
            return false;
        if (key == "journey" &&
            !QStringList{"daily", "family", "discover", "study"}.contains(value.toString()))
            return false;
        if (key == "fontSize" && (!value.isDouble() || value.toDouble() < 14 || value.toDouble() > 34 ||
                                  value.toDouble() != std::floor(value.toDouble())))
            return false;
        if (key == "lineSpacing" && (!value.isDouble() || value.toDouble() < 1.2 || value.toDouble() > 2.2))
            return false;
        if (key == "speech/rate" && (!value.isDouble() || value.toDouble() < -.6 || value.toDouble() > .6))
            return false;
        if (key == "speech/volume" && (!value.isDouble() || value.toDouble() < 0 || value.toDouble() > 1))
            return false;
        if (key.startsWith("speech/voice/") && !value.isString())
            return false;
    }
    return true;
}
bool validSchedule(const QJsonObject &schedule)
{
    if (schedule.value("format").toInt() != 1 || !schedule.value("services").isArray() ||
        schedule.value("services").toArray().size() > 10000)
        return false;
    QSet<QString> ids;
    for (const auto &entry : schedule.value("services").toArray())
    {
        const auto item = entry.toObject();
        const auto weekday = item.value("weekday");
        if (!weekday.isDouble() || weekday.toDouble() != std::floor(weekday.toDouble()))
            return false;
        const auto id = item.value("id").toString();
        if (id.isEmpty() || id.size() > 100 || ids.contains(id) ||
            item.value("name").toString().trimmed().isEmpty() || item.value("name").toString().size() > 200 ||
            item.value("source").toString().trimmed().isEmpty() ||
            item.value("source").toString().size() > 1000 || item.value("address").toString().size() > 500 ||
            item.value("weekday").toInt() < 1 || item.value("weekday").toInt() > 7 ||
            !QTime::fromString(item.value("time").toString(), "HH:mm").isValid() ||
            !FaithContent::traditions().contains(item.value("tradition").toString()))
            return false;
        ids.insert(id);
    }
    return true;
}
bool cancelled(const std::atomic_bool *value)
{
    return value && value->load();
}
bool copyVerified(const QString &source, const QString &destination, const QString &expected,
                  const std::atomic_bool *cancel, QString *error)
{
    QFile input(source);
    if (linked(QFileInfo(source)) || !input.open(QIODevice::ReadOnly) || input.size() > AssetLimit)
    {
        *error = "A backup file is missing, linked, unreadable or too large.";
        return false;
    }
    QDir().mkpath(QFileInfo(destination).absolutePath());
    QSaveFile output(destination);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!output.open(QIODevice::WriteOnly))
    {
        *error = "Cannot write backup files. Check free space and folder permissions.";
        return false;
    }
    qint64 totalBytes = 0;
    while (!input.atEnd())
    {
        if (cancelled(cancel))
        {
            *error = "Operation cancelled.";
            return false;
        }
        const auto block = input.read(1024 * 1024);
        totalBytes += block.size();
        if (totalBytes > AssetLimit)
        {
            *error = "A file grew beyond the supported backup size while copying.";
            return false;
        }
        if (block.isEmpty() && input.error() != QFileDevice::NoError)
        {
            *error = "A backup file could not be read.";
            return false;
        }
        hash.addData(block);
        if (output.write(block) != block.size())
        {
            *error = "Cannot write backup files. Check free space.";
            return false;
        }
    }
    if (QString::fromLatin1(hash.result().toHex()) != expected || !output.commit())
    {
        *error = "A backup file failed its checksum or could not be saved.";
        return false;
    }
    return true;
}

bool validate(const QJsonObject &archive, QString *error)
{
    auto fail = [&](const QString &message) {
        *error = message;
        return false;
    };
    if (archive.value("format").toString() != "lumen-library-backup" || archive.value("version").toInt() != 1)
        return fail("Unsupported backup version. Use a compatible version of Lumen.");
    if (!archive.value("databases").isObject() || !archive.value("files").isArray() ||
        !archive.value("settings").isObject() || !validSettings(archive.value("settings").toObject()) ||
        !archive.value("worship").isObject() || !validSchedule(archive.value("worship").toObject()))
        return fail("Backup preferences or worship schedule are invalid.");
    const auto databases = archive.value("databases").toObject();
    if (databases.size() != 2)
        return fail("Backup database inventory is invalid.");
    QMap<QString, int> expectedTables;
    qint64 rowCount = 0;
    for (const auto &table : tables())
    {
        ++expectedTables[table.database];
        const auto database = databases.value(table.database).toObject();
        if (!database.value(table.name).isArray())
            return fail("A backup table is missing.");
        for (const auto &value : database.value(table.name).toArray())
        {
            if (++rowCount > 100000 || !value.isArray() || value.toArray().size() != table.columns.size())
                return fail("Backup table rows are invalid or too numerous.");
            const auto row = value.toArray();
            for (qsizetype index = 0; index < row.size(); ++index)
            {
                const auto cell = row[index];
                const auto column = table.columns[index];
                const bool integer = column == "pages" || column == "page" || column == "position" ||
                                     column == "version" || column == "start" || column == "count" ||
                                     column == "start_pos" || column == "end_pos" ||
                                     (column == "uid" && table.name != "pdf_highlights");
                if (integer && (!cell.isDouble() || cell.toDouble() < 0 ||
                                cell.toDouble() != std::floor(cell.toDouble())))
                    return fail("A backup integer field is invalid.");
                if (!integer && !cell.isString() && !cell.isNull())
                    return fail("A backup text field is invalid.");
                if ((!cell.isString() && !cell.isDouble() && !cell.isNull()) ||
                    cell.toString().size() > 2000000 ||
                    (cell.isDouble() &&
                     (!std::isfinite(cell.toDouble()) || std::abs(cell.toDouble()) > 9007199254740991.)))
                    return fail("A backup data field is invalid or too large.");
            }
        }
    }
    for (auto it = expectedTables.begin(); it != expectedTables.end(); ++it)
        if (databases.value(it.key()).toObject().size() != it.value())
            return fail("Unexpected backup tables.");
    QSet<QString> paths;
    QMap<QString, QString> hashes;
    qint64 totalBytes = 0;
    const auto files = archive.value("files").toArray();
    if (files.size() > 10000)
        return fail("Too many backup files.");
    const QRegularExpression asset("^(?:books/[a-f0-9]{64}\\.pdf|audio/[a-f0-9]{64}\\.[A-Za-z0-9]{1,8})$");
    for (const auto &value : files)
    {
        const auto item = value.toObject();
        const auto path = item.value("path").toString();
        const auto hash = item.value("sha256").toString();
        const double bytes = item.value("bytes").toDouble(-1);
        if (!asset.match(path).hasMatch() || paths.contains(path) ||
            hash != QFileInfo(path).completeBaseName() || !item.value("bytes").isDouble() || bytes < 1 ||
            bytes > AssetLimit || bytes != std::floor(bytes))
            return fail("Backup file paths, sizes or checksums are invalid.");
        paths.insert(path);
        hashes[path] = hash;
        totalBytes += qint64(bytes);
        if (totalBytes > 20ll * 1024 * 1024 * 1024)
            return fail("Backup exceeds the supported 20 GB limit.");
    }
    QMap<QString, int> books;
    for (const auto &value : databases.value("library.sqlite").toObject().value("books").toArray())
    {
        const auto row = value.toArray();
        const auto id = row[0].toString();
        const auto path = row[2].toString();
        const int pages = row[3].toInt();
        if (books.contains(id) || path != "books/" + id + ".pdf" || hashes.value(path) != id || pages < 1 ||
            pages > 1000000 || row[4].toInt(-1) < 0 || row[4].toInt() >= pages)
            return fail("Backup book metadata is invalid.");
        books[id] = pages;
    }
    const auto library = databases.value("library.sqlite").toObject();
    for (const auto &tableName : {QString("book_notes"), QString("pdf_highlights"), QString("pdf_bookmarks")})
        for (const auto &value : library.value(tableName).toArray())
        {
            const auto row = value.toArray();
            const int idColumn = tableName == "pdf_bookmarks" ? 0 : 1;
            const auto id = row[idColumn].toString();
            const int page = row[idColumn + 1].toInt(-1);
            if (!books.contains(id) || page < 0 || page >= books[id])
                return fail("A saved passage refers to an invalid book/page.");
            if (tableName == "pdf_highlights" &&
                (row[3].toInt(-1) < 0 || row[4].toInt() < 1 || row[4].toInt() > 20000 ||
                 row[5].toString().isEmpty() ||
                 !QStringList{"amber", "sage", "rose"}.contains(row[7].toString())))
                return fail("A saved highlight is invalid.");
        }
    QSet<QString> referenced;
    for (auto it = books.begin(); it != books.end(); ++it)
        referenced.insert("books/" + it.key() + ".pdf");
    for (const auto &value : databases.value("lumen.sqlite").toObject().value("audio").toArray())
    {
        const auto path = value.toArray()[2].toString();
        if (!paths.contains(path) || !path.startsWith("audio/"))
            return fail("An audio file is missing from the backup.");
        referenced.insert(path);
    }
    if (referenced != paths)
        return fail("Backup file inventory does not match the library.");
    return true;
}
} // namespace BackupDetail

QJsonObject BackupArchive::settingsSnapshot(QSettings &settings)
{
    settings.sync();
    QJsonObject result;
    for (const auto &key : settings.allKeys())
        if (BackupDetail::settingKey(key))
            result[key] = QJsonValue::fromVariant(settings.value(key));
    return result;
}
bool BackupArchive::writeSettings(QSettings &settings, const QJsonObject &values)
{
    if (!BackupDetail::validSettings(values))
        return false;
    for (const auto &key : settings.allKeys())
        if (BackupDetail::settingKey(key))
            settings.remove(key);
    for (auto it = values.begin(); it != values.end(); ++it)
        settings.setValue(it.key(), it.value().toVariant());
    settings.sync();
    if (settings.status() != QSettings::NoError)
        qWarning() << "Cannot persist restored settings" << settings.fileName() << settings.status();
    return settings.status() == QSettings::NoError;
}
QVariantMap BackupArchive::inspect(const QString &value, QString *error)
{
    error->clear();
    const auto folder = BackupDetail::localFolder(value);
    if (folder.isEmpty())
    {
        *error = "Choose an existing local backup folder.";
        return {};
    }
    auto archive = BackupDetail::readArchive(folder, error);
    if (!error->isEmpty() || !BackupDetail::validate(archive, error))
        return {};
    const auto library = archive["databases"].toObject()["library.sqlite"].toObject();
    const auto legacy = archive["databases"].toObject()["lumen.sqlite"].toObject();
    qint64 bytes = 0;
    for (const auto &file : archive["files"].toArray())
        bytes += qint64(file.toObject()["bytes"].toDouble());
    return {{"books", library["books"].toArray().size()},
            {"notes", library["book_notes"].toArray().size()},
            {"highlights", library["pdf_highlights"].toArray().size()},
            {"bookmarks", library["pdf_bookmarks"].toArray().size()},
            {"services", archive["worship"].toObject()["services"].toArray().size()},
            {"textAnnotations", legacy["highlights"].toArray().size()},
            {"textBookmarks", legacy["bookmarks"].toArray().size()},
            {"audioFiles", legacy["audio"].toArray().size()},
            {"created", archive["created"].toString()},
            {"bytes", bytes}};
}

BackupResult BackupArchive::create(const QString &dataDirectory, const QString &parentValue,
                                   const QJsonObject &settings, const Progress &progress,
                                   const std::atomic_bool *cancel)
{
    using namespace BackupDetail;
    const auto parent = localFolder(parentValue);
    const auto data = localFolder(dataDirectory);
    if (parent.isEmpty() || data.isEmpty() || QDir(data).isRoot())
        return {{}, "Choose an existing local folder."};
    if (parent == data || parent.startsWith(data + "/"))
        return {{}, "Choose a backup folder outside Lumen's application data."};
    const auto name = "Lumen-backup-" + QDateTime::currentDateTimeUtc().toString("yyyyMMdd-hhmmss-") +
                      QUuid::createUuid().toString(QUuid::Id128).left(8);
    const auto work = "." + name + ".writing";
    QString stage;
    if (!child(parent, work, &stage) || !QDir().mkpath(stage))
        return {{}, "Cannot create the backup folder."};
    BackupResult result;
    auto fail = [&](const QString &error) {
        removeChild(parent, work);
        return BackupResult{{}, error};
    };
    QJsonObject archive{{"format", "lumen-library-backup"},
                        {"version", 1},
                        {"created", QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
                        {"settings", settings}};
    QJsonObject databases;
    QJsonArray files;
    QSet<QString> copied;
    for (const auto &databaseName : {QString("library.sqlite"), QString("lumen.sqlite")})
    {
        const auto connection = QUuid::createUuid().toString();
        QString databaseError;
        QJsonObject contents;
        {
            auto db = QSqlDatabase::addDatabase("QSQLITE", connection);
            db.setConnectOptions("QSQLITE_OPEN_READONLY");
            db.setDatabaseName(data + "/" + databaseName);
            if (!db.open() || !db.transaction())
                databaseError = "Cannot snapshot the application database.";
            for (const auto &table : tables())
            {
                if (table.database != databaseName || !databaseError.isEmpty())
                    continue;
                QSqlQuery query(db);
                if (!query.exec("SELECT " + table.columns.join(',') + " FROM " + table.name))
                {
                    databaseError = "Cannot read a backup table.";
                    break;
                }
                QJsonArray rows;
                while (query.next())
                {
                    if (cancelled(cancel))
                    {
                        databaseError = "Operation cancelled.";
                        break;
                    }
                    QJsonArray row;
                    for (qsizetype i = 0; i < table.columns.size(); ++i)
                        row.append(query.isNull(i) ? QJsonValue() : QJsonValue::fromVariant(query.value(i)));
                    if (table.name == "books" || table.name == "audio")
                    {
                        const auto original = query.value(2).toString();
                        if (QFileInfo(original).size() > AssetLimit)
                        {
                            databaseError = "A library file exceeds the supported 512 MB backup limit.";
                            break;
                        }
                        QString hash = table.name == "books" ? query.value(0).toString() : digest(original);
                        QString suffix =
                            table.name == "books" ? "pdf" : QFileInfo(original).suffix().toLower();
                        if (!QRegularExpression("^[A-Za-z0-9]{1,8}$").match(suffix).hasMatch())
                            suffix = "bin";
                        const auto relative =
                            (table.name == "books" ? "books/" : "audio/") + hash + "." + suffix;
                        if (!QRegularExpression("^[a-f0-9]{64}$").match(hash).hasMatch())
                        {
                            databaseError = "A library file is missing or has no valid checksum.";
                            break;
                        }
                        if (!copied.contains(relative))
                        {
                            QString target;
                            if (!child(stage, relative, &target))
                            {
                                databaseError = "An unsafe destination path was rejected.";
                                break;
                            }
                            if (!copyVerified(original, target, hash, cancel, &databaseError))
                            {
                                databaseError = QString("Cannot back up \"%1\": %2")
                                                    .arg(query.value(1).toString().left(200), databaseError);
                                break;
                            }
                            copied.insert(relative);
                            files.append(QJsonObject{
                                {"path", relative}, {"sha256", hash}, {"bytes", QFileInfo(target).size()}});
                        }
                        row[2] = relative;
                    }
                    rows.append(row);
                    if (rows.size() > 100000)
                    {
                        databaseError = "Too many records for this backup format.";
                        break;
                    }
                }
                contents[table.name] = rows;
                if (progress)
                    progress(qMin(90, int(files.size()) * 5 + int(contents.size()) * 3));
            }
            db.rollback();
            db.close();
        }
        QSqlDatabase::removeDatabase(connection);
        if (!databaseError.isEmpty())
            return fail(databaseError);
        databases[databaseName] = contents;
    }
    archive["databases"] = databases;
    archive["files"] = files;
    QString error;
    archive["worship"] = QFile::exists(data + "/worship.json")
                             ? readJson(data + "/worship.json", &error)
                             : QJsonObject{{"format", 1}, {"services", QJsonArray{}}};
    if (!error.isEmpty() || !validate(archive, &error))
        return fail(error);
    if (QJsonDocument(archive).toJson().size() > MetadataLimit)
        return fail("Backup metadata exceeds the supported size.");
    if (cancelled(cancel))
        return fail("Operation cancelled.");
    if (!writeJson(stage + "/lumen-backup.json", archive))
        return fail("Cannot write backup metadata.");
    QSaveFile receipt(stage + "/lumen-backup.sha256");
    const auto checksum = digest(stage + "/lumen-backup.json").toLatin1() + '\n';
    if (!receipt.open(QIODevice::WriteOnly) || receipt.write(checksum) != checksum.size() ||
        !receipt.commit() || !QDir(parent).rename(work, name))
        return fail("Cannot finish the backup. Check free space and folder permissions.");
    if (progress)
        progress(100);
    return {parent + "/" + name, {}};
}

BackupResult BackupArchive::prepare(const QString &folderValue, const QString &dataDirectory,
                                    const Progress &progress, const std::atomic_bool *cancel)
{
    using namespace BackupDetail;
    const auto folder = localFolder(folderValue);
    const auto data = localFolder(dataDirectory);
    if (folder.isEmpty() || data.isEmpty() || QDir(data).isRoot())
        return {{}, "Choose an existing local backup folder."};
    if (hasPending(data))
        return {{}, "Cancel the prepared restore before choosing another backup."};
    QString error;
    const auto archive = readArchive(folder, &error);
    if (!error.isEmpty() || !validate(archive, &error))
        return {{}, error};
    return buildPrepared(archive, folder, data, progress, cancel);
}
