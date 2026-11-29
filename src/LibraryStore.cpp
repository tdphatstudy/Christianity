#include "LibraryStore.h"
#include "FaithContent.h"
#include "PdfRuntime.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLibrary>
#include <QMutexLocker>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUrl>
#include <QUuid>
#include <QtConcurrentRun>
#include <cmath>
#include <fpdf_text.h>
#include <fpdfview.h>

LibraryStore::LibraryStore(QObject *parent) : QObject(parent), pdf(std::make_unique<PdfRuntime>())
{
    connect(&searchWatcher, &QFutureWatcher<int>::finished, this, [this] {
        searchActive = false;
        emit searchChanged();
        if (stopSearch.load() || searchBookId != bookId)
            return;
        const int found = searchWatcher.result();
        if (found >= 0)
            setPageNumber(found);
        else
            fail("No matching text found. Scanned pages may not contain searchable text.");
    });
    dataDir = qEnvironmentVariable("LUMEN_DATA_DIR",
                                   QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    QDir().mkpath(dataDir + "/books");
    db = QSqlDatabase::addDatabase("QSQLITE", QUuid::createUuid().toString());
    db.setDatabaseName(dataDir + "/library.sqlite");
    if (!db.open())
    {
        fail(db.lastError().text());
        return;
    }
    QSqlQuery q(db);
    if (!q.exec("CREATE TABLE IF NOT EXISTS books(id TEXT PRIMARY KEY,title TEXT,path TEXT,pages "
                "INTEGER,page INTEGER "
                "DEFAULT 0,source TEXT,rights TEXT,last_read TEXT)"))
    {
        fail(q.lastError().text());
        return;
    }
    q.exec("CREATE TABLE IF NOT EXISTS book_notes(uid INTEGER PRIMARY KEY,id TEXT,page INTEGER,note "
           "TEXT,created TEXT)");
    if (!initializeAnnotations())
        return;
    if (!initializeReadingTools())
        return;
    for (const auto &column : {"tradition", "language", "year", "category"})
    {
        QSqlQuery columns(db);
        columns.exec("PRAGMA table_info(books)");
        bool exists = false;
        while (columns.next())
            exists |= columns.value(1).toString() == column;
        if (!exists && !q.exec("ALTER TABLE books ADD COLUMN " + QString(column) + " TEXT"))
        {
            fail(q.lastError().text());
            return;
        }
    }
    seedBundledBooks();
    if (!pdf->ready)
        fail("PDF reader runtime is unavailable. Reinstall the complete Lumen folder.");
}
LibraryStore::~LibraryStore()
{
    cancelSearch();
    searchWatcher.waitForFinished();
    if (document && pdf->ready)
        pdf->close(document);
    const auto name = db.connectionName();
    db.close();
    db = QSqlDatabase();
    QSqlDatabase::removeDatabase(name);
}
void LibraryStore::fail(const QString &text)
{
    message = text;
    emit errorChanged();
}
QVariantList LibraryStore::books() const
{
    QVariantList out;
    QSqlQuery q(db);
    q.exec("SELECT "
           "id,title,pages,page,source,rights,last_read,COALESCE(tradition,'personal'),COALESCE(language,'"
           "Unknown'),"
           "year,category FROM books ORDER BY last_read DESC,title");
    while (q.next())
        out.append(QVariantMap{{"id", q.value(0)},
                               {"title", q.value(1)},
                               {"pages", q.value(2)},
                               {"page", q.value(3)},
                               {"source", q.value(4)},
                               {"rights", q.value(5)},
                               {"lastRead", q.value(6)},
                               {"tradition", q.value(7)},
                               {"language", q.value(8)},
                               {"year", q.value(9)},
                               {"category", q.value(10)}});
    return out;
}
void LibraryStore::seedBundledBooks()
{
    const auto directory = QCoreApplication::applicationDirPath() + "/books/";
    QFile catalog(directory + "sources.json");
    if (!catalog.open(QIODevice::ReadOnly))
    {
        fail("The bundled book catalog is missing.");
        return;
    }
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(catalog.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isArray())
    {
        fail("The bundled book catalog is invalid.");
        return;
    }
    for (const auto &value : document.array())
    {
        const auto item = value.toObject();
        const auto filename = item.value("file").toString();
        const auto hash = item.value("sha256").toString();
        if (filename.isEmpty() || QFileInfo(filename).fileName() != filename || hash.size() != 64 ||
            !FaithContent::traditions().contains(item.value("tradition").toString()))
        {
            fail("A bundled book has invalid catalog metadata.");
            return;
        }
        const auto name = item.value("displayTitle").toString(item.value("title").toString());
        QSqlQuery existing(db);
        existing.prepare("SELECT path FROM books WHERE id=?");
        existing.addBindValue(hash);
        const bool installed =
            existing.exec() && existing.next() && QFile::exists(existing.value(0).toString());
        if (!installed)
        {
            QFile source(directory + filename);
            if (!source.open(QIODevice::ReadOnly))
            {
                fail("A bundled PDF is missing: " + filename);
                continue;
            }
            if (QString::fromLatin1(
                    QCryptographicHash::hash(source.readAll(), QCryptographicHash::Sha256).toHex()) != hash)
            {
                fail("A bundled PDF failed its checksum: " + filename);
                continue;
            }
            if (!addBook(directory + filename, name, item.value("source").toString(),
                         item.value("rights").toString()))
                continue;
        }
        QSqlQuery update(db);
        update.prepare(
            "UPDATE books SET title=?,tradition=?,language=?,year=?,category=?,source=?,rights=? WHERE id=?");
        update.addBindValue(name);
        for (const auto &key : {"tradition", "language", "year", "category", "source", "rights"})
            update.addBindValue(item.value(key).toVariant());
        update.addBindValue(hash);
        if (!update.exec())
            fail(update.lastError().text());
    }
}
bool LibraryStore::addBook(const QString &path, const QString &name, const QString &source,
                           const QString &rights)
{
    if (!pdf->ready)
    {
        fail("PDF reader unavailable");
        return false;
    }
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
    {
        fail(f.errorString());
        return false;
    }
    if (f.size() > 150 * 1024 * 1024)
    {
        fail("Please choose a PDF smaller than 150 MB.");
        return false;
    }
    auto bytes = f.readAll();
    if (!bytes.startsWith("%PDF-"))
    {
        fail("This file is not a PDF.");
        return false;
    }
    QMutexLocker lock(&mutex);
    auto doc = pdf->load(bytes.constData(), size_t(bytes.size()), nullptr);
    if (!doc)
    {
        fail("Cannot open this PDF. It may be damaged or password protected.");
        return false;
    }
    int count = pdf->count(doc);
    pdf->close(doc);
    if (count < 1)
    {
        fail("This PDF has no readable pages.");
        return false;
    }
    QString hash = QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
    QString dest = dataDir + "/books/" + hash + ".pdf";
    if (!QFile::exists(dest))
    {
        QSaveFile saved(dest);
        if (!saved.open(QIODevice::WriteOnly) || saved.write(bytes) != bytes.size() || !saved.commit())
        {
            fail("Cannot store book in library.");
            return false;
        }
    }
    QSqlQuery q(db);
    q.prepare("INSERT OR IGNORE INTO books(id,title,path,pages,page,source,rights) VALUES(?,?,?,?,0,?,?)");
    q.addBindValue(hash);
    q.addBindValue(name);
    q.addBindValue(dest);
    q.addBindValue(count);
    q.addBindValue(source);
    q.addBindValue(rights);
    if (!q.exec())
    {
        fail(q.lastError().text());
        return false;
    }
    message.clear();
    emit errorChanged();
    emit libraryChanged();
    return true;
}
bool LibraryStore::importPdf(const QString &url)
{
    QUrl u(url);
    QString path = u.isLocalFile() ? u.toLocalFile() : url;
    return addBook(path, QFileInfo(path).completeBaseName(), "Imported from your device",
                   "Personal library copy; no redistribution permission implied.");
}
bool LibraryStore::openBook(const QString &id)
{
    cancelSearch();
    QSqlQuery q(db);
    q.prepare("SELECT title,path,page,COALESCE(language,'Unknown') FROM books WHERE id=?");
    q.addBindValue(id);
    if (!q.exec() || !q.next())
    {
        fail("Book not found.");
        return false;
    }
    QFile f(q.value(1).toString());
    if (!f.open(QIODevice::ReadOnly))
    {
        fail("Book file is missing.");
        return false;
    }
    auto bytes = f.readAll();
    if (id.size() == 64 &&
        QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex()) != id)
    {
        fail("This PDF has changed. Import it as a new edition to keep existing notes anchored to their "
             "original file.");
        return false;
    }
    QMutexLocker lock(&mutex);
    auto doc = pdf->ready ? pdf->load(bytes.constData(), size_t(bytes.size()), nullptr) : nullptr;
    if (!doc)
    {
        lock.unlock();
        fail("Cannot open PDF.");
        return false;
    }
    const int loadedPages = pdf->count(doc);
    if (loadedPages < 1)
    {
        pdf->close(doc);
        lock.unlock();
        fail("This PDF has no readable pages.");
        return false;
    }
    if (document)
        pdf->close(document);
    document = doc;
    documentBytes = std::move(bytes);
    bookId = id;
    bookTitle = q.value(0).toString();
    bookLanguage = q.value(3).toString();
    pages = loadedPages;
    page = qBound(0, q.value(2).toInt(), pages - 1);
    refreshPageAspect();
    lock.unlock();
    message.clear();
    emit errorChanged();
    emit documentChanged();
    emit pageChanged();
    setPageNumber(page);
    return true;
}
void LibraryStore::setPageNumber(int value)
{
    if (!document)
        return;
    {
        QMutexLocker lock(&mutex);
        page = qBound(0, value, pages - 1);
        refreshPageAspect();
    }
    QSqlQuery q(db);
    q.prepare("UPDATE books SET page=?,last_read=? WHERE id=?");
    q.addBindValue(page);
    q.addBindValue(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    q.addBindValue(bookId);
    if (!q.exec())
        fail(q.lastError().text());
    emit pageChanged();
    emit libraryChanged();
    emit notesChanged();
    emit highlightsChanged();
    emit bookmarksChanged();
}
QString LibraryStore::pageText() const
{
    QMutexLocker lock(&mutex);
    return document ? pdf->extract(document, page) : QString();
}
void LibraryStore::refreshPageAspect()
{
    pageAspectValue = 1.4142135623730951;
    if (!document || !pdf->ready)
        return;
    auto loaded = pdf->loadPage(document, page);
    if (!loaded)
        return;
    const double width = pdf->width(loaded), height = pdf->height(loaded);
    if (std::isfinite(width) && std::isfinite(height) && width > 0 && height > 0)
        pageAspectValue = height / width;
    pdf->closePage(loaded);
}
QImage LibraryStore::render(const QString &id, int index, int targetWidth)
{
    QMutexLocker lock(&mutex);
    if (!document || id != bookId || index < 0 || index >= pages)
        return {};
    auto p = pdf->loadPage(document, index);
    if (!p)
        return {};
    double w = pdf->width(p), h = pdf->height(p);
    if (!std::isfinite(w) || !std::isfinite(h) || w <= 0 || h <= 0)
    {
        pdf->closePage(p);
        return {};
    }
    const double scale = qMin(double(qBound(160, targetWidth, 2200)) / w, 3500.0 / h);
    int width = qMax(1, qRound(w * scale)), height = qMax(1, qRound(h * scale));
    QImage image(width, height, QImage::Format_RGB32);
    image.fill(Qt::white);
    auto bitmap = pdf->bitmap(width, height, FPDFBitmap_BGRx, image.bits(), image.bytesPerLine());
    if (bitmap)
    {
        pdf->render(bitmap, p, 0, 0, width, height, 0, FPDF_ANNOT);
        pdf->destroyBitmap(bitmap);
    }
    pdf->closePage(p);
    return image;
}
void LibraryStore::savePageNote(const QString &text)
{
    if (bookId.isEmpty() || text.trimmed().isEmpty())
        return;
    QSqlQuery q(db);
    q.prepare("INSERT INTO book_notes(id,page,note,created) VALUES(?,?,?,?)");
    q.addBindValue(bookId);
    q.addBindValue(page);
    q.addBindValue(text.trimmed());
    q.addBindValue(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    if (!q.exec())
        fail(q.lastError().text());
    else
        emit notesChanged();
}
QVariantList LibraryStore::pageNotes() const
{
    QVariantList out;
    QSqlQuery q(db);
    q.prepare("SELECT page,note,created FROM book_notes WHERE id=? ORDER BY uid DESC");
    q.addBindValue(bookId);
    q.exec();
    while (q.next())
        out.append(QVariantMap{{"page", q.value(0)}, {"note", q.value(1)}, {"created", q.value(2)}});
    return out;
}
QVariantList LibraryStore::allNotes() const
{
    QVariantList out;
    QSqlQuery q(db);
    q.exec("SELECT n.id,b.title,n.page,n.note,n.created FROM book_notes n JOIN books b ON b.id=n.id ORDER BY "
           "n.uid DESC");
    while (q.next())
        out.append(QVariantMap{{"id", q.value(0)},
                               {"title", q.value(1)},
                               {"page", q.value(2)},
                               {"note", q.value(3)},
                               {"created", q.value(4)}});
    return out;
}
void LibraryStore::cancelSearch()
{
    stopSearch.store(true);
}

void LibraryStore::findText(const QString &text)
{
    if (text.trimmed().isEmpty() || !document || searchActive)
        return;
    const QByteArray snapshot = documentBytes;
    const QString needle = text.trimmed().normalized(QString::NormalizationForm_C);
    const int startPage = page;
    searchBookId = bookId;
    stopSearch.store(false);
    searchActive = true;
    message.clear();
    emit errorChanged();
    emit searchChanged();
    searchWatcher.setFuture(QtConcurrent::run([this, snapshot, needle, startPage] {
        FPDF_DOCUMENT searchDocument = nullptr;
        int count = 0;
        {
            QMutexLocker lock(&mutex);
            searchDocument = pdf->load(snapshot.constData(), size_t(snapshot.size()), nullptr);
            if (!searchDocument)
                return -1;
            count = pdf->count(searchDocument);
        }
        int found = -1;
        for (int offset = 1; offset <= count && !stopSearch.load(); ++offset)
        {
            const int index = (startPage + offset) % count;
            QString extracted;
            {
                QMutexLocker lock(&mutex);
                extracted = pdf->extract(searchDocument, index);
            }
            if (extracted.normalized(QString::NormalizationForm_C).contains(needle, Qt::CaseInsensitive))
            {
                found = index;
                break;
            }
        }
        {
            QMutexLocker lock(&mutex);
            pdf->close(searchDocument);
        }
        return found;
    }));
}
QVariantMap LibraryStore::dailyQuote() const
{
    return quoteIn("en");
}
QVariantMap LibraryStore::quoteIn(const QString &language) const
{
    static const QList<QPair<QString, QString>> quotes = {
        {"Give us this day our daily bread.", "The Lord’s Prayer"},
        {"Forgive us our trespasses, as we forgive those who trespass against us.", "The Lord’s Prayer"},
        {"Thy will be done on earth as it is in heaven.", "The Lord’s Prayer"},
        {"Hail Mary, full of grace, the Lord is with thee.", "The Hail Mary"},
        {"Pray for us sinners, now and at the hour of our death.", "The Hail Mary"},
        {"Glory be to the Father, and to the Son, and to the Holy Ghost.", "The Glory Be"}};
    // Excerpts of the traditional prayers recorded with their source in content/rosary.json.
    static const QList<QPair<QString, QString>> vietnamese = {
        {"Xin Cha cho chúng con hôm nay lương thực hằng ngày.", "Kinh Lạy Cha"},
        {"Tha nợ chúng con như chúng con cũng tha kẻ có nợ chúng con.", "Kinh Lạy Cha"},
        {"Ý Cha thể hiện dưới đất cũng như trên trời.", "Kinh Lạy Cha"},
        {"Kính mừng Maria đầy ơn phúc, Đức Chúa Trời ở cùng Bà.", "Kinh Kính Mừng"},
        {"Cầu cho chúng con là kẻ có tội khi nay và trong giờ lâm tử.", "Kinh Kính Mừng"},
        {"Sáng danh Đức Chúa Cha, và Đức Chúa Con và Đức Chúa Thánh Thần.", "Kinh Sáng Danh"}};
    const auto index = (QDate::currentDate().toJulianDay() + quoteOffset) % quotes.size();
    if (language == "vi")
        return {{"text", vietnamese[index].first},
                {"prayer", vietnamese[index].second},
                {"source", "Kinh truyền thống · Cộng đoàn Công giáo Việt Nam, Sydney · chờ duyệt"},
                {"language", "Tiếng Việt"},
                {"locale", "vi"}};
    const auto &quote = quotes[index];
    return {{"text", quote.first},
            {"prayer", quote.second},
            {"source", "Traditional English prayer · A Manual of Prayers (1888)"},
            {"language", "English"},
            {"locale", "en"}};
}
void LibraryStore::anotherQuote()
{
    quoteOffset += 1 + QRandomGenerator::global()->bounded(5);
    emit quoteChanged();
}
