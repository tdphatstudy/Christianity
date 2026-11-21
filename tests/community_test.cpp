#include "FaithContent.h"
#include "WorshipStore.h"
#include <QCryptographicHash>
#include <QFile>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

class CommunityTest : public QObject
{
    Q_OBJECT
  private slots:
    void museumArtworkIsCompleteAndMatchesReviewedBytes()
    {
        QFile manifest(":/content/saint-artwork.json");
        QVERIFY(manifest.open(QIODevice::ReadOnly));
        const auto items = QJsonDocument::fromJson(manifest.readAll()).array();
        QVERIFY(!items.isEmpty());
        for (const auto &value : items)
        {
            const auto item = value.toObject();
            QVERIFY(item["source"].toString().startsWith("https://www.artsbma.org/"));
            QVERIFY(item["rightsUrl"].toString().startsWith("https://"));
            QVERIFY(!item["credit"].toString().isEmpty());
            QFile file(":/" + item["file"].toString());
            QVERIFY(file.open(QIODevice::ReadOnly));
            QCOMPARE(file.size(), item["bytes"].toInteger());
            QCOMPARE(QString::fromLatin1(
                         QCryptographicHash::hash(file.readAll(), QCryptographicHash::Sha256).toHex()),
                     item["sha256"].toString());
            file.seek(0);
            QImageReader reader(&file);
            QCOMPARE(reader.size(), QSize(item["width"].toInt(), item["height"].toInt()));
            QVERIFY(!reader.read().isNull());
        }
        FaithContent content;
        for (const auto &value : content.saints("vi"))
        {
            const auto item = value.toMap();
            if (!item["image"].toString().isEmpty())
                QVERIFY(QFile::exists(item["image"].toString().replace("qrc:/", ":/")));
            if (item["id"] == "benedict-nursia")
            {
                QVERIFY(item["imageCredit"].toString().contains("1961.91"));
                QVERIFY(item["imageAlt"].toString().contains(QString::fromUtf8("Biển Đức")));
                QVERIFY(item["imageNote"].toString().contains(QString::fromUtf8("không phải")));
                QVERIFY(!item["imageRights"].toString().isEmpty());
            }
        }
    }
    void saintsHaveSourcesAndDistinctTraditions()
    {
        FaithContent content;
        QVERIFY2(content.error().isEmpty(), qPrintable(content.error()));
        QCOMPARE(content.saints("en").size(), 10);
        const auto catholic = content.saints("vi", "catholic");
        QCOMPARE(catholic.size(), 9);
        for (const auto &entry : catholic)
        {
            const auto item = entry.toMap();
            QVERIFY(item["tradition"] != "orthodox");
            QVERIFY(item["source"].toString().startsWith("https://"));
            QVERIFY(!item["imageCredit"].toString().isEmpty());
            QVERIFY(!item["story"].toString().isEmpty());
        }
        QCOMPARE(content.saints("unsupported").first().toMap()["name"].toString(),
                 QString("Francis of Assisi"));
    }

    void nextService_data()
    {
        QTest::addColumn<QString>("now");
        QTest::addColumn<int>("weekday");
        QTest::addColumn<QString>("time");
        QTest::addColumn<QString>("expected");
        QTest::newRow("later-today") << "2026-11-14T10:00:00+07:00" << 6 << "17:30"
                                     << "2026-11-14T17:30:00+07:00";
        QTest::newRow("missed-today")
            << "2026-11-14T18:00:00+07:00" << 6 << "17:30" << "2026-11-21T17:30:00+07:00";
        QTest::newRow("tomorrow") << "2026-11-14T10:00:00+07:00" << 7 << "08:00"
                                  << "2026-11-15T08:00:00+07:00";
        QTest::newRow("exact-start") << "2026-11-14T17:30:00+07:00" << 6 << "17:30"
                                     << "2026-11-14T17:30:00+07:00";
        QTest::newRow("year-boundary") << "2026-12-31T23:00:00Z" << 5 << "07:00" << "2027-01-01T07:00:00Z";
    }

    void nextService()
    {
        QFETCH(QString, now);
        QFETCH(int, weekday);
        QFETCH(QString, time);
        QFETCH(QString, expected);
        const auto result = WorshipStore::nextOccurrence(weekday, QTime::fromString(time, "HH:mm"),
                                                         QDateTime::fromString(now, Qt::ISODate));
        QCOMPARE(result, QDateTime::fromString(expected, Qt::ISODate));
    }

    void scheduleRoundTripAndValidation()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QString id;
        {
            WorshipStore store(directory.path());
            QVERIFY(!store.saveService("", 7, "08:00", "", "Parish bulletin"));
            QVERIFY(!store.saveService("My parish", 8, "08:00", "", "Parish bulletin"));
            QVERIFY(!store.saveService("My parish", 7, "25:00", "", "Parish bulletin"));
            QVERIFY(!store.saveService("My parish", 7, "08:00", "", ""));
            QVERIFY(store.saveService(QString::fromUtf8("Giáo xứ của tôi"), 7, "08:00", "Local address",
                                      "Parish bulletin"));
            QCOMPARE(store.services().size(), 1);
            id = store.services().first().toMap()["id"].toString();
            QVERIFY(!store.saveService("", 7, "08:00", "", "Parish bulletin"));
            QVERIFY(store.saveService("Updated parish", 7, "09:00", "", "Parish office", "catholic", id));
            QCOMPARE(store.services().size(), 1);
        }
        WorshipStore reopened(directory.path());
        QCOMPARE(reopened.services().first().toMap()["name"].toString(), QString("Updated parish"));
        QVERIFY(reopened.removeService(id));
        QVERIFY(reopened.services().isEmpty());
        QVERIFY(!reopened.removeService(id));
    }

    void damagedScheduleIsPreserved_data()
    {
        QTest::addColumn<QByteArray>("contents");
        QTest::newRow("broken-json") << QByteArray("broken-json");
        QTest::newRow("unsupported-version") << QByteArray(R"({"format":9,"services":[]})");
        QTest::newRow("invalid-entry") << QByteArray(R"({"format":1,"services":[null]})");
        QTest::newRow("invalid-time") << QByteArray(
            R"({"format":1,"services":[{"id":"one","name":"Parish","source":"Office","weekday":7,"time":"25:00","tradition":"catholic"}]})");
    }

    void damagedScheduleIsPreserved()
    {
        QFETCH(QByteArray, contents);
        QTemporaryDir directory;
        QFile file(directory.filePath("worship.json"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
        file.close();
        WorshipStore store(directory.path());
        QVERIFY(!store.error().isEmpty());
        QVERIFY(!store.saveService("Parish", 7, "08:00", "", "Office"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), contents);
    }
};

QTEST_GUILESS_MAIN(CommunityTest)
#include "community_test.moc"
