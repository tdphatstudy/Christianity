#include "AppStore.h"
#include <QCryptographicHash>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QSaveFile>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUrl>
#include <QUuid>

static const QStringList locales = {"en", "es", "pt", "fr", "it", "de", "pl", "fil", "vi"};
static QString normalLocale(QString value)
{
    value = value.section('-', 0, 0).section('_', 0, 0).toLower();
    return locales.contains(value) ? value : "en";
}
static bool run(QSqlDatabase &db, const QString &sql)
{
    QSqlQuery q(db);
    return q.exec(sql);
}

AppStore::AppStore(QObject *parent) : QObject(parent), settings()
{
    const QString dir = qEnvironmentVariable(
        "LUMEN_DATA_DIR", QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    QDir().mkpath(dir);
    db = QSqlDatabase::addDatabase("QSQLITE", QUuid::createUuid().toString());
    db.setDatabaseName(dir + "/lumen.sqlite");
    if (!db.open())
    {
        qWarning() << "Database open failed:" << db.databaseName() << db.lastError();
        fail(db.lastError().text());
        return;
    }
    run(db, "PRAGMA foreign_keys=ON");
    run(db, "CREATE TABLE IF NOT EXISTS content(id TEXT NOT NULL, lang TEXT NOT NULL, category TEXT NOT "
            "NULL, title "
            "TEXT NOT NULL, body TEXT NOT NULL, source TEXT NOT NULL, version INTEGER NOT NULL, PRIMARY "
            "KEY(id,lang))");
    run(db, "CREATE TABLE IF NOT EXISTS progress(id TEXT PRIMARY KEY, position INTEGER NOT NULL)");
    run(db, "CREATE TABLE IF NOT EXISTS bookmarks(id TEXT PRIMARY KEY)");
    run(db, "CREATE TABLE IF NOT EXISTS highlights(uid INTEGER PRIMARY KEY AUTOINCREMENT, id TEXT NOT NULL, "
            "lang TEXT "
            "NOT NULL, version INTEGER NOT NULL, start_pos INTEGER NOT NULL, end_pos INTEGER NOT NULL, "
            "selected TEXT "
            "NOT NULL, note TEXT NOT NULL)");
    run(db, "CREATE TABLE IF NOT EXISTS audio(uid INTEGER PRIMARY KEY AUTOINCREMENT, title TEXT NOT NULL, "
            "path TEXT "
            "NOT NULL UNIQUE)");
    seed();
#ifdef LUMEN_MULTIMEDIA
    player.setAudioOutput(&audio);
    connect(&player, &QMediaPlayer::playingChanged, this, &AppStore::playingChanged);
    connect(&player, &QMediaPlayer::positionChanged, this, &AppStore::playbackPositionChanged);
    connect(&player, &QMediaPlayer::durationChanged, this, &AppStore::playbackDurationChanged);
    connect(&player, &QMediaPlayer::errorOccurred, this, [this] { fail(player.errorString()); });
#endif
    if (settings.value("language").isNull())
        settings.setValue("language", normalLocale(QLocale::system().name()));
    if (settings.value("contentLanguage").isNull())
        settings.setValue("contentLanguage", language());
}
AppStore::~AppStore()
{
    const auto name = db.connectionName();
    db.close();
    db = QSqlDatabase();
    QSqlDatabase::removeDatabase(name);
}

bool AppStore::largeText() const
{
    return settings.value("largeText", false).toBool();
}
QString AppStore::readerFit() const
{
    return settings.value("readerFit", "page").toString() == "width" ? "width" : "page";
}
void AppStore::setReaderFit(const QString &value)
{
    if (value != "page" && value != "width")
        return;
    settings.setValue("readerFit", value);
    emit readerFitChanged();
}
void AppStore::setLargeText(bool value)
{
    settings.setValue("largeText", value);
    emit largeTextChanged();
}
QString AppStore::journey() const
{
    return settings.value("journey", "daily").toString();
}
void AppStore::setJourney(const QString &value)
{
    const QStringList supported{"daily", "discover", "family", "study"};
    settings.setValue("journey", supported.contains(value) ? value : "daily");
    emit journeyChanged();
}

void AppStore::fail(const QString &message)
{
    lastError = message;
    emit errorChanged();
}
QString AppStore::language() const
{
    return settings.value("language", "en").toString();
}
void AppStore::setLanguage(const QString &value)
{
    settings.setValue("language", normalLocale(value));
    emit languageChanged();
}
QString AppStore::contentLanguage() const
{
    return settings.value("contentLanguage", "en").toString();
}
void AppStore::setContentLanguage(const QString &value)
{
    settings.setValue("contentLanguage", normalLocale(value));
    emit contentLanguageChanged();
}
bool AppStore::dark() const
{
    return settings.value("dark", false).toBool();
}
void AppStore::setDark(bool value)
{
    settings.setValue("dark", value);
    emit darkChanged();
}
int AppStore::fontSize() const
{
    return settings.value("fontSize", 19).toInt();
}
void AppStore::setFontSize(int value)
{
    settings.setValue("fontSize", qBound(14, value, 34));
    emit fontSizeChanged();
}
double AppStore::lineSpacing() const
{
    return settings.value("lineSpacing", 1.5).toDouble();
}
void AppStore::setLineSpacing(double value)
{
    settings.setValue("lineSpacing", qBound(1.2, value, 2.2));
    emit lineSpacingChanged();
}
void AppStore::seed()
{
    QFile file(":/content/starter.json");
    if (!file.open(QIODevice::ReadOnly))
    {
        fail("Starter content unavailable");
        return;
    }
    const QJsonArray arr = QJsonDocument::fromJson(file.readAll()).array();
    db.transaction();
    for (const auto &entry : arr)
    {
        const auto o = entry.toObject();
        QSqlQuery q(db);
        q.prepare("INSERT OR IGNORE INTO content VALUES(?,?,?,?,?,?,?)");
        for (const auto &key : {"id", "lang", "category", "title", "body", "source"})
            q.addBindValue(o.value(key).toString());
        q.addBindValue(o.value("version").toInt());
        if (!q.exec())
        {
            db.rollback();
            fail(q.lastError().text());
            return;
        }
    }
    db.commit();
}
QVariantList AppStore::items(const QString &category, const QString &query) const
{
    QVariantList result;
    if (!db.isOpen())
        return result;
    QSqlQuery q(db);
    QString sql = "SELECT id, title, category, lang FROM content WHERE (lang=? OR lang='en')";
    if (!category.isEmpty())
        sql += " AND category=?";
    if (!query.isEmpty())
        sql += " AND (title LIKE ? OR body LIKE ?)";
    sql += " ORDER BY CASE WHEN lang=? THEN 0 ELSE 1 END,title";
    q.prepare(sql);
    q.addBindValue(contentLanguage());
    if (!category.isEmpty())
        q.addBindValue(category);
    if (!query.isEmpty())
    {
        q.addBindValue("%" + query + "%");
        q.addBindValue("%" + query + "%");
    }
    q.addBindValue(contentLanguage());
    q.exec();
    QSet<QString> seen;
    while (q.next())
    {
        const QString key = q.value(0).toString();
        if (seen.contains(key))
            continue;
        seen.insert(key);
        result.append(
            QVariantMap{{"id", key}, {"title", q.value(1)}, {"category", q.value(2)}, {"lang", q.value(3)}});
    }
    return result;
}
bool AppStore::openItem(const QString &itemId)
{
    QSqlQuery q(db);
    q.prepare("SELECT id,title,body,source,lang FROM content WHERE id=? AND (lang=? OR lang='en') ORDER BY "
              "CASE WHEN "
              "lang=? THEN 0 ELSE 1 END LIMIT 1");
    q.addBindValue(itemId);
    q.addBindValue(contentLanguage());
    q.addBindValue(contentLanguage());
    if (!q.exec() || !q.next())
    {
        fail("Content not found");
        return false;
    }
    id = q.value(0).toString();
    title = q.value(1).toString();
    body = q.value(2).toString();
    source = q.value(3).toString();
    itemLanguage = q.value(4).toString();
    settings.setValue("lastItem", id);
    emit currentChanged();
    return true;
}
void AppStore::saveProgress(int position)
{
    if (id.isEmpty())
        return;
    QSqlQuery q(db);
    q.prepare("INSERT OR REPLACE INTO progress VALUES(?,?)");
    q.addBindValue(id);
    q.addBindValue(qMax(0, position));
    q.exec();
}
int AppStore::progress() const
{
    QSqlQuery q(db);
    q.prepare("SELECT position FROM progress WHERE id=?");
    q.addBindValue(id);
    return q.exec() && q.next() ? q.value(0).toInt() : 0;
}
void AppStore::addHighlight(int start, int end, const QString &selected, const QString &note)
{
    if (id.isEmpty() || start < 0 || end <= start || end > body.size() ||
        body.mid(start, end - start) != selected)
    {
        fail("Invalid selection");
        return;
    }
    QSqlQuery v(db);
    v.prepare("SELECT version FROM content WHERE id=? AND lang=?");
    v.addBindValue(id);
    v.addBindValue(itemLanguage);
    if (!v.exec() || !v.next())
        return;
    QSqlQuery q(db);
    q.prepare(
        "INSERT INTO highlights(id,lang,version,start_pos,end_pos,selected,note) VALUES(?,?,?,?,?,?,?)");
    q.addBindValue(id);
    q.addBindValue(itemLanguage);
    q.addBindValue(v.value(0));
    q.addBindValue(start);
    q.addBindValue(end);
    q.addBindValue(selected);
    q.addBindValue(note);
    if (!q.exec())
        fail(q.lastError().text());
    else
    {
        ++changeRevision;
        emit libraryChanged();
    }
}
QVariantList AppStore::highlights() const
{
    QVariantList out;
    QSqlQuery q(db);
    q.prepare("SELECT uid,selected,note FROM highlights WHERE id=? AND lang=? ORDER BY uid DESC");
    q.addBindValue(id);
    q.addBindValue(itemLanguage);
    q.exec();
    while (q.next())
        out.append(QVariantMap{{"uid", q.value(0)}, {"selected", q.value(1)}, {"note", q.value(2)}});
    return out;
}
QVariantList AppStore::savedItems() const
{
    QVariantList out;
    QSqlQuery q(db);
    q.exec("SELECT b.id, COALESCE(c.title,b.id), COALESCE(c.lang,'') FROM bookmarks b LEFT JOIN content c ON "
           "c.id=b.id "
           "AND c.lang='en' ORDER BY 2");
    while (q.next())
        out.append(QVariantMap{{"id", q.value(0)}, {"title", q.value(1)}, {"lang", q.value(2)}});
    return out;
}
QVariantList AppStore::allHighlights() const
{
    QVariantList out;
    QSqlQuery q(db);
    q.exec("SELECT "
           "h.uid,h.id,COALESCE(c.title,h.id),h.selected,h.note,h.lang,h.version,COALESCE(c.version,-1) FROM "
           "highlights h LEFT JOIN content c ON c.id=h.id AND c.lang=h.lang ORDER BY h.uid DESC");
    while (q.next())
        out.append(QVariantMap{{"uid", q.value(0)},
                               {"id", q.value(1)},
                               {"title", q.value(2)},
                               {"selected", q.value(3)},
                               {"note", q.value(4)},
                               {"lang", q.value(5)},
                               {"outdated", q.value(6).toInt() != q.value(7).toInt()}});
    return out;
}
void AppStore::removeHighlight(int uid)
{
    QSqlQuery q(db);
    q.prepare("DELETE FROM highlights WHERE uid=?");
    q.addBindValue(uid);
    q.exec();
    ++changeRevision;
    emit libraryChanged();
}
bool AppStore::bookmarked() const
{
    QSqlQuery q(db);
    q.prepare("SELECT 1 FROM bookmarks WHERE id=?");
    q.addBindValue(id);
    return q.exec() && q.next();
}
void AppStore::toggleBookmark()
{
    if (id.isEmpty())
        return;
    QSqlQuery q(db);
    q.prepare(bookmarked() ? "DELETE FROM bookmarks WHERE id=?" : "INSERT INTO bookmarks VALUES(?)");
    q.addBindValue(id);
    q.exec();
    ++changeRevision;
    emit libraryChanged();
}
bool AppStore::exportBackup(const QString &path)
{
    QJsonObject root{{"format", 1}};
    QJsonArray notes, marks, positions;
    QSqlQuery q(db);
    q.exec("SELECT id,lang,version,start_pos,end_pos,selected,note FROM highlights");
    while (q.next())
        notes.append(QJsonObject{{"id", q.value(0).toString()},
                                 {"lang", q.value(1).toString()},
                                 {"version", q.value(2).toInt()},
                                 {"start", q.value(3).toInt()},
                                 {"end", q.value(4).toInt()},
                                 {"selected", q.value(5).toString()},
                                 {"note", q.value(6).toString()}});
    q.exec("SELECT id FROM bookmarks");
    while (q.next())
        marks.append(q.value(0).toString());
    q.exec("SELECT id,position FROM progress");
    while (q.next())
        positions.append(QJsonObject{{"id", q.value(0).toString()}, {"position", q.value(1).toInt()}});
    root["highlights"] = notes;
    root["bookmarks"] = marks;
    root["progress"] = positions;
    QSaveFile f(QUrl(path).isLocalFile() ? QUrl(path).toLocalFile() : path);
    if (!f.open(QIODevice::WriteOnly))
    {
        fail(f.errorString());
        return false;
    }
    const QByteArray bytes = QJsonDocument(root).toJson();
    if (f.write(bytes) != bytes.size() || !f.commit())
    {
        fail(f.errorString());
        return false;
    }
    return true;
}
bool AppStore::importBackup(const QString &path)
{
    QFile f(QUrl(path).isLocalFile() ? QUrl(path).toLocalFile() : path);
    if (!f.open(QIODevice::ReadOnly))
    {
        fail(f.errorString());
        return false;
    }
    QJsonParseError e;
    const auto doc = QJsonDocument::fromJson(f.readAll(), &e);
    const auto root = doc.object();
    if (e.error != QJsonParseError::NoError || root.value("format").toInt() != 1 ||
        !root.value("highlights").isArray() || !root.value("bookmarks").isArray() ||
        !root.value("progress").isArray())
    {
        fail("Invalid backup");
        return false;
    }
    if (!db.transaction())
        return false;
    for (const auto &v : root.value("highlights").toArray())
    {
        auto o = v.toObject();
        QSqlQuery q(db);
        q.prepare(
            "INSERT INTO highlights(id,lang,version,start_pos,end_pos,selected,note) VALUES(?,?,?,?,?,?,?)");
        for (const auto &key : {"id", "lang"})
            q.addBindValue(o.value(key).toString());
        for (const auto &key : {"version", "start", "end"})
            q.addBindValue(o.value(key).toInt());
        q.addBindValue(o.value("selected").toString());
        q.addBindValue(o.value("note").toString());
        if (!q.exec())
        {
            db.rollback();
            fail(q.lastError().text());
            return false;
        }
    }
    for (const auto &v : root.value("bookmarks").toArray())
    {
        QSqlQuery q(db);
        q.prepare("INSERT OR IGNORE INTO bookmarks VALUES(?)");
        q.addBindValue(v.toString());
        if (!q.exec())
        {
            db.rollback();
            return false;
        }
    }
    for (const auto &v : root.value("progress").toArray())
    {
        auto o = v.toObject();
        QSqlQuery q(db);
        q.prepare("INSERT OR REPLACE INTO progress VALUES(?,?)");
        q.addBindValue(o.value("id").toString());
        q.addBindValue(o.value("position").toInt());
        if (!q.exec())
        {
            db.rollback();
            return false;
        }
    }
    db.commit();
    ++changeRevision;
    emit libraryChanged();
    return true;
}
bool AppStore::playLocal(const QString &path)
{
    const QUrl url = QUrl(path);
    const QString local = url.isLocalFile() ? url.toLocalFile() : path;
    if (!QFile::exists(local))
    {
        fail("Audio file missing");
        return false;
    }
#ifdef LUMEN_MULTIMEDIA
    player.setSource(QUrl::fromLocalFile(local));
    player.play();
    return true;
#else
    fail("Qt Multimedia is not installed in this build");
    return false;
#endif
}
bool AppStore::addLocalAudio(const QString &path)
{
    const QUrl url(path);
    const QString local = url.isLocalFile() ? url.toLocalFile() : path;
    QFileInfo info(local);
    if (!info.isFile())
    {
        fail("Audio file missing");
        return false;
    }
    const QString suffix = info.suffix().toLower();
    if (!QStringList{"mp3", "m4a", "wav", "ogg", "flac"}.contains(suffix))
    {
        fail("Unsupported audio format");
        return false;
    }
    QSqlQuery q(db);
    q.prepare("INSERT OR IGNORE INTO audio(title,path) VALUES(?,?)");
    q.addBindValue(info.completeBaseName());
    q.addBindValue(info.absoluteFilePath());
    if (!q.exec())
    {
        fail(q.lastError().text());
        return false;
    }
    ++changeRevision;
    emit libraryChanged();
    return true;
}
QVariantList AppStore::audioItems() const
{
    QVariantList out;
    QSqlQuery q(db);
    q.exec("SELECT uid,title,path FROM audio ORDER BY title");
    while (q.next())
        out.append(QVariantMap{{"uid", q.value(0)},
                               {"title", q.value(1)},
                               {"path", q.value(2)},
                               {"available", QFile::exists(q.value(2).toString())}});
    return out;
}
void AppStore::removeAudio(int uid)
{
    QSqlQuery q(db);
    q.prepare("DELETE FROM audio WHERE uid=?");
    q.addBindValue(uid);
    if (q.exec())
    {
        ++changeRevision;
        emit libraryChanged();
    }
}
bool AppStore::installContentPack(const QString &path)
{
    const QUrl url(path);
    QFile file(url.isLocalFile() ? url.toLocalFile() : path);
    if (!file.open(QIODevice::ReadOnly))
    {
        fail(file.errorString());
        return false;
    }
    if (file.size() > 20 * 1024 * 1024)
    {
        fail("Content pack too large");
        return false;
    }
    QJsonParseError err;
    const auto doc = QJsonDocument::fromJson(file.readAll(), &err);
    const auto root = doc.object();
    if (err.error != QJsonParseError::NoError || root.value("format").toInt() != 1 ||
        !root.value("items").isArray() || !root.value("sha256").isString())
    {
        fail("Invalid content pack");
        return false;
    }
    const auto items = root.value("items").toArray();
    const auto digest = QCryptographicHash::hash(QJsonDocument(items).toJson(QJsonDocument::Compact),
                                                 QCryptographicHash::Sha256)
                            .toHex();
    if (QString::fromLatin1(digest) != root.value("sha256").toString().toLower())
    {
        fail("Content checksum mismatch");
        return false;
    }
    if (!db.transaction())
    {
        fail(db.lastError().text());
        return false;
    }
    for (const auto &v : items)
    {
        if (!v.isObject())
        {
            db.rollback();
            fail("Invalid content item");
            return false;
        }
        const auto o = v.toObject();
        const QString lang = o.value("lang").toString(), itemId = o.value("id").toString(),
                      license = o.value("license").toString();
        if (!locales.contains(lang) || itemId.isEmpty() || o.value("title").toString().isEmpty() ||
            o.value("body").toString().isEmpty() || o.value("source").toString().isEmpty() ||
            license.isEmpty() || o.value("version").toInt() < 1)
        {
            db.rollback();
            fail("Missing content metadata");
            return false;
        }
        QSqlQuery q(db);
        q.prepare("INSERT INTO content(id,lang,category,title,body,source,version) VALUES(?,?,?,?,?,?,?) ON "
                  "CONFLICT(id,lang) DO UPDATE SET "
                  "category=excluded.category,title=excluded.title,body=excluded.body,source=excluded.source,"
                  "version="
                  "excluded.version WHERE excluded.version>content.version");
        for (const auto &key : {"id", "lang", "category", "title", "body", "source"})
            q.addBindValue(o.value(key).toString());
        q.addBindValue(o.value("version").toInt());
        if (!q.exec())
        {
            db.rollback();
            fail(q.lastError().text());
            return false;
        }
    }
    if (!db.commit())
    {
        fail(db.lastError().text());
        return false;
    }
    ++changeRevision;
    emit libraryChanged();
    return true;
}
bool AppStore::playing() const
{
#ifdef LUMEN_MULTIMEDIA
    return player.isPlaying();
#else
    return false;
#endif
}
qint64 AppStore::playbackPosition() const
{
#ifdef LUMEN_MULTIMEDIA
    return player.position();
#else
    return 0;
#endif
}
qint64 AppStore::playbackDuration() const
{
#ifdef LUMEN_MULTIMEDIA
    return player.duration();
#else
    return 0;
#endif
}
void AppStore::togglePlayback()
{
#ifdef LUMEN_MULTIMEDIA
    if (player.isPlaying())
        player.pause();
    else
        player.play();
#else
    fail("Qt Multimedia is not installed in this build");
#endif
}
void AppStore::seek(qint64 position)
{
#ifdef LUMEN_MULTIMEDIA
    player.setPosition(position);
#else
    Q_UNUSED(position)
#endif
}
void AppStore::setVolume(float volume)
{
#ifdef LUMEN_MULTIMEDIA
    audio.setVolume(qBound(0.0f, volume, 1.0f));
#else
    Q_UNUSED(volume)
#endif
}
