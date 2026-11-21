#include "LibraryStore.h"
#include "PdfRuntime.h"
#include "PdfSelection.h"
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMutexLocker>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

bool LibraryStore::initializeAnnotations()
{
    QSqlQuery query(db);
    if (!query.exec("CREATE TABLE IF NOT EXISTS pdf_highlights("
                    "uid TEXT PRIMARY KEY,book_id TEXT NOT NULL,page INTEGER NOT NULL,"
                    "start INTEGER NOT NULL,count INTEGER NOT NULL,selected TEXT NOT NULL,"
                    "rects TEXT NOT NULL,color TEXT NOT NULL,note TEXT NOT NULL,created TEXT NOT NULL,"
                    "UNIQUE(book_id,page,start,count))"))
    {
        fail(query.lastError().text());
        return false;
    }
    return true;
}
QString LibraryStore::selectionPageText() const
{
    QMutexLocker lock(&mutex);
    return PdfSelection(*pdf, document, page).plainText();
}
QVariantMap LibraryStore::selectText(double x1, double y1, double x2, double y2) const
{
    QMutexLocker lock(&mutex);
    auto selection = PdfSelection(*pdf, document, page).atPoints(x1, y1, x2, y2);
    if (!selection.isEmpty())
    {
        selection["bookId"] = bookId;
        selection["page"] = page;
    }
    return selection;
}
QVariantMap LibraryStore::selectTextOffsets(int start, int end) const
{
    QMutexLocker lock(&mutex);
    auto selection = PdfSelection(*pdf, document, page).atTextOffsets(start, end);
    if (!selection.isEmpty())
    {
        selection["bookId"] = bookId;
        selection["page"] = page;
    }
    return selection;
}
bool LibraryStore::saveHighlight(const QVariantMap &selection, const QString &color, const QString &note)
{
    if (note.size() > 20000)
    {
        fail("Reflections can contain up to 20,000 characters.");
        return false;
    }
    if (selection.isEmpty() || selection.value("bookId").toString() != bookId ||
        selection.value("page").toInt() != page || !QStringList{"amber", "sage", "rose"}.contains(color))
    {
        fail("Select text on the current page before saving a highlight.");
        return false;
    }
    QVariantMap checked;
    {
        QMutexLocker lock(&mutex);
        checked = PdfSelection(*pdf, document, page)
                      .range(selection.value("start").toInt(), selection.value("count").toInt());
    }
    if (checked.isEmpty() || checked.value("text") != selection.value("text"))
    {
        fail("The selected passage could not be verified. Please select it again.");
        return false;
    }
    QSqlQuery query(db);
    query.prepare(
        "INSERT INTO pdf_highlights(uid,book_id,page,start,count,selected,rects,color,note,created) "
        "VALUES(?,?,?,?,?,?,?,?,?,?) ON CONFLICT(book_id,page,start,count) DO UPDATE SET "
        "color=excluded.color,note=excluded.note");
    const QString rects =
        QString::fromUtf8(QJsonDocument(QJsonArray::fromVariantList(checked.value("rects").toList()))
                              .toJson(QJsonDocument::Compact));
    const QVariantList values{QUuid::createUuid().toString(QUuid::WithoutBraces),
                              bookId,
                              page,
                              checked.value("start"),
                              checked.value("count"),
                              checked.value("text"),
                              rects,
                              color,
                              note.trimmed(),
                              QDateTime::currentDateTimeUtc().toString(Qt::ISODate)};
    for (const auto &value : values)
        query.addBindValue(value);
    if (!query.exec())
    {
        fail(query.lastError().text());
        return false;
    }
    message.clear();
    emit errorChanged();
    emit highlightsChanged();
    return true;
}
QVariantList LibraryStore::pageHighlights() const
{
    QVariantList result;
    QSqlQuery query(db);
    query.prepare("SELECT uid,start,count,selected,color,note,created FROM pdf_highlights "
                  "WHERE book_id=? AND page=? ORDER BY created,uid");
    query.addBindValue(bookId);
    query.addBindValue(page);
    if (!query.exec())
        return result;
    QMutexLocker lock(&mutex);
    PdfSelection text(*pdf, document, page);
    while (query.next())
    {
        const auto checked = text.range(query.value(1).toInt(), query.value(2).toInt());
        const bool verified = !checked.isEmpty() && checked.value("text") == query.value(3);
        result.append(QVariantMap{{"uid", query.value(0)},
                                  {"start", query.value(1)},
                                  {"count", query.value(2)},
                                  {"text", query.value(3)},
                                  {"color", query.value(4)},
                                  {"note", query.value(5)},
                                  {"created", query.value(6)},
                                  {"verified", verified},
                                  {"rects", verified ? checked.value("rects") : QVariant(QVariantList())},
                                  {"bookId", bookId},
                                  {"page", page}});
    }
    return result;
}
QVariantList LibraryStore::allHighlights() const
{
    QVariantList result;
    QSqlQuery query(db);
    query.exec("SELECT h.uid,h.book_id,b.title,h.page,h.selected,h.color,h.note FROM pdf_highlights h "
               "JOIN books b ON b.id=h.book_id ORDER BY h.created DESC,h.uid");
    while (query.next())
        result.append(QVariantMap{{"uid", query.value(0)},
                                  {"id", query.value(1)},
                                  {"title", query.value(2)},
                                  {"page", query.value(3)},
                                  {"text", query.value(4)},
                                  {"color", query.value(5)},
                                  {"note", query.value(6)}});
    return result;
}
bool LibraryStore::removeHighlight(const QString &uid)
{
    QSqlQuery query(db);
    query.prepare("DELETE FROM pdf_highlights WHERE uid=?");
    query.addBindValue(uid);
    if (!query.exec())
    {
        fail(query.lastError().text());
        return false;
    }
    if (query.numRowsAffected() == 0)
        return false;
    emit highlightsChanged();
    return true;
}
