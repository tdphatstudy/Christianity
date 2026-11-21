#include "BackupController.h"
#include <QSettings>
#include <QtConcurrentRun>

BackupController::BackupController(const QString &directory, QObject *parent)
    : QObject(parent), directory(directory)
{
    connect(&watcher, &QFutureWatcher<BackupResult>::finished, this, [this] {
        const auto result = watcher.result();
        message = result.error;
        output = result.path;
        if (result.ok())
            percentage = 100;
        emit changed();
    });
}
BackupController::~BackupController()
{
    if (cancellation)
        cancellation->store(true);
    watcher.waitForFinished();
}
QVariantMap BackupController::inspect(const QString &folder)
{
    if (busy())
        return {};
    message.clear();
    const auto result = BackupArchive::inspect(folder, &message);
    emit changed();
    return result;
}
void BackupController::start(const QString &folder, bool restore)
{
    if (busy())
        return;
    message.clear();
    output.clear();
    percentage = 0;
    task = restore ? "restore" : "export";
    cancellation = std::make_shared<std::atomic_bool>(false);
    QSettings settings;
    const auto snapshot = BackupArchive::settingsSnapshot(settings);
    const auto root = directory;
    const auto token = cancellation;
    const auto update = [this](int value) {
        QMetaObject::invokeMethod(
            this,
            [this, value] {
                percentage = qMax(percentage, value);
                emit changed();
            },
            Qt::QueuedConnection);
    };
    watcher.setFuture(QtConcurrent::run([root, folder, restore, snapshot, token, update] {
        return restore ? BackupArchive::prepare(folder, root, update, token.get())
                       : BackupArchive::create(root, folder, snapshot, update, token.get());
    }));
    emit changed();
}
void BackupController::exportTo(const QString &parent)
{
    start(parent, false);
}
void BackupController::prepareRestore(const QString &folder)
{
    start(folder, true);
}
void BackupController::cancel()
{
    if (cancellation)
        cancellation->store(true);
}
bool BackupController::cancelPreparedRestore()
{
    if (busy())
        return false;
    message.clear();
    const bool result = BackupArchive::cancelPending(directory);
    if (!result)
        message = "The prepared restore could not be cancelled. Current library data is unchanged.";
    else
    {
        task.clear();
        output.clear();
    }
    emit changed();
    return result;
}
