#include "PiperEngine.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QProcessEnvironment>
#include <cmath>
#ifdef Q_OS_WIN
#include <QtCore/qt_windows.h>
#endif

Q_LOGGING_CATEGORY(speechLog, "lumen.speech", QtWarningMsg)

namespace
{
// Curated voices run through the bundled Python worker; legacy packs use the Piper CLI.
bool modernRuntime(const QVariantMap &profile)
{
    const auto runtime = profile.value("runtime").toString();
    return runtime == "supertonic3" || runtime == "korva";
}
QString workerKey(const QVariantMap &profile, double rate)
{
    return modernRuntime(profile)
               ? profile.value("runtime").toString() + ":" + profile.value("model").toString()
               : profile.value("model").toString() + ":" + QString::number(rate, 'f', 2);
}
// A cache entry is the worker it needs, a separator, then the exact request line.
QByteArray requestLine(const QByteArray &entry)
{
    return entry.mid(entry.indexOf('\x1f') + 1) + '\n';
}
constexpr int keptPassages = 16;
} // namespace

PiperEngine::PiperEngine(QObject *parent, bool enabled) : QObject(parent)
{
    timeout.setSingleShot(true);
    timeout.setInterval(90000);
    connect(&timeout, &QTimer::timeout, this, [this] {
        if (!pending)
            return;
        discardWorker();
        stop();
        emit failed("Neural synthesis timed out. Try a shorter passage or another voice.");
    });
    if (!enabled)
        return;
    root = qEnvironmentVariable("LUMEN_NEURAL_ROOT", QCoreApplication::applicationDirPath() + "/speech");
    QFile manifest(root + "/voices/manifest.json");
    if (!manifest.open(QIODevice::ReadOnly))
        return;
    const auto entries = QJsonDocument::fromJson(manifest.readAll()).array();
    const auto base = QDir(root + "/voices").absolutePath() + "/";
    for (const auto &value : entries)
    {
        auto profile = value.toObject().toVariantMap();
        const auto model = QDir::cleanPath(base + profile["model"].toString());
        const auto config = QDir::cleanPath(base + profile["config"].toString());
        if (modernRuntime(profile) ? (!QFile::exists(root + "/modern/python/python.exe") ||
                                      !QFile::exists(root + "/modern/worker.py") ||
                                      !QFile::exists(root + "/modern/speech_prosody.py"))
                                   : !QFile::exists(root + "/piper/piper.exe"))
            continue;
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
    discardWorker();
    for (auto *process : findChildren<QProcess *>(QString(), Qt::FindDirectChildrenOnly))
    {
        process->kill();
        process->waitForFinished(1000);
    }
}
void PiperEngine::discardWorker()
{
    inflight.clear();
    output.clear();
    key.clear();
    if (!worker)
        return;
    worker->disconnect(this);
    worker->kill();
    connect(worker, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), worker, &QObject::deleteLater);
    worker = nullptr;
}
QByteArray PiperEngine::payload(const QString &text, const QVariantMap &profile, double rate,
                                const QString &language) const
{
    auto locale = language.section('-', 0, 0).toLower();
    const bool modern = modernRuntime(profile);
    if (modern && !profile.value("languages").toStringList().contains(locale))
        locale = profile.value("languages").toStringList().value(0, "en"); // Explicit mismatched voice.
    QJsonObject request{{"text", text}, {"speaker_id", profile["speaker"].toInt()}, {"lang", locale}};
    if (modern)
        request["rate"] = qBound(-.6, rate, .6);
    else
        request["speed"] = std::pow(2., rate);
    return workerKey(profile, rate).toUtf8() + '\x1f' +
           QJsonDocument(request).toJson(QJsonDocument::Compact);
}
bool PiperEngine::ensureWorker(const QVariantMap &profile, double rate)
{
    const auto nextKey = workerKey(profile, rate);
    if (worker && (key != nextKey || worker->state() == QProcess::NotRunning))
        discardWorker();
    if (worker)
        return true;
    key = nextKey;
    worker = new QProcess(this);
#ifdef Q_OS_WIN
    worker->setCreateProcessArgumentsModifier(
        [](QProcess::CreateProcessArguments *args) { args->flags |= CREATE_NO_WINDOW; });
#endif
    const bool modern = modernRuntime(profile);
    worker->setWorkingDirectory(root + (modern ? "/modern" : "/piper"));
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert("HF_HUB_OFFLINE", "1");
    environment.insert("HF_HUB_DISABLE_TELEMETRY", "1");
    worker->setProcessEnvironment(environment);
    connect(worker, &QProcess::started, this, [this] {
        for (const auto &entry : std::as_const(inflight))
            worker->write(requestLine(entry));
    });
    connect(worker, &QProcess::readyReadStandardOutput, this, &PiperEngine::consumeOutput);
    connect(worker, &QProcess::readyReadStandardError, worker,
            [process = worker] { process->readAllStandardError(); });
    const auto lost = [this](const QString &reason) {
        const bool waiting = pending;
        pending = false;
        timeout.stop();
        discardWorker();
        if (waiting)
        {
            emit failed(reason);
            emit changed();
        }
    };
    connect(worker, &QProcess::errorOccurred, this, [lost](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            lost("The neural speech process could not run.");
    });
    connect(worker, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this, lost, process = worker](int code, QProcess::ExitStatus) {
                process->deleteLater();
                consumeOutput();
                lost("Neural synthesis stopped (" + QString::number(code) + ").");
            });
    if (modern)
    {
        QDir assets(QFileInfo(profile["model"].toString()).absolutePath());
        assets.cdUp();
        worker->start(root + "/modern/python/python.exe",
                      {"-I", "-B", "-X", "utf8", root + "/modern/worker.py", "--runtime",
                       profile["runtime"].toString(), "--assets", assets.absolutePath(), "--output-dir",
                       cache.path()});
    }
    else
        worker->start(root + "/piper/piper.exe",
                      {"--model", profile["model"].toString(), "--config", profile["config"].toString(),
                       "--json-input", "--output_dir", cache.path(), "--length_scale",
                       QString::number(std::pow(2., -rate), 'f', 3)});
    return worker != nullptr;
}
void PiperEngine::generate(const QString &text, int index, double rate, double volume, bool play,
                           const QString &language)
{
    stop();
    if (index < 0 || index >= profiles.size() || text.trimmed().isEmpty() || !cache.isValid())
    {
        emit failed("The neural voice pack is unavailable.");
        return;
    }
    const auto profile = profiles[index].toMap();
    wanted = payload(text, profile, rate, language);
    playback = play;
    setVolume(volume);
    pending = true;
    timeout.start();
    if (ready.contains(wanted) && QFile::exists(ready.value(wanted)))
    {
        // Keep the asynchronous contract even when the passage is already prepared.
        QTimer::singleShot(0, this, [this, current = ticket] {
            if (pending && current == ticket)
                deliver(ready.value(wanted));
        });
    }
    else if (!inflight.contains(wanted) && ensureWorker(profile, rate))
    {
        inflight.append(wanted);
        if (worker->state() == QProcess::Running)
            worker->write(requestLine(wanted));
    }
    emit changed();
}
void PiperEngine::prefetch(const QString &text, int index, double rate, const QString &language)
{
    if (index < 0 || index >= profiles.size() || text.trimmed().isEmpty() || !cache.isValid())
        return;
    const auto profile = profiles[index].toMap();
    const auto entry = payload(text, profile, rate, language);
    // Look one passage ahead; never replace a worker that is busy for the listener.
    if (ready.contains(entry) || inflight.contains(entry) || inflight.size() >= 2 ||
        (worker && key != workerKey(profile, rate)) || !ensureWorker(profile, rate))
        return;
    inflight.append(entry);
    if (worker->state() == QProcess::Running)
        worker->write(requestLine(entry));
}
void PiperEngine::warmUp(int index, double rate)
{
    if (!pending && index >= 0 && index < profiles.size() && cache.isValid())
        ensureWorker(profiles[index].toMap(), rate);
}
void PiperEngine::remember(const QByteArray &entry, const QString &path)
{
    ready.insert(entry, path);
    recent.removeAll(entry);
    recent.append(entry);
    while (recent.size() > keptPassages)
    {
        const auto old = ready.take(recent.takeFirst());
        if (!player || player->source().toLocalFile() != old)
            QFile::remove(old);
    }
}
void PiperEngine::deliver(const QString &path)
{
    pending = false;
    timeout.stop();
    qCDebug(speechLog) << "Neural WAV ready" << QFileInfo(path).size();
    emit generated(path);
    if (playback)
    {
        ensurePlayer();
        // A repeated prayer reuses its file, so reset the source before loading it.
        player->setSource({});
        player->setSource(QUrl::fromLocalFile(path));
        player->play();
        if (pauseRequested)
            player->pause();
    }
    else
        emit finished();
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
        if (!path.endsWith(".wav", Qt::CaseInsensitive) || inflight.isEmpty())
            continue;
        const auto entry = inflight.takeFirst();
        const auto canonical = QFileInfo(path).canonicalFilePath();
        if (!canonical.startsWith(QDir(cache.path()).canonicalPath() + "/") || QFileInfo(path).size() < 44)
        {
            if (pending && entry == wanted)
            {
                pending = false;
                timeout.stop();
                emit failed("Invalid neural audio output.");
                emit changed();
            }
            continue;
        }
        remember(entry, canonical);
        if (pending && entry == wanted)
            deliver(canonical);
        else if (pending)
            timeout.start(); // An earlier passage finished; the wanted one gets a full allowance.
    }
}
void PiperEngine::stop()
{
    // The model stays loaded: an unfinished passage is simply not played when it arrives.
    ++ticket;
    timeout.stop();
    pending = false;
    pauseRequested = false;
    playback = false;
    if (player)
    {
        player->stop();
        player->setSource({});
    }
    emit changed();
}
void PiperEngine::pauseResume()
{
    if (pending)
        pauseRequested = !pauseRequested;
    else if (player && player->playbackState() == QMediaPlayer::PausedState)
    {
        pauseRequested = false;
        player->play();
    }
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
