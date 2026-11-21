#include "LibraryStore.h"
#include <QFile>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>
#include <limits>

namespace
{
QString fixture(QTemporaryDir &directory, int rotation = 0, const QByteArray &word = "Hope",
                bool textLayer = true)
{
    const QByteArray stream = textLayer ? "BT /F1 20 Tf 72 700 Td (" + word +
                                              " and peace) Tj 0 -32 Td (Read and reflect together.) Tj ET"
                                        : QByteArray("0.8 g 72 600 200 100 re f");
    const QList<QByteArray> objects{
        "<< /Type /Catalog /Pages 2 0 R >>", "<< /Type /Pages /Kids [3 0 R] /Count 1 >>",
        "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] /Rotate " + QByteArray::number(rotation) +
            " /Resources << /Font << /F1 4 0 R >> >> /Contents 5 0 R >>",
        "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>",
        "<< /Length " + QByteArray::number(stream.size()) + " >>\nstream\n" + stream + "\nendstream"};
    QByteArray pdf = "%PDF-1.4\n";
    QList<qsizetype> offsets;
    for (int i = 0; i < objects.size(); ++i)
    {
        offsets.append(pdf.size());
        pdf += QByteArray::number(i + 1) + " 0 obj\n" + objects[i] + "\nendobj\n";
    }
    const auto xref = pdf.size();
    pdf += "xref\n0 6\n0000000000 65535 f \n";
    for (auto offset : offsets)
        pdf += QByteArray::number(offset).rightJustified(10, '0') + " 00000 n \n";
    pdf += "trailer\n<< /Size 6 /Root 1 0 R >>\nstartxref\n" + QByteArray::number(xref) + "\n%%EOF\n";
    const auto path = directory.filePath("selection-" + QString::number(rotation) + ".pdf");
    QFile output(path);
    if (!output.open(QIODevice::WriteOnly) || output.write(pdf) != pdf.size())
        return {};
    return path;
}
QString newestPersonalId(const LibraryStore &store)
{
    for (const auto &value : store.books())
        if (value.toMap()["tradition"] == "personal")
            return value.toMap()["id"].toString();
    return {};
}
QPointF center(const QVariantMap &box)
{
    return {box["x"].toDouble() + box["width"].toDouble() / 2,
            box["y"].toDouble() + box["height"].toDouble() / 2};
}
} // namespace

