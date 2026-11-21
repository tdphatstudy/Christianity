#include "AppStore.h"
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

class StoreTest : public QObject
{
    Q_OBJECT
  private slots:
    void preferencesSurviveRestart()
    {
        QTemporaryDir directory;
        qputenv("LUMEN_DATA_DIR", directory.path().toUtf8());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());
        {
            AppStore store;
            store.setJourney("family");
            store.setLargeText(true);
            store.setLanguage("vi");
            QCOMPARE(store.readerFit(), QString("page"));
            store.setReaderFit("width");
            store.setReaderFit("invalid");
        }
        {
            AppStore reopened;
            QCOMPARE(reopened.journey(), QString("family"));
            QVERIFY(reopened.largeText());
            QCOMPARE(reopened.language(), QString("vi"));
            QCOMPARE(reopened.readerFit(), QString("width"));
            reopened.setJourney("unsupported");
            QCOMPARE(reopened.journey(), QString("daily"));
        }
    }

    void readingAndPersistence()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        qputenv("LUMEN_DATA_DIR", dir.path().toUtf8());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
        AppStore store;
        store.setContentLanguage("vi");
        QVERIFY2(store.error().isEmpty(), qPrintable(store.error()));
        QCOMPARE(store.items("").size(), 9);
        QVERIFY(store.openItem("morning"));
        QCOMPARE(store.currentLanguage(), QString("vi"));
        QVERIFY(store.currentBody().contains(QString::fromUtf8("Lạy Chúa")));
        store.saveProgress(12);
        QVERIFY(store.openItem("evening"));
        QVERIFY(store.openItem("morning"));
        QCOMPARE(store.progress(), 12);
        store.toggleBookmark();
        QVERIFY(store.bookmarked());
        QCOMPARE(store.savedItems().size(), 1);
        const QString selected = store.currentBody().left(8);
        store.addHighlight(0, 8, selected, QString::fromUtf8("Ghi chú"));
        QCOMPARE(store.highlights().size(), 1);
        const QString backup = dir.filePath("backup.json");
        QVERIFY(store.exportBackup(backup));
        QFile file(backup);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(file.readAll().contains("highlights"));
        QVERIFY(!store.installContentPack(backup));
        QVERIFY(!store.playLocal(dir.filePath("missing.mp3")));
        store.setLanguage("unsupported");
        QCOMPARE(store.language(), QString("en"));
    }
};
QTEST_GUILESS_MAIN(StoreTest)
#include "store_test.moc"
