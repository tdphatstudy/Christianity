#include "BackupArchive.h"
#include "BackupArchive_p.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSet>
#include <QSettings>
#include <QSqlQuery>
#include <QUuid>

namespace
{
const QString RequestFile = "restore-request.json";
const QString JournalFile = "restore-journal.json";
const QStringList Managed{"books",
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
bool privateName(const QString &name, const QString &prefix)
{
    return QRegularExpression("^" + QRegularExpression::escape(prefix) + "[a-f0-9]{32}$")
        .match(name)
        .hasMatch();
}
bool renameChild(const QString &root, const QString &source, const QString &destination)
{
    QString from, to;
    return BackupDetail::child(root, source, &from) && BackupDetail::child(root, destination, &to) &&
           !QFileInfo::exists(to) && QDir(root).rename(source, destination);
}
QString finishJournal(const QString &root)
{
    QString stage;
    if (QFileInfo::exists(root + "/" + RequestFile))
    {
        QString ignored;
        stage = BackupDetail::readJson(root + "/" + RequestFile, &ignored)["stage"].toString();
        if (!QFile::remove(root + "/" + RequestFile))
            return "The library is safe, but the restore marker could not be cleared. Check folder "
                   "permissions and reopen Lumen.";
    }
    if (QFileInfo::exists(root + "/" + JournalFile) && !QFile::remove(root + "/" + JournalFile))
        return "The library is safe, but the recovery journal could not be cleared. Check folder permissions "
               "and reopen Lumen.";
    if (privateName(stage, ".restore-stage-"))
        BackupDetail::removeChild(root, stage);
    return {};
}
QString rollback(const QString &root, const QJsonObject &journal, QSettings &settings)
{
    using namespace BackupDetail;
    const auto recovery = journal["recovery"].toString();
    if (!privateName(recovery, ".restore-recovery-") || journal["version"].toInt() != 1 ||
        journal["had"].toObject().size() != Managed.size())
        return "Restore recovery journal is invalid. Your data has not been opened.";
    for (const auto &name : Managed)
    {
        if (!journal["had"].toObject()[name].isBool())
            return "Restore recovery journal is incomplete.";
        const bool had = journal["had"].toObject()[name].toBool();
        QString original, saved;
        if (!child(root, name, &original) || !child(root, recovery + "/" + name, &saved))
            return "A linked recovery path was rejected.";
        if (QFileInfo::exists(saved))
        {
            if (!removeChild(root, name) || !renameChild(root, recovery + "/" + name, name))
                return "Could not recover the previous library. Keep the recovery folder and retry after "
                       "checking folder permissions.";
        }
        else if (!had && !removeChild(root, name))
            return "Could not remove an interrupted restore file.";
        else if (had && !QFileInfo::exists(original))
            return "A previous library file is missing from recovery.";
    }
    QString error, settingsPath;
    if (!child(root, recovery + "/settings.json", &settingsPath))
        return "Recovery settings path is invalid.";
    const auto oldSettings = readJson(settingsPath, &error);
    if (!error.isEmpty() || !BackupArchive::writeSettings(settings, oldSettings))
        return "Could not recover application preferences.";
    auto completed = journal;
    completed["phase"] = "rolled-back";
    return writeJson(root + "/" + JournalFile, completed)
               ? QString()
               : "The previous library was recovered, but its recovery marker could not be saved.";
}
} // namespace

namespace BackupDetail
{
BackupResult buildPrepared(const QJsonObject &archive, const QString &source, const QString &root,
                           const BackupArchive::Progress &progress, const std::atomic_bool *cancel)
{
    const auto name = ".restore-stage-" + QUuid::createUuid().toString(QUuid::Id128);
    QString stage;
    if (!child(root, name, &stage) || !QDir().mkpath(stage + "/books") || !QDir().mkpath(stage + "/audio"))
        return {{}, "Cannot create the restore staging folder."};
    auto fail = [&](const QString &error) {
        removeChild(root, name);
        return BackupResult{{}, error};
    };
    const auto files = archive["files"].toArray();
    QJsonArray installFiles;
    int done = 0;
    QString error;
    for (const auto &value : files)
    {
        const auto item = value.toObject();
        QString original, destination;
        if (!child(source, item["path"].toString(), &original) ||
            !child(stage, item["path"].toString(), &destination) ||
            QFileInfo(original).size() != qint64(item["bytes"].toDouble()) ||
            !copyVerified(original, destination, item["sha256"].toString(), cancel, &error))
            return fail(error.isEmpty() ? "A backup file is missing, linked or has the wrong size." : error);
        if (item["path"].toString().startsWith("books/"))
        {
            QFile pdf(destination);
            if (!pdf.open(QIODevice::ReadOnly) || !pdf.read(5).startsWith("%PDF-"))
                return fail("A backup book is not a PDF.");
        }
        installFiles.append(item);
        if (progress)
            progress(++done * 80 / qMax(1, int(files.size())));
    }
    for (const auto &databaseName : {QString("library.sqlite"), QString("lumen.sqlite")})
    {
        const auto connection = QUuid::createUuid().toString();
        QString databaseError;
        {
            auto db = QSqlDatabase::addDatabase("QSQLITE", connection);
            db.setDatabaseName(stage + "/" + databaseName);
            if (!db.open() || !db.transaction())
                databaseError = "Cannot create the restored database.";
            for (const auto &table : tables())
            {
                if (table.database != databaseName || !databaseError.isEmpty())
                    continue;
                QSqlQuery query(db);
                if (!query.exec("CREATE TABLE " + table.name + "(" + table.definition + ")"))
                {
                    databaseError = "Cannot create the restored table.";
                    break;
                }
                QStringList placeholders;
                for (qsizetype i = 0; i < table.columns.size(); ++i)
                    placeholders.append("?");
                if (!query.prepare("INSERT INTO " + table.name + "(" + table.columns.join(',') + ") VALUES(" +
                                   placeholders.join(',') + ")"))
                {
                    databaseError = "Cannot prepare restored records.";
                    break;
                }
                for (const auto &value :
                     archive["databases"].toObject()[databaseName].toObject()[table.name].toArray())
                {
                    if (cancelled(cancel))
                    {
                        databaseError = "Operation cancelled.";
                        break;
                    }
                    auto row = value.toArray();
                    if (table.name == "books" || table.name == "audio")
                        row[2] = QDir(root).absolutePath() + "/" + row[2].toString();
                    for (qsizetype i = 0; i < row.size(); ++i)
                        query.bindValue(i, row[i].toVariant());
                    if (!query.exec())
                    {
                        databaseError = "Restored records violate the database constraints.";
                        break;
                    }
                }
            }
            if (databaseError.isEmpty() && !db.commit())
                databaseError = "Cannot finish the restored database.";
            if (!databaseError.isEmpty())
                db.rollback();
            db.close();
        }
        QSqlDatabase::removeDatabase(connection);
        if (!databaseError.isEmpty())
            return fail(databaseError);
        installFiles.append(QJsonObject{{"path", databaseName},
                                        {"sha256", digest(stage + "/" + databaseName)},
                                        {"bytes", QFileInfo(stage + "/" + databaseName).size()}});
    }
    if (!writeJson(stage + "/worship.json", archive["worship"].toObject()) ||
        !writeJson(stage + "/settings.json", archive["settings"].toObject()))
        return fail("Cannot save restored preferences or schedule.");
    for (const auto &file : {QString("worship.json"), QString("settings.json")})
        installFiles.append(QJsonObject{{"path", file},
                                        {"sha256", digest(stage + "/" + file)},
                                        {"bytes", QFileInfo(stage + "/" + file).size()}});
    if (!writeJson(stage + "/install.json", QJsonObject{{"version", 1}, {"files", installFiles}}))
        return fail("Cannot finish restore preparation.");
    if (cancelled(cancel))
        return fail("Operation cancelled.");
    if (!writeJson(root + "/" + RequestFile,
                   QJsonObject{{"version", 1}, {"stage", name}, {"sha256", digest(stage + "/install.json")}}))
        return fail("Cannot save the prepared restore request.");
    if (progress)
        progress(100);
    return {stage, {}};
}
} // namespace BackupDetail

bool BackupArchive::hasPending(const QString &root)
{
    return QFileInfo::exists(root + "/" + RequestFile);
}
bool BackupArchive::cancelPending(const QString &root)
{
    const auto data = BackupDetail::localFolder(root);
    if (data.isEmpty() || QDir(data).isRoot())
        return false;
    if (QFileInfo::exists(root + "/" + JournalFile))
        return false;
    QString error;
    const auto request = BackupDetail::readJson(root + "/" + RequestFile, &error);
    const auto name = request["stage"].toString();
    if (!error.isEmpty() || request["version"].toInt() != 1 || !privateName(name, ".restore-stage-"))
    {
        QString marker;
        if (!BackupDetail::child(root, RequestFile, &marker))
            return false;
        // Quarantine only the fixed marker; never follow paths from damaged JSON.
        return QFile::rename(marker, root + "/restore-request-rejected-" +
                                         QUuid::createUuid().toString(QUuid::Id128) + ".json");
    }
    // Remove the marker first: a cancelled staging folder must never be applied on launch.
    if (!QFile::remove(root + "/" + RequestFile))
        return false;
    BackupDetail::removeChild(root, name); // A locked orphan is harmless once the marker is gone.
    return true;
}

QString BackupArchive::applyPending(const QString &root, QSettings &settings)
{
    using namespace BackupDetail;
    const auto data = localFolder(root);
    if (data.isEmpty() || QDir(data).isRoot())
        return "Choose a dedicated application-data folder, not the root of a drive.";
    QString error;
    if (QFileInfo::exists(root + "/" + JournalFile))
    {
        const auto journal = readJson(root + "/" + JournalFile, &error);
        if (!error.isEmpty())
            return error;
        const auto phase = journal["phase"].toString();
        if (journal["version"].toInt() != 1 ||
            !QStringList{"moving", "committed", "rolled-back"}.contains(phase))
            return "The restore recovery journal has an unsupported format.";
        if (phase == "moving")
        {
            const auto recoveryError = rollback(root, journal, settings);
            if (!recoveryError.isEmpty())
                return recoveryError;
            return finishJournal(root);
        }
        // A crash after the commit marker must keep the successfully installed data.
        return finishJournal(root);
    }
    if (!hasPending(root))
        return {};
    const auto request = readJson(root + "/" + RequestFile, &error);
    const auto stageName = request["stage"].toString();
    QString stage;
    if (!error.isEmpty() || request["version"].toInt() != 1 || !privateName(stageName, ".restore-stage-") ||
        !child(root, stageName, &stage) || digest(stage + "/install.json") != request["sha256"].toString())
        return "The prepared restore was modified or is invalid. Your current library has been left "
               "untouched.";
    const auto install = readJson(stage + "/install.json", &error);
    if (!error.isEmpty() || install["version"].toInt() != 1 || !install["files"].isArray())
        return "The prepared restore inventory is invalid.";
    const QRegularExpression asset(
        "^(?:books/[a-f0-9]{64}\\.pdf|audio/"
        "[a-f0-9]{64}\\.[A-Za-z0-9]{1,8}|library\\.sqlite|lumen\\.sqlite|worship\\.json|settings\\.json)$");
    QSet<QString> paths;
    for (const auto &value : install["files"].toArray())
    {
        const auto item = value.toObject();
        const auto relative = item["path"].toString();
        QString path;
        if (!asset.match(relative).hasMatch() || paths.contains(relative) || !child(stage, relative, &path) ||
            QFileInfo(path).size() != qint64(item["bytes"].toDouble(-1)) ||
            digest(path) != item["sha256"].toString())
            return "The prepared restore failed its file checks. Your current library has been left "
                   "untouched.";
        paths.insert(relative);
    }
    for (const auto &required : {QString("library.sqlite"), QString("lumen.sqlite"), QString("worship.json"),
                                 QString("settings.json")})
        if (!paths.contains(required))
            return "The prepared restore is incomplete.";
    const auto newSettings = readJson(stage + "/settings.json", &error);
    if (!error.isEmpty() || !validSettings(newSettings))
        return "Prepared preferences are invalid.";
    const auto recoveryName = ".restore-recovery-" + QUuid::createUuid().toString(QUuid::Id128);
    QString recovery;
    const auto previousSettings = settingsSnapshot(settings);
    if (settings.status() != QSettings::NoError)
        return "Current application preferences cannot be read or saved. Check permissions before restoring.";
    if (!validSettings(previousSettings))
        return "Current application preferences are invalid. Correct them before restoring.";
    if (!child(root, recoveryName, &recovery) || !QDir().mkpath(recovery) ||
        !writeJson(recovery + "/settings.json", previousSettings))
        return "Cannot preserve current preferences before restoring.";
    QJsonObject had;
    for (const auto &name : Managed)
    {
        QString path;
        if (!child(root, name, &path))
            return "A linked application-data path was rejected.";
        had[name] = QFileInfo::exists(path);
    }
    QJsonObject journal{{"version", 1}, {"phase", "moving"}, {"recovery", recoveryName}, {"had", had}};
    if (!writeJson(root + "/" + JournalFile, journal))
        return "Cannot create the restore recovery journal.";
    auto fail = [&](const QString &message) {
        const auto recovered = rollback(root, journal, settings);
        if (!recovered.isEmpty())
            return message + " " + recovered;
        const auto cleanup = finishJournal(root);
        return message + " The previous library has been recovered. Reopen Lumen to continue. " + cleanup;
    };
    for (const auto &name : Managed)
    {
        if (had[name].toBool() && !renameChild(root, name, recoveryName + "/" + name))
            return fail("Could not preserve the current library.");
        if (QFileInfo::exists(stage + "/" + name) && !renameChild(root, stageName + "/" + name, name))
            return fail("Could not install the restored library.");
    }
    if (!writeSettings(settings, newSettings))
        return fail("Could not install restored preferences.");
    journal["phase"] = "committed";
    if (!writeJson(root + "/" + JournalFile, journal))
        return fail("Could not commit the restored library.");
    writeJson(root + "/last-restore.json",
              QJsonObject{{"recovery", recoveryName},
                          {"created", QDateTime::currentDateTimeUtc().toString(Qt::ISODate)}});
    return finishJournal(root);
}
