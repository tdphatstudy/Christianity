#pragma once
#include "PiperEngine.h"
#include <QObject>
#include <QSettings>
#include <QTextToSpeech>
#include <QTimer>
#include <QVariantList>

struct SpeechSegment
{
    QString text;
    int offset = 0;
};

class SpeechController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList voices READ voices CONSTANT)
    Q_PROPERTY(int voiceIndex READ voiceIndex WRITE setVoiceIndex NOTIFY changed)
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(bool canRead READ canRead NOTIFY changed)
    Q_PROPERTY(bool languageMatched READ languageMatched NOTIFY changed)
    Q_PROPERTY(bool active READ active NOTIFY changed)
    Q_PROPERTY(bool paused READ paused NOTIFY changed)
    Q_PROPERTY(bool canPause READ canPause NOTIFY changed)
    Q_PROPERTY(double rate READ rate WRITE setRate NOTIFY changed)
    Q_PROPERTY(double volume READ volume WRITE setVolume NOTIFY changed)
    Q_PROPERTY(QString currentText READ currentText NOTIFY changed)
    Q_PROPERTY(int segmentIndex READ segmentIndex NOTIFY changed)
    Q_PROPERTY(int segmentCount READ segmentCount NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QString engineName READ engineName NOTIFY changed)
    Q_PROPERTY(int sleepMinutes READ sleepMinutes WRITE setSleepMinutes NOTIFY changed)
    Q_PROPERTY(bool preparing READ preparing NOTIFY changed)
  public:
    explicit SpeechController(QObject *parent = nullptr, const QString &engine = {});
    ~SpeechController() override;
    static QList<SpeechSegment> segmentText(const QString &text);
    static QString textForEngine(const QString &text, const QString &engine);
    Q_INVOKABLE QString cleanText(const QString &text) const;
    QVariantList voices() const;
    int voiceIndex() const
    {
        return selected;
    }
    void setVoiceIndex(int value);
    bool available() const;
    bool canRead() const
    {
        return available() && (languageMatched() || manualVoice);
    }
    bool languageMatched() const;
    bool active() const
    {
        return running;
    }
    bool paused() const
    {
        return usingNeural() ? neural.paused() : engine.state() == QTextToSpeech::Paused;
    }
    bool preparing() const
    {
        return usingNeural() && neural.preparing();
    }
    bool canPause() const;
    double rate() const
    {
        return configuredRate;
    }
    void setRate(double value);
    double volume() const
    {
        return configuredVolume;
    }
    void setVolume(double value);
    QString currentText() const;
    int segmentIndex() const
    {
        return cursor;
    }
    int segmentCount() const
    {
        return segments.size();
    }
    QString error() const
    {
        return message;
    }
    QString engineName() const
    {
        return usingNeural() ? QString("piper") : engine.engine();
    }
    int sleepMinutes() const
    {
        return sleepSetting;
    }
    void setSleepMinutes(int value);
    Q_INVOKABLE void prepareLanguage(const QString &language);
    Q_INVOKABLE bool read(const QString &text);
    Q_INVOKABLE void pauseResume();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void next();
  signals:
    void changed();
    void finished();

  private:
    void speakSegment();
    void seek(int index);
    void advance();
    bool usingNeural() const
    {
        return selected >= installed.size() && selected - installed.size() < neural.voices().size();
    }
    QTextToSpeech engine;
    PiperEngine neural;
    QList<QVoice> installed;
    QList<SpeechSegment> segments;
    QSettings settings;
    QTimer sleepTimer;
    QLocale wanted{QLocale::English};
    int selected = -1, cursor = 0, generation = 0, sleepSetting = 0;
    bool running = false, seenSpeaking = false, manualVoice = false;
    double configuredRate = 0, configuredVolume = .8;
    QString message;
};
