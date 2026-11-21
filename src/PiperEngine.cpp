#include "PiperEngine.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <cmath>
#ifdef Q_OS_WIN
#include <QtCore/qt_windows.h>
#endif

Q_LOGGING_CATEGORY(speechLog, "lumen.speech", QtWarningMsg)

PiperEngine::PiperEngine(QObject *parent, bool enabled) : QObject(parent)
{
    timeout.setSingleShot(true);
    timeout.setInterval(60000);
    connect(&timeout, &QTimer::timeout, this, [this] {
        if (!pending)
            return;
        stop();
        emit failed("Neural synthesis timed out. Try a shorter passage or another voice.");
    });
    if (!enabled)
        return;
    root = qEnvironmentVariable("LUMEN_NEURAL_ROOT", QCoreApplication::applicationDirPath() + "/speech");
    QFile manifest(root + "/voices/manifest.json");
    if (!QFile::exists(root + "/piper/piper.exe") || !manifest.open(QIODevice::ReadOnly))
        return;
    const auto entries = QJsonDocument::fromJson(manifest.readAll()).array();
    const auto base = QDir(root + "/voices").absolutePath() + "/";
    for (const auto &value : entries)
    {
        auto profile = value.toObject().toVariantMap();
        const auto model = QDir::cleanPath(base + profile["model"].toString());
        const auto config = QDir::cleanPath(base + profile["config"].toString());
        if (!model.startsWith(base) || !config.startsWith(base) || !QFile::exists(model) ||
            !QFile::exists(config) || profile["id"].toString().isEmpty() ||
            profile["rights"].toString().isEmpty())
            continue;
        profile["model"] = model;
        profile["config"] = config;
        profiles.append(profile);
    }
}
void PiperEngine::ensurePlayer()
{
    if (player)
        return;
    player = new QMediaPlayer(this);
    audio = new QAudioOutput(this);
    audio->setVolume(level);
    player->setAudioOutput(audio);
    connect(player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus status) {
        qCDebug(speechLog) << "Media status" << status;
        if (status == QMediaPlayer::EndOfMedia && playback)
            emit finished();
    });
    connect(player, &QMediaPlayer::playbackStateChanged, this, [this] {
        qCDebug(speechLog) << "Playback state" << player->playbackState();
        emit changed();
    });
    connect(player, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error, const QString &message) { emit failed(message); });
}
PiperEngine::~PiperEngine()
{
    stop();
    for (auto *process : findChildren<QProcess *>(QString(), Qt::FindDirectChildrenOnly))
    {
        process->kill();
        process->waitForFinished(1000);
    }
}
void PiperEngine::discardWorker()
{
    if (!worker)
        return;
    worker->disconnect(this);
    worker->kill();
    connect(worker, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), worker, &QObject::deleteLater);
    worker = nullptr;
    key.clear();
}
void PiperEngine::generate(const QString &text, int index, double rate, double volume, bool play)
{
    stop();
    if (index < 0 || index >= profiles.size() || text.trimmed().isEmpty() || !cache.isValid())
    {
        emit failed("The neural voice pack is unavailable.");
        return;
    }
    const auto profile = profiles[index].toMap();
    const QString nextKey = profile["model"].toString() + ":" + QString::number(rate, 'f', 2);
    if (worker && (key != nextKey || worker->state() == QProcess::NotRunning))
        discardWorker();
    playback = play;
    setVolume(volume);
    pending = true;
    timeout.start();
    pauseRequested = false;
    request = QJsonDocument(QJsonObject{{"text", text}, {"speaker_id", profile["speaker"].toInt()}})
                  .toJson(QJsonDocument::Compact) +
              '\n';
    if (!worker)
    {
        key = nextKey;
        worker = new QProcess(this);
#ifdef Q_OS_WIN
        worker->setCreateProcessArgumentsModifier(
            [](QProcess::CreateProcessArguments *args) { args->flags |= CREATE_NO_WINDOW; });
#endif
        worker->setWorkingDirectory(root + "/piper");
        connect(worker, &QProcess::started, this, [this] {
            if (worker && pending)
                worker->write(request);
        });
        connect(worker, &QProcess::readyReadStandardOutput, this, &PiperEngine::consumeOutput);
        connect(worker, &QProcess::readyReadStandardError, worker,
                [process = worker] { process->readAllStandardError(); });
        connect(worker, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
            if (pending)
            {
                pending = false;
                emit failed("The neural speech process could not run.");
                emit changed();
            }
        });
        connect(worker, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
                [this](int code, QProcess::ExitStatus) {
                    if (pending)
                    {
                        pending = false;
                        emit failed("Neural synthesis stopped (" + QString::number(code) + ").");
                        emit changed();
                    }
                });
        worker->start(root + "/piper/piper.exe",
                      {"--model", profile["model"].toString(), "--config", profile["config"].toString(),
                       "--json-input", "--output_dir", cache.path(), "--length_scale",
                       QString::number(std::pow(2., -rate), 'f', 3)});
    }
    else
        worker->write(request);
    emit changed();
}
void PiperEngine::consumeOutput()
{
    if (!worker)
        return;
    output += worker->readAllStandardOutput();
    while (output.contains('\n'))
    {
        const int newline = output.indexOf('\n');
        const QString path = QString::fromUtf8(output.left(newline)).trimmed();
        output.remove(0, newline + 1);
        if (!pending || !path.endsWith(".wav", Qt::CaseInsensitive))
            continue;
        const auto canonical = QFileInfo(path).canonicalFilePath();
        if (!canonical.startsWith(QDir(cache.path()).canonicalPath() + "/") || QFileInfo(path).size() < 44)
        {
            pending = false;
            emit failed("Invalid neural audio output.");
            emit changed();
            continue;
        }
        pending = false;
        timeout.stop();
        qCDebug(speechLog) << "Neural WAV ready" << QFileInfo(canonical).size();
        emit generated(canonical);
        if (playback)
        {
            ensurePlayer();
            player->setSource(QUrl::fromLocalFile(canonical));
            player->play();
            if (pauseRequested)
                player->pause();
        }
        else
            emit finished();
        emit changed();
    }
}
void PiperEngine::stop()
{
    timeout.stop();
    if (pending)
        discardWorker();
    pending = false;
    pauseRequested = false;
    playback = false;
    if (player)
    {
        const auto old = player->source().toLocalFile();
        player->stop();
        player->setSource({});
        if (!old.isEmpty())
            QFile::remove(old);
    }
    output.clear();
    emit changed();
}
void PiperEngine::pauseResume()
{
    if (pending)
        pauseRequested = !pauseRequested;
    else if (player && player->playbackState() == QMediaPlayer::PausedState)
        player->play();
    else if (player)
        player->pause();
    emit changed();
}
void PiperEngine::setVolume(double value)
{
    level = value;
    if (audio)
        audio->setVolume(value);
}
