#include "LibraryStore.h"
#include <QCoreApplication>
#include <QFile>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

class LibraryTest : public QObject
{
    Q_OBJECT
  private slots:
    void bookmarksSurviveRestartAndStayWithTheirBook()
    {
        QTemporaryDir directory;
        qputenv("LUMEN_DATA_DIR", directory.path().toUtf8());
        QString id;
        {
            LibraryStore store;
            QVERIFY(!store.toggleBookmark());
            id = store.books().first().toMap()["id"].toString();
            QVERIFY(store.openBook(id));
            store.setPageNumber(30);
            QVERIFY(store.toggleBookmark());
            QVERIFY(store.pageBookmarked());
            store.setPageNumber(31);
            QVERIFY(!store.pageBookmarked());
            QCOMPARE(store.allBookmarks().size(), 1);
        }
        LibraryStore reopened;
        QVERIFY(reopened.openBook(id));
        reopened.setPageNumber(30);
        QVERIFY(reopened.pageBookmarked());
        QCOMPARE(reopened.allBookmarks().first().toMap()["page"].toInt(), 30);
        QVERIFY(reopened.toggleBookmark());
        QVERIFY(reopened.allBookmarks().isEmpty());
    }
    void vietnameseEditionSearchAndResume()
    {
        QTemporaryDir directory;
        qputenv("LUMEN_DATA_DIR", directory.path().toUtf8());
        QString id;
        int foundPage = -1;
        const QString phrase = QString::fromUtf8("Ban đầu");
        const QString note = QString::fromUtf8("Suy ngẫm về công trình sáng tạo — đọc lại cùng gia đình.");
        {
            LibraryStore store;
            for (const auto &value : store.books())
            {
                const auto book = value.toMap();
                if (book["language"].toString() != QString::fromUtf8("Tiếng Việt"))
                    continue;
                id = book["id"].toString();
                QCOMPARE(book["tradition"].toString(), QString("protestant"));
                QVERIFY(book["rights"].toString().contains("CC BY-SA 4.0"));
                QVERIFY(book["source"].toString().startsWith("https://ebible.org/"));
            }
            QVERIFY2(!id.isEmpty(), "The Vietnamese publisher edition must be seeded.");
            QVERIFY(store.openBook(id));
            QCOMPARE(store.pageCount(), 1686);
            const auto outline = store.contents();
            QVERIFY(!outline.isEmpty());
            bool hasDestination = false;
            for (const auto &entry : outline)
            {
                const auto item = entry.toMap();
                QVERIFY(!item["title"].toString().isEmpty());
                QVERIFY(item["page"].toInt() < store.pageCount());
                hasDestination |= item["page"].toInt() >= 0;
            }
            QVERIFY(hasDestination);
            QVERIFY(!store.render(id, 0, 640).isNull());
            store.findText(phrase);
            QTRY_VERIFY_WITH_TIMEOUT(!store.searching(), 30000);
            QVERIFY(store.pageText().contains(phrase, Qt::CaseInsensitive));
            foundPage = store.pageNumber();
            QVERIFY(foundPage > 0);
            store.setPageNumber(0);
            store.findText(phrase.toUpper().normalized(QString::NormalizationForm_D));
            QTRY_VERIFY_WITH_TIMEOUT(!store.searching(), 30000);
            QCOMPARE(store.pageNumber(), foundPage);
            store.savePageNote(note);
            const auto plain = store.selectionPageText();
            const int offset = plain.indexOf(phrase, 0, Qt::CaseInsensitive);
            QVERIFY(offset >= 0);
            const auto selected = store.selectTextOffsets(offset, offset + phrase.size());
            QCOMPARE(selected["text"].toString().toCaseFolded(), phrase.toCaseFolded());
            QVERIFY(store.saveHighlight(selected, "amber", note));
        }
        LibraryStore reopened;
        QVERIFY(reopened.openBook(id));
        QCOMPARE(reopened.pageNumber(), foundPage);
        QCOMPARE(reopened.pageNotes().first().toMap()["note"].toString(), note);
        QCOMPARE(reopened.pageHighlights().size(), 1);
        QVERIFY(reopened.pageHighlights().first().toMap()["verified"].toBool());
        QCOMPARE(reopened.pageHighlights().first().toMap()["note"].toString(), note);
    }

