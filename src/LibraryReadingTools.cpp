#include "LibraryStore.h"
#include "PdfRuntime.h"
#include <QDateTime>
#include <QMutexLocker>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <functional>

bool LibraryStore::initializeReadingTools()
{
    QSqlQuery query(db);
    if (query.exec("CREATE TABLE IF NOT EXISTS pdf_bookmarks(book_id TEXT NOT NULL,page INTEGER NOT NULL,"
                   "created TEXT NOT NULL,PRIMARY KEY(book_id,page))"))
        return true;
    fail(query.lastError().text());
    return false;
}
bool LibraryStore::pageBookmarked() const
{
    QSqlQuery query(db);
    query.prepare("SELECT 1 FROM pdf_bookmarks WHERE book_id=? AND page=?");
    query.addBindValue(bookId);
    query.addBindValue(page);
    return query.exec() && query.next();
}
bool LibraryStore::toggleBookmark()
{
    if (!document || bookId.isEmpty())
        return false;
    if (pageBookmarked())
        return removeBookmark(bookId, page);
    QSqlQuery query(db);
    query.prepare("INSERT INTO pdf_bookmarks(book_id,page,created) VALUES(?,?,?)");
    query.addBindValue(bookId);
    query.addBindValue(page);
    query.addBindValue(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    if (!query.exec())
    {
        fail(query.lastError().text());
        return false;
    }
    emit bookmarksChanged();
    return true;
}
bool LibraryStore::removeBookmark(const QString &id, int index)
{
    QSqlQuery query(db);
    query.prepare("DELETE FROM pdf_bookmarks WHERE book_id=? AND page=?");
    query.addBindValue(id);
    query.addBindValue(index);
    if (!query.exec())
    {
        fail(query.lastError().text());
        return false;
    }
    emit bookmarksChanged();
    return query.numRowsAffected() > 0;
}
QVariantList LibraryStore::allBookmarks() const
{
    QSqlQuery query(db);
    QVariantList result;
    query.exec(
        "SELECT m.book_id,b.title,m.page,m.created FROM pdf_bookmarks m JOIN books b ON b.id=m.book_id "
        "ORDER BY m.created DESC,m.book_id,m.page");
    while (query.next())
        result.append(QVariantMap{{"id", query.value(0)},
                                  {"title", query.value(1)},
                                  {"page", query.value(2)},
                                  {"created", query.value(3)}});
    return result;
}
QVariantList LibraryStore::contents() const
{
    QMutexLocker lock(&mutex);
    QVariantList result;
    if (!document || !pdf->ready)
        return result;
    QSet<quintptr> visited;
    std::function<void(FPDF_BOOKMARK, int)> visit = [&](FPDF_BOOKMARK bookmark, int depth) {
        while (bookmark && result.size() < 2000 && visited.size() < 4000 && depth < 9)
        {
            if (visited.contains(quintptr(bookmark)))
                return;
            visited.insert(quintptr(bookmark));
            const auto size = pdf->bookmarkTitle(bookmark, nullptr, 0);
            if (size >= 2 && size <= 20000)
            {
                QVector<unsigned short> buffer((size + 1) / 2);
                if (pdf->bookmarkTitle(bookmark, buffer.data(), size) == size)
                {
                    const auto title = QString::fromUtf16(
                        reinterpret_cast<const char16_t *>(buffer.constData()), size / 2 - 1);
                    auto dest = pdf->bookmarkDest(document, bookmark);
                    const int index = dest ? pdf->destinationPage(document, dest) : -1;
                    result.append(QVariantMap{{"title", title},
                                              {"page", index >= 0 && index < pages ? index : -1},
                                              {"depth", depth}});
                }
            }
            visit(pdf->firstBookmark(document, bookmark), depth + 1);
            bookmark = pdf->nextBookmark(document, bookmark);
        }
    };
    visit(pdf->firstBookmark(document, nullptr), 0);
    return result;
}
