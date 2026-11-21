#include "SpeechController.h"
#include "SpeechText.h"
#include <QAudioBuffer>
#include <QCoreApplication>
#include <QDataStream>
#include <QFile>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QtTest>
#include <limits>

class SpeechTest : public QObject
{
    Q_OBJECT
    QTemporaryDir preferences;
  private slots:
    void cleanedNarrationPreservesVietnameseAndMeaningfulPunctuation()
    {
        const auto result =
            cleanSpeechText(QString::fromUtf8("\xEF\xBB\xBF"
                                              "Lạy Chúa, xin ban bình an.\r\n\r\n31\r\n./ | ***\r\nĐức "
                                              "Chúa\u200b Trời [12] thương ta. 3.14 và A/B.\ufffd"));
        QVERIFY(result.contains(QString::fromUtf8("Đức Chúa Trời")));
        QVERIFY(result.contains("3.14"));
        QVERIFY(result.contains("A/B"));
        QVERIFY(!result.contains("[12]"));
        QVERIFY(!result.contains("./"));
        QVERIFY(!result.contains(QChar(0xfffd)));
        QVERIFY(!result.contains("31"));
    }
    void neuralVietnameseProducesWave()
    {
        PiperEngine neural;
        QVERIFY(neural.voices().size() >= 4);
        QSignalSpy generated(&neural, &PiperEngine::generated);
        QSignalSpy failed(&neural, &PiperEngine::failed);
        neural.generate(QString::fromUtf8("Lạy Chúa, xin ban bình an cho gia đình chúng con."), 0, 0, 0,
                        false);
        QTRY_VERIFY_WITH_TIMEOUT(generated.count() > 0 || failed.count() > 0, 90000);
        QVERIFY2(failed.isEmpty(),
                 qPrintable(failed.isEmpty() ? QString() : failed.first().first().toString()));
        QFile wave(generated.first().first().toString());
        QVERIFY(wave.open(QIODevice::ReadOnly));
        QVERIFY(wave.size() > 1024);
        QCOMPARE(wave.read(4), QByteArray("RIFF"));
        const auto artifact = QCoreApplication::applicationDirPath() + "/neural-vietnamese-preview.wav";
        QFile::remove(artifact);
        QVERIFY(QFile::copy(wave.fileName(), artifact));
    }
    void initTestCase()
    {
        QVERIFY(preferences.isValid());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, preferences.path());
    }
    void neuralPreferenceAndMutedPlayback()
    {
        int selected = -1;
        {
            SpeechController speech;
            speech.prepareLanguage("vi");
            speech.setVolume(0);
            const auto profiles = speech.voices();
            for (int i = 0; i < profiles.size(); ++i)
                if (profiles[i].toMap()["id"] == "vivos:2")
                    selected = i;
            QVERIFY(selected >= 0);
            speech.setVoiceIndex(selected);
        }
        SpeechController reopened;
        reopened.prepareLanguage("vi");
        QCOMPARE(reopened.voiceIndex(), selected);
        QCOMPARE(reopened.engineName(), QString("piper"));
        QVERIFY(reopened.languageMatched());
        reopened.setVolume(0);
        QSignalSpy completed(&reopened, &SpeechController::finished);
        QVERIFY(reopened.read(QString::fromUtf8("Bình an. Xin cảm ơn.")));
        QTRY_VERIFY_WITH_TIMEOUT(completed.count() > 0 || !reopened.error().isEmpty(), 30000);
        QVERIFY2(reopened.error().isEmpty(), qPrintable(reopened.error()));
        QVERIFY(!reopened.active());
    }
    void unavailableEngineDoesNotBreakReading()
    {
        QTest::ignoreMessage(QtCriticalMsg,
                             "Text-to-speech plug-in \"lumen-no-such-engine\" is not supported.");
        SpeechController unavailable(nullptr, "lumen-no-such-engine");
        QVERIFY(!unavailable.available());
        unavailable.setRate(.1);
        unavailable.setVolume(.3);
        unavailable.prepareLanguage("vi");
        QVERIFY(!unavailable.read("A passage"));
        QVERIFY(!unavailable.error().isEmpty());
        unavailable.stop();
        QVERIFY(!unavailable.active());
    }
    void segmentationPreservesUnicodeAndOffsets()
    {
        QCOMPARE(SpeechController::textForEngine("<audio src='file.wav'/> & peace", "sapi"),
                 QString("&lt;audio src='file.wav'/&gt; &amp; peace"));
        QCOMPARE(SpeechController::textForEngine("5 < 10 & peace", "mock"), QString("5 < 10 & peace"));
        const QString text =
            QString::fromUtf8("  Bình an cho gia đình.\nHãy đọc và suy ngẫm!  ") +
            QString::fromUtf8("Đức Chúa Trời 👨‍👩‍👧‍👦 á ").repeated(140);
        const auto segments = SpeechController::segmentText(text);
        QVERIFY(segments.size() > 2);
        QString combined;
        for (const auto &segment : segments)
        {
            QVERIFY(segment.text.size() <= 700);
            QCOMPARE(text.mid(segment.offset, segment.text.size()), segment.text);
            QVERIFY(!segment.text.front().isLowSurrogate());
            QVERIFY(!segment.text.back().isHighSurrogate());
            combined += segment.text;
        }
        auto expected = text;
        const QRegularExpression whitespace("\\s+");
        expected.remove(whitespace);
        combined.remove(whitespace);
        QCOMPARE(combined, expected);
        QVERIFY(SpeechController::segmentText(" \n\t").isEmpty());
    }
    void queuePauseCancelAndPreferences()
    {
        QTemporaryDir directory;
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());
        {
            SpeechController speech(nullptr, "mock");
            QVERIFY2(speech.available(), qPrintable(speech.error()));
            QVERIFY(!speech.voices().isEmpty());
            speech.prepareLanguage("en");
            QVERIFY(speech.canRead());
            speech.setVolume(0);
            speech.setRate(.2);
            speech.setRate(std::numeric_limits<double>::quiet_NaN());
            QCOMPARE(speech.rate(), .2);
            speech.setSleepMinutes(5);
            speech.setSleepMinutes(7);
            QCOMPARE(speech.sleepMinutes(), 5);
            QSignalSpy finished(&speech, &SpeechController::finished);
            QVERIFY(speech.read(QString("Peace and hope for the whole family. ").repeated(60)));
            QTRY_VERIFY(speech.active());
            QVERIFY(speech.segmentCount() > 1);
            if (speech.canPause())
            {
                speech.pauseResume();
                QTRY_VERIFY(speech.paused());
                speech.pauseResume();
                QTRY_VERIFY(!speech.paused());
            }
            speech.next();
            QVERIFY(speech.segmentIndex() > 0);
            speech.stop();
            speech.next();
            QTest::qWait(150);
            QVERIFY(!speech.active());
            QCOMPARE(finished.count(), 0);
            QVERIFY(!speech.read("   "));
            QVERIFY(!speech.error().isEmpty());
            speech.prepareLanguage("vi");
            if (!speech.languageMatched())
            {
                QVERIFY(!speech.canRead());
                speech.setVoiceIndex(0);
                QVERIFY(speech.canRead());
            }
        }
        SpeechController reopened(nullptr, "mock");
        QCOMPARE(reopened.volume(), 0.);
        QCOMPARE(reopened.rate(), .2);
    }
    void nativeEngineProducesAudioWithoutPlayingIt()
    {
#ifdef Q_OS_WIN
        QTextToSpeech native("sapi");
        QCOMPARE(native.engine(), QString("sapi"));
        QVERIFY2(native.state() != QTextToSpeech::Error, qPrintable(native.errorString()));
        QVERIFY(!native.findVoices().isEmpty());
        qInfo() << "Native voices:" << native.findVoices().size() << native.voice().name() << native.locale();
        native.setVolume(1);
        if (!native.engineCapabilities().testFlag(QTextToSpeech::Capability::Synthesize))
            QSKIP("Installed native engine does not expose PCM synthesis; no audible test is played.");
        QByteArray pcm;
        QAudioFormat format;
        native.synthesize(SpeechController::textForEngine("Peace & hope. Welcome to Lumen.", native.engine()),
                          this, [&](const QAudioBuffer &buffer) {
                              format = buffer.format();
                              pcm.append(buffer.constData<char>(), buffer.byteCount());
                          });
        QTRY_VERIFY_WITH_TIMEOUT(!pcm.isEmpty(), 15000);
        QTRY_COMPARE_WITH_TIMEOUT(native.state(), QTextToSpeech::Ready, 15000);
        QVERIFY(format.isValid());
        QVERIFY(std::any_of(pcm.cbegin(), pcm.cend(), [](char value) { return value != 0; }));
        QFile output(QCoreApplication::applicationDirPath() + "/native-read-aloud.wav");
        QVERIFY(output.open(QIODevice::WriteOnly));
        QDataStream stream(&output);
        stream.setByteOrder(QDataStream::LittleEndian);
        const int bits = format.bytesPerSample() * 8;
        output.write("RIFF", 4);
        stream << quint32(36 + pcm.size());
        output.write("WAVEfmt ", 8);
        stream << quint32(16) << quint16(format.sampleFormat() == QAudioFormat::Float ? 3 : 1)
               << quint16(format.channelCount()) << quint32(format.sampleRate())
               << quint32(format.sampleRate() * format.bytesPerFrame()) << quint16(format.bytesPerFrame())
               << quint16(bits);
        output.write("data", 4);
        stream << quint32(pcm.size());
        output.write(pcm);
#else
        QSKIP("Native Windows speech integration is tested on Windows.");
#endif
    }
};
QTEST_MAIN(SpeechTest)
#include "speech_test.moc"