    void backgroundSearchAndCancel()
    {
        QTemporaryDir directory;
        qputenv("LUMEN_DATA_DIR", directory.path().toUtf8());
        LibraryStore store;
        QVERIFY(store.openBook(store.books().first().toMap()["id"].toString()));
        store.setPageNumber(30);
        const auto text = store.pageText();
        QVERIFY2(!text.isEmpty(), "The bundled search fixture must have a text layer.");
        const QString query = text.left(24);
        store.setPageNumber(29);
        store.findText(query);
        QVERIFY(store.searching());
        QTRY_VERIFY_WITH_TIMEOUT(!store.searching(), 20000);
        QCOMPARE(store.pageNumber(), 30);
        bool heartbeat = false;
        store.findText("lumen-no-such-text-9543c7b6");
        QTimer::singleShot(0, &store, [&] {
            heartbeat = true;
            store.cancelSearch();
        });
        QTRY_VERIFY_WITH_TIMEOUT(!store.searching(), 20000);
        QVERIFY(heartbeat);
        QCOMPARE(store.pageNumber(), 30);
    }

    void migrationPreservesPersonalBooksAndNotes()
    {
        QTemporaryDir directory;
        qputenv("LUMEN_DATA_DIR", directory.path().toUtf8());
        const QString connection = "legacy-fixture";
        {
            auto old = QSqlDatabase::addDatabase("QSQLITE", connection);
            old.setDatabaseName(directory.filePath("library.sqlite"));
            QVERIFY(old.open());
            QSqlQuery q(old);
            QVERIFY(q.exec("CREATE TABLE books(id TEXT PRIMARY KEY,title TEXT,path TEXT,pages INTEGER,page "
                           "INTEGER DEFAULT 0,source TEXT,rights TEXT,last_read TEXT)"));
            QVERIFY(q.exec("CREATE TABLE book_notes(uid INTEGER PRIMARY KEY,id TEXT,page INTEGER,note "
                           "TEXT,created TEXT)"));
            QVERIFY(q.exec("INSERT INTO books VALUES('personal-id','My own prayer "
                           "book','missing.pdf',10,4,'Personal source','Personal copy',NULL)"));
            QVERIFY(q.exec("INSERT INTO book_notes VALUES(1,'personal-id',4,'Keep this note','2026-11-14')"));
        }
        QSqlDatabase::removeDatabase(connection);
        LibraryStore migrated;
        QCOMPARE(migrated.books().size(), 9);
        const auto notes = migrated.allNotes();
        QCOMPARE(notes.size(), 1);
        QCOMPARE(notes.first().toMap()["note"].toString(), QString("Keep this note"));
        QCOMPARE(notes.first().toMap()["page"].toInt(), 4);
        bool preserved = false;
        for (const auto &value : migrated.books())
        {
            const auto book = value.toMap();
            if (book["id"] == "personal-id")
            {
                preserved = true;
                QCOMPARE(book["tradition"].toString(), QString("personal"));
                QCOMPARE(book["page"].toInt(), 4);
            }
        }
        QVERIFY(preserved);
    }

    void importReadAndResume()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        qputenv("LUMEN_DATA_DIR", dir.path().toUtf8());
        QString id;
        {
            LibraryStore store;
            QVERIFY2(store.error().isEmpty(), qPrintable(store.error()));
            QCOMPARE(store.books().size(), 8);
            id = store.books().first().toMap()["id"].toString();
            QVERIFY(store.openBook(id));
            QVERIFY(store.pageCount() > 600);
            auto image = store.render(id, 30, 640);
            QVERIFY(!image.isNull());
            QCOMPARE(image.width(), 640);
            QVERIFY(image.height() > 640);
            store.setPageNumber(30);
            QCOMPARE(store.pageNumber(), 30);
            store.savePageNote(QString::fromUtf8("Đọc lại lời kinh này"));
            QCOMPARE(store.pageNotes().size(), 1);
            QCOMPARE(store.allNotes().size(), 1);
            auto quote = store.dailyQuote();
            QVERIFY(!quote["source"].toString().isEmpty());
            store.anotherQuote();
            QVERIFY(quote["text"] != store.dailyQuote()["text"]);
            QString source = QCoreApplication::applicationDirPath() + "/books/manual-of-prayers-1888.pdf";
            QVERIFY(store.importPdf(source));
            QCOMPARE(store.books().size(), 8);
            QFile bad(dir.filePath("bad.pdf"));
            QVERIFY(bad.open(QIODevice::WriteOnly));
            bad.write("not a pdf");
            bad.close();
            QVERIFY(!store.importPdf(bad.fileName()));
            QCOMPARE(store.books().size(), 8);
            store.setPageNumber(-5);
            QCOMPARE(store.pageNumber(), 0);
            store.setPageNumber(30);
        }
        {
            LibraryStore reopened;
            QVERIFY(reopened.openBook(id));
            QCOMPARE(reopened.pageNumber(), 30);
            QCOMPARE(reopened.pageNotes().first().toMap()["note"].toString(),
                     QString::fromUtf8("Đọc lại lời kinh này"));
        }
    }
};
QTEST_GUILESS_MAIN(LibraryTest)
#include "library_test.moc"
