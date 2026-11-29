#pragma once
#include <QAudioOutput>
#include <QHash>
#include <QMediaPlayer>
#include <QObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QTimer>
#include <QVariantList>

// Independent CLI adapter: Lumen does not link Piper/espeak libraries.
// One long-lived worker answers requests in order, one WAV path per line. Finished
// passages are kept for the session so look-ahead and repeated prayers play at once.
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
    void generate(const QString &text, int profile, double rate, double volume, bool play = true,
                  const QString &language = "vi");
    // Prepare the following passage while the current one is still playing.
    void prefetch(const QString &text, int profile, double rate, const QString &language = "vi");
    // Load the voice model before the first request.
    void warmUp(int profile, double rate = 0);
    void stop();
    void pauseResume();
    void setVolume(double volume);
  signals:
    void changed();
    void finished();
    void failed(const QString &message);
    void generated(const QString &path);

  private:
    QByteArray payload(const QString &text, const QVariantMap &profile, double rate,
                       const QString &language) const;
    bool ensureWorker(const QVariantMap &profile, double rate);
    void deliver(const QString &path);
    void remember(const QByteArray &request, const QString &path);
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
    QByteArray output, wanted;
    QList<QByteArray> inflight, recent;
    QHash<QByteArray, QString> ready;
    QTimer timeout;
    quint64 ticket = 0;
    bool pending = false, pauseRequested = false, playback = true;
};