class AnnotationsTest : public QObject
{
    Q_OBJECT
  private slots:
    void rotatedGeometry_data()
    {
        QTest::addColumn<int>("rotation");
        for (int rotation : {0, 90, 180, 270})
            QTest::newRow(qPrintable(QString::number(rotation))) << rotation;
    }
    void rotatedGeometry()
    {
        QFETCH(int, rotation);
        QTemporaryDir directory;
        qputenv("LUMEN_DATA_DIR", directory.path().toUtf8());
        LibraryStore store;
        QVERIFY(store.importPdf(fixture(directory, rotation)));
        QVERIFY(store.openBook(newestPersonalId(store)));
        const auto first = store.selectTextOffsets(0, 1);
        const auto last = store.selectTextOffsets(3, 4);
        QVERIFY(!first.isEmpty());
        QVERIFY(!last.isEmpty());
        const auto from = center(first["rects"].toList().first().toMap());
        const auto to = center(last["rects"].toList().first().toMap());
        const auto forward = store.selectText(from.x(), from.y(), to.x(), to.y());
        const auto backward = store.selectText(to.x(), to.y(), from.x(), from.y());
        // Rotated pages can have a different extracted line order. The
        // PDFium character stream defines the selection, not drawing order.
        const auto expected = store.selectTextOffsets(0, 4)["text"].toString();
        QVERIFY(expected == "Hope" || expected == "Read");
        QCOMPARE(forward["text"].toString(), expected);
        QCOMPARE(backward, forward);
        for (const auto &value : forward["rects"].toList())
        {
            const auto box = value.toMap();
            QVERIFY(box["x"].toDouble() >= 0);
            QVERIFY(box["y"].toDouble() >= 0);
            QVERIFY(box["x"].toDouble() + box["width"].toDouble() <= 1.00001);
            QVERIFY(box["y"].toDouble() + box["height"].toDouble() <= 1.00001);
        }
        QVERIFY(store.saveHighlight(forward, "amber", "Remember this"));
        QCOMPARE(store.pageHighlights().size(), 1);
        QVERIFY(store.pageHighlights().first().toMap()["verified"].toBool());
        const auto before = store.pageHighlights().first().toMap()["rects"];
        QVERIFY(!store.render(store.currentId(), 0, 160).isNull());
        QVERIFY(!store.render(store.currentId(), 0, 1700).isNull());
        QCOMPARE(store.pageHighlights().first().toMap()["rects"], before);
        QVERIFY(store.selectText(-.1, 0, .5, .5).isEmpty());
        QVERIFY(store.selectText(std::numeric_limits<double>::quiet_NaN(), 0, .5, .5).isEmpty());
        QVERIFY(store.selectText(0, 0, 0, 0).isEmpty());
    }
    void pageWithoutTextDoesNotCreateFakeHighlights()
    {
        QTemporaryDir directory;
        qputenv("LUMEN_DATA_DIR", directory.path().toUtf8());
        LibraryStore store;
        QVERIFY(store.importPdf(fixture(directory, 0, "", false)));
        QVERIFY(store.openBook(newestPersonalId(store)));
        QVERIFY(!store.render(store.currentId(), 0, 640).isNull());
        QVERIFY(store.selectionPageText().isEmpty());
        QVERIFY(store.selectTextOffsets(0, 1).isEmpty());
        QVERIFY(store.selectText(.2, .2, .5, .5).isEmpty());
        QVERIFY(!store.saveHighlight({}, "amber", "Not attached to text"));
        QVERIFY(store.allHighlights().isEmpty());
    }
    void persistenceValidationAndEditionIsolation()
    {
        QTemporaryDir directory;
        qputenv("LUMEN_DATA_DIR", directory.path().toUtf8());
        QString id, uid;
        QVariantMap selection;
        {
            LibraryStore store;
            QVERIFY(store.importPdf(fixture(directory)));
            id = newestPersonalId(store);
            QVERIFY(store.openBook(id));
            const auto plain = store.selectionPageText();
            const int start = plain.indexOf("Read");
            QVERIFY(start > 0);
            selection = store.selectTextOffsets(start, start + 4);
            QCOMPARE(selection["text"].toString(), QString("Read"));
            QVERIFY(store.saveHighlight(selection, "sage", QString::fromUtf8("Đọc lại cùng gia đình")));
            uid = store.pageHighlights().first().toMap()["uid"].toString();
            QVERIFY(store.saveHighlight(selection, "rose", "Updated reflection"));
            QCOMPARE(store.pageHighlights().size(), 1);
            QCOMPARE(store.pageHighlights().first().toMap()["uid"].toString(), uid);
            QCOMPARE(store.pageHighlights().first().toMap()["color"].toString(), QString("rose"));
            auto forged = selection;
            forged["text"] = "Different passage";
            QVERIFY(!store.saveHighlight(forged, "amber", ""));
            QVERIFY(!store.saveHighlight(selection, "arbitrary-color", ""));
            QVERIFY(!store.saveHighlight(selection, "amber", QString(20001, 'x')));
            QVERIFY(store.selectTextOffsets(-1, 4).isEmpty());
            QVERIFY(store.selectTextOffsets(0, 1000000).isEmpty());
            QVERIFY(store.selectTextOffsets(4, 4).isEmpty());
        }
        {
            LibraryStore reopened;
            QVERIFY(reopened.openBook(id));
            QCOMPARE(reopened.pageHighlights().size(), 1);
            QCOMPARE(reopened.pageHighlights().first().toMap()["note"].toString(),
                     QString("Updated reflection"));
            QVERIFY(reopened.importPdf(fixture(directory, 90, "Faith")));
            QString other;
            for (const auto &value : reopened.books())
                if (value.toMap()["tradition"] == "personal" && value.toMap()["id"] != id)
                    other = value.toMap()["id"].toString();
            QVERIFY(reopened.openBook(other));
            QVERIFY(reopened.pageHighlights().isEmpty());
            QVERIFY(!reopened.saveHighlight(selection, "amber", "stale selection"));
            QCOMPARE(reopened.allHighlights().size(), 1);
            QVERIFY(reopened.openBook(id));
            QVERIFY(reopened.removeHighlight(uid));
            QVERIFY(reopened.pageHighlights().isEmpty());
            QVERIFY(!reopened.removeHighlight(uid));
        }
    }
    void changedFileAndChangedTextAreNotSilentlyReanchored()
    {
        QTemporaryDir directory;
        qputenv("LUMEN_DATA_DIR", directory.path().toUtf8());
        LibraryStore store;
        QVERIFY(store.importPdf(fixture(directory)));
        const auto id = newestPersonalId(store);
        QVERIFY(store.openBook(id));
        QVERIFY(store.saveHighlight(store.selectTextOffsets(0, 4), "amber", "Keep original"));
        const QString connection = "alter-anchor-fixture";
        {
            auto db = QSqlDatabase::addDatabase("QSQLITE", connection);
            db.setDatabaseName(directory.filePath("library.sqlite"));
            QVERIFY(db.open());
            QSqlQuery query(db);
            QVERIFY(query.exec("UPDATE pdf_highlights SET selected='Previous extraction differs'"));
        }
        QSqlDatabase::removeDatabase(connection);
        const auto unverified = store.pageHighlights().first().toMap();
        QVERIFY(!unverified["verified"].toBool());
        QVERIFY(unverified["rects"].toList().isEmpty());
        QCOMPARE(unverified["note"].toString(), QString("Keep original"));
        QFile payload(directory.filePath("books/" + id + ".pdf"));
        QVERIFY(payload.open(QIODevice::Append));
        payload.write("\n% External alteration\n");
        payload.close();
        QVERIFY(!store.openBook(id));
        QVERIFY(store.error().contains("changed"));
        QCOMPARE(store.allHighlights().size(), 1);
    }
};
QTEST_GUILESS_MAIN(AnnotationsTest)
#include "annotations_test.moc"
