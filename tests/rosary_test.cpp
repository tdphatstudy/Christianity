#include "BackupArchive.h"
#include "BackupArchive_p.h"
#include "RosaryController.h"
#include <QJsonObject>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

class RosaryTest : public QObject
{
    Q_OBJECT
    QTemporaryDir preferences;
  private slots:
    void initTestCase()
    {
        QVERIFY(preferences.isValid());
        QCoreApplication::setOrganizationName("LumenRosaryTests");
        QCoreApplication::setApplicationName("RosaryTests");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, preferences.path());
    }
    void init()
    {
        QSettings settings;
        settings.clear();
        settings.sync();
    }
    void recommendationsAreFlexibleAndMatchWeekdays()
    {
        const QStringList expected{"joyful",    "sorrowful", "glorious", "luminous",
                                   "sorrowful", "joyful",    "glorious"};
        const QDate monday(2026, 11, 16);
        for (int day = 0; day < 7; ++day)
            QCOMPARE(RosaryController::suggestedSet(monday.addDays(day)), expected[day]);
        RosaryController guide;
        QVERIFY(guide.error().isEmpty());
        QCOMPARE(guide.sets("vi").size(), 4);
        for (const auto &id : RosaryController::setIds())
        {
            QVERIFY(guide.selectSet(id));
            QCOMPARE(guide.mysteries("vi").size(), 5);
            for (const auto &entry : guide.mysteries("en"))
            {
                const auto item = entry.toMap();
                QVERIFY(!item["title"].toString().isEmpty());
                QVERIFY(!item["reference"].toString().isEmpty());
                QVERIFY(!item["reflection"].toString().isEmpty());
            }
        }
        const auto selected = guide.selectedSet();
        QVERIFY(!guide.selectSet("../../invalid"));
        QCOMPARE(guide.selectedSet(), selected);
    }
    void fiveDecadesHaveFiftyHailMarysAndNoOffByOne()
    {
        RosaryController guide;
        QVERIFY(guide.selectSet("joyful"));
        QVERIFY(!guide.previous());
        QCOMPARE(guide.current("en")["prayerId"].toString(), QString("cross"));
        int hails = 0, fathers = 0, glories = 0, meditations = 0;
        for (int position = 0; position < RosaryController::StepCount; ++position)
        {
            QCOMPARE(guide.position(), position);
            const auto current = guide.current("vi");
            const auto prayer = current["prayerId"].toString();
            QVERIFY(!current["title"].toString().isEmpty());
            if (position >= 7 && position < 72)
            {
                QCOMPARE(current["decade"].toInt(), (position - 7) / 13);
                if (prayer == "hail")
                {
                    ++hails;
                    QCOMPARE(current["bead"].toInt(), (hails - 1) % 10 + 1);
                }
                fathers += prayer == "father";
                glories += prayer == "glory";
                meditations += prayer == "meditation";
            }
            if (prayer != "meditation")
            {
                QVERIFY(current["body"].toString().endsWith("Amen.") || prayer == "queen");
                QVERIFY(current["pdfPage"].toInt() >= 45);
            }
            QVERIFY(guide.advance());
        }
        QCOMPARE(hails, 50);
        QCOMPARE(fathers, 5);
        QCOMPARE(glories, 5);
        QCOMPARE(meditations, 5);
        QVERIFY(guide.complete());
        QVERIFY(!guide.advance());
        QVERIFY(guide.previous());
        QCOMPARE(guide.current("en")["prayerId"].toString(), QString("cross"));
    }
    void vietnameseWordingAndReadAlongTextFollowEachStep()
    {
        RosaryController guide;
        QVERIFY(guide.selectSet("joyful"));
        QCOMPARE(guide.current("vi")["textLanguage"].toString(), QString("vi"));
        QVERIFY(guide.current("vi")["body"].toString().startsWith(QString::fromUtf8("Nhân danh Cha")));
        QCOMPARE(guide.current("fr")["textLanguage"].toString(), QString("en"));
        QCOMPARE(guide.upcoming("vi")["prayerId"].toString(), QString("creed"));
        QCOMPARE(guide.position(), 0);
        QVERIFY(guide.goToDecade(1));
        const auto meditation = guide.current("vi")["spoken"].toString();
        QVERIFY(meditation.startsWith(QString::fromUtf8("Mầu nhiệm thứ hai: ")));
        int additions = 0;
        QVERIFY(guide.restart());
        while (!guide.complete())
        {
            for (const auto &language : {QString("vi"), QString("en")})
                QVERIFY(!guide.current(language)["spoken"].toString().isEmpty());
            const auto step = guide.current("vi");
            if (!step["optional"].toString().isEmpty())
            {
                ++additions;
                QCOMPARE(step["prayerId"].toString(), QString("glory"));
                QVERIFY(step["spoken"].toString().endsWith(step["optional"].toString()));
            }
            QVERIFY(guide.current("en")["optional"].toString().isEmpty());
            QVERIFY(guide.advance());
        }
        QCOMPARE(additions, 5);
        QVERIFY(guide.upcoming("vi").isEmpty());
        QVERIFY(guide.goToDecade(0));
        QVERIFY(guide.previous()); // Opening Glory Be has no after-decade addition.
        QVERIFY(guide.current("vi")["optional"].toString().isEmpty());
    }
    void selectingTheSuggestedSetStillSavesAnExplicitPreference()
    {
        RosaryController guide;
        const auto initial = guide.selectedSet();
        QVERIFY(guide.selectSet(initial));
        QSettings saved;
        QCOMPARE(saved.value("rosary/set-v1").toString(), initial);
        RosaryController reopened;
        QCOMPARE(reopened.selectedSet(), initial);
    }
    void eachSetKeepsItsPlaceAcrossRestart()
    {
        {
            RosaryController guide;
            QVERIFY(guide.selectSet("luminous"));
            QVERIFY(guide.goToDecade(3));
            QVERIFY(guide.advance());
            QCOMPARE(guide.position(), 47);
            QVERIFY(guide.selectSet("sorrowful"));
            QVERIFY(guide.advance());
            QVERIFY(guide.selectSet("luminous"));
            QCOMPARE(guide.position(), 47);
        }
        RosaryController reopened;
        QCOMPARE(reopened.selectedSet(), QString("luminous"));
        QCOMPARE(reopened.position(), 47);
        QVERIFY(reopened.restart());
        QCOMPARE(reopened.position(), 0);
        QVERIFY(reopened.selectSet("sorrowful"));
        QCOMPARE(reopened.position(), 1);
        QVERIFY(!reopened.goToDecade(-1));
        QVERIFY(!reopened.goToDecade(5));
        QCOMPARE(reopened.position(), 1);
    }
    void damagedPreferencesNeverIndexOutsideSequence()
    {
        for (const QVariant &value : {QVariant(-1), QVariant(75), QVariant(3.5), QVariant("noise")})
        {
            QSettings settings;
            settings.setValue("rosary/set-v1", "joyful");
            settings.setValue("rosary/step-v1/joyful", value);
            settings.sync();
            RosaryController guide;
            QCOMPARE(guide.position(), 0);
            QVERIFY(!guide.current("en")["body"].toString().isEmpty());
        }
    }
    void backupPreservesOnlyVersionedValidProgress()
    {
        QSettings settings;
        settings.setValue("rosary/set-v1", "joyful");
        settings.setValue("rosary/step-v1/joyful", 74);
        settings.setValue("rosary/step-v1/glorious", 37);
        settings.setValue("rosary/unknown", "not-imported");
        const auto saved = BackupArchive::settingsSnapshot(settings);
        QVERIFY(!saved.contains("rosary/unknown"));
        settings.clear();
        QVERIFY(BackupArchive::writeSettings(settings, saved));
        RosaryController guide;
        QVERIFY(guide.complete());
        QVERIFY(guide.selectSet("glorious"));
        QCOMPARE(guide.position(), 37);
        for (const QJsonValue &value :
             {QJsonValue(-1), QJsonValue(75), QJsonValue(3.5), QJsonValue("1"), QJsonValue(true)})
        {
            auto invalid = saved;
            invalid["rosary/step-v1/joyful"] = value;
            QVERIFY(!BackupArchive::writeSettings(settings, invalid));
        }
        auto invalidSet = saved;
        invalidSet["rosary/set-v1"] = "invalid";
        QVERIFY(!BackupArchive::writeSettings(settings, invalidSet));
    }
};
QTEST_GUILESS_MAIN(RosaryTest)
#include "rosary_test.moc"
