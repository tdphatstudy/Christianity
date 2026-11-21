#pragma once
#include <QAudioOutput>
#include <QMediaPlayer>
#include <QObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QTimer>
#include <QVariantList>

// Independent CLI adapter: Lumen does not link Piper/espeak libraries.
class PiperEngine : public QObject
{
    Q_OBJECT
  public:
    explicit PiperEngine(QObject *parent = nullptr, bool enabled = true);
    ~PiperEngine() override;
    QVariantList voices() const
    {
        return profiles;
    }
    bool preparing() const
    {
        return pending;
    }
    bool paused() const
    {
        return pauseRequested || (player && player->playbackState() == QMediaPlayer::PausedState);
    }
    void generate(const QString &text, int profile, double rate, double volume, bool play = true);
    void stop();
    void pauseResume();
    void setVolume(double volume);
  signals:
    void changed();
    void finished();
    void failed(const QString &message);
    void generated(const QString &path);

  private:
    void consumeOutput();
    void discardWorker();
    void ensurePlayer();
    QString root, key;
    QVariantList profiles;
    QTemporaryDir cache;
    QProcess *worker = nullptr;
    QMediaPlayer *player = nullptr;
    QAudioOutput *audio = nullptr;
    double level = .8;
    QByteArray output, request;
    QTimer timeout;
    bool pending = false, pauseRequested = false, playback = true;
};
