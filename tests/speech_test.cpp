#include "SpeechController.h"
#include "SpeechText.h"
#include <QAudioBuffer>
#include <QCoreApplication>
#include <QDataStream>
#include <QElapsedTimer>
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
    void curatedMaleFemaleProfilesGenerateDifferentAudio()
    {
        PiperEngine neural;
        QList<int> choices;
        for (int i = 0; i < neural.voices().size(); ++i)
            if (neural.voices()[i].toMap().value("curated").toBool())
                choices.append(i);
        QCOMPARE(choices.size(), 5); // Two Supertonic presets and three Korva voices.
        QByteArray previous;
        for (int index : choices)
        {
            QSignalSpy generated(&neural, &PiperEngine::generated);
            QSignalSpy failed(&neural, &PiperEngine::failed);
            neural.generate(QString::fromUtf8("Bình an cho gia đình chúng con."), index, -.25, 0, false, "vi");
            QTRY_VERIFY_WITH_TIMEOUT(!generated.isEmpty() || !failed.isEmpty(), 90000);
            QVERIFY2(failed.isEmpty(),
                     qPrintable(failed.isEmpty() ? QString() : failed.first().first().toString()));
            QFile wave(generated.first().first().toString());
            QVERIFY(wave.open(QIODevice::ReadOnly));
            const auto bytes = wave.readAll();
            QCOMPARE(bytes.left(4), QByteArray("RIFF"));
            QVERIFY(bytes.size() > 44100);
            const auto destination = QCoreApplication::applicationDirPath() + "/curated-" +
                                     neural.voices()[index].toMap()["id"].toString().replace(':', '-') +
                                     ".wav";
            QFile::remove(destination);
            QVERIFY(QFile::copy(wave.fileName(), destination));
            if (!previous.isEmpty())
                QVERIFY(previous != bytes);
            previous = bytes;
        }
    }
    void legacyChoiceUpgradesOnceAndThenKeepsAnExplicitChoice()
    {
        QSettings settings;
        settings.remove("speech/curatedVoice/vi-tier2");
        settings.setValue("speech/curatedVoice/vi", true);
        settings.setValue("speech/voice/vi", "supertonic:M1");
        settings.sync();
        int female = -1;
        {
            SpeechController speech;
            speech.prepareLanguage("vi");
            QCOMPARE(speech.engineName(), QString("korva"));
            QCOMPARE(speech.voices()[speech.voiceIndex()].toMap()["id"].toString(), QString("korva:huu_dat"));
            QCOMPARE(speech.voiceChoices().size(), 3);
            for (int i = 0; i < speech.voices().size(); ++i)
                if (speech.voices()[i].toMap()["id"] == "korva:phuong_linh")
                    female = i;
            QVERIFY(female >= 0);
            speech.setVoiceIndex(female);
        }
        SpeechController reopened;
        reopened.prepareLanguage("vi");
        QCOMPARE(reopened.voiceIndex(), female);
        QVERIFY(reopened.languageMatched());
        reopened.prepareLanguage("fr");
        QVERIFY(reopened.languageMatched());
        QCOMPARE(reopened.engineName(), QString("supertonic3"));
        QCOMPARE(reopened.voiceChoices().size(), 2);
    }
    void curatedReadingCanPauseCompleteAndCancel()
    {
        SpeechController speech;
        speech.prepareLanguage("vi");
        const auto voices = speech.voices();
        int male = -1;
        for (int i = 0; i < voices.size(); ++i)
            if (voices[i].toMap()["id"] == "korva:huu_dat")
                male = i;
        QVERIFY(male >= 0);
        speech.setVoiceIndex(male);
        speech.setVolume(0);
        QSignalSpy completed(&speech, &SpeechController::finished);
        QVERIFY(speech.read(QString::fromUtf8("Bình an.\n\nXin cảm ơn.")));
        QCOMPARE(speech.segmentCount(), 2);
        speech.pauseResume();
        QTRY_VERIFY(speech.paused());
        speech.pauseResume();
        QTRY_VERIFY(!speech.paused());
        QTRY_VERIFY_WITH_TIMEOUT(!completed.isEmpty() || !speech.error().isEmpty(), 90000);
        QVERIFY2(speech.error().isEmpty(), qPrintable(speech.error()));
        QCOMPARE(completed.size(), 1);
        QVERIFY(!speech.active());
        QVERIFY(speech.preview(QString::fromUtf8("Xin ban bình an cho mọi người.")));
        QVERIFY(speech.preparing());
        speech.stop();
        QTest::qWait(200);
        QVERIFY(!speech.active());
        QVERIFY(!speech.preparing());
        QVERIFY(!speech.previewing());
        QCOMPARE(completed.size(), 1);
    }
    void lookAheadPassageIsReusedAndARepeatedPrayerPlaysFromCache()
    {
        PiperEngine neural;
        int voice = -1;
        for (int i = 0; i < neural.voices().size(); ++i)
            if (neural.voices()[i].toMap()["id"] == "korva:huu_dat")
                voice = i;
        QVERIFY(voice >= 0);
        QSignalSpy generated(&neural, &PiperEngine::generated);
        QSignalSpy failed(&neural, &PiperEngine::failed);
        const auto first = QString::fromUtf8("Sáng danh Đức Chúa Cha.");
        const auto second = QString::fromUtf8("Xin ban bình an.");
        neural.generate(first, voice, 0, 0, false, "vi");
        neural.prefetch(second, voice, 0, "vi");
        QTRY_VERIFY_WITH_TIMEOUT(!generated.isEmpty() || !failed.isEmpty(), 90000);
        neural.generate(second, voice, 0, 0, false, "vi");
        QTRY_VERIFY_WITH_TIMEOUT(generated.size() >= 2 || !failed.isEmpty(), 90000);
        QElapsedTimer repeat;
        repeat.start();
        neural.generate(first, voice, 0, 0, false, "vi");
        QVERIFY(neural.preparing());
        QTRY_COMPARE_WITH_TIMEOUT(generated.size(), 3, 1000);
        QVERIFY(failed.isEmpty());
        QCOMPARE(generated[2].first().toString(), generated[0].first().toString());
        QVERIFY(repeat.elapsed() < 1000);
    }
    void printedVerseNumbersAreNotSpoken()
    {
        const auto result = cleanSpeechText(QString::fromUtf8(
            "16Vì Đức Chúa Trời yêu thương thế gian. 17Người sai Con mình. Giăng 3:16 và 144 người."));
        QVERIFY(result.startsWith(QString::fromUtf8("Vì Đức Chúa Trời")));
        QVERIFY(!result.contains("17"));
        QVERIFY(result.contains("3:16"));
        QVERIFY(result.contains("144"));
    }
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
        QVERIFY(reopened.read(QString::fromUtf8("Bình an.\n\nXin cảm ơn.")));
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
    void sentencesShareProsodyWithinEachParagraph()
    {
        const auto text = QString::fromUtf8("Bình an cho gia đình. Xin ban lòng kiên nhẫn!\n\nHãy ở lại "
                                            "trong thinh lặng. Chúng con cảm tạ Chúa.");
        const auto chunks = SpeechController::segmentText(text);
        QCOMPARE(chunks.size(), 2);
        QCOMPARE(chunks[0].text, text.section("\n\n", 0, 0));
        QCOMPARE(chunks[1].text, text.section("\n\n", 1, 1));
        QCOMPARE(text.mid(chunks[1].offset), chunks[1].text);
    }
    void previewIsCancellableAndDoesNotFinishTheDocument()
    {
        SpeechController speech(nullptr, "mock");
        speech.prepareLanguage("en");
        speech.setVolume(0);
        QSignalSpy documentFinished(&speech, &SpeechController::finished);
        QVERIFY(speech.preview("Peace."));
        QVERIFY(speech.previewing());
        QTRY_VERIFY_WITH_TIMEOUT(!speech.active(), 15000);
        QVERIFY(!speech.previewing());
        QCOMPARE(documentFinished.count(), 0);
        QVERIFY(speech.preview(QString("Peace and kindness. ").repeated(100)));
        QVERIFY(speech.currentText().size() <= 240);
        speech.stop();
        QVERIFY(!speech.active());
        QVERIFY(!speech.previewing());
        QVERIFY(speech.read("Peace."));
        QTRY_COMPARE_WITH_TIMEOUT(documentFinished.count(), 1, 15000);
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
