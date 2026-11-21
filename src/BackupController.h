#pragma once
#include "BackupArchive.h"
#include <QFutureWatcher>
#include <QObject>
#include <QUrl>
#include <memory>

class BackupController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool pending READ pending NOTIFY changed)
    Q_PROPERTY(int progress READ progress NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QString resultPath READ resultPath NOTIFY changed)
    Q_PROPERTY(QUrl resultUrl READ resultUrl NOTIFY changed)
    Q_PROPERTY(QString operation READ operation NOTIFY changed)
  public:
    explicit BackupController(const QString &directory, QObject *parent = nullptr);
    ~BackupController() override;
    bool busy() const
    {
        return watcher.isRunning();
    }
    bool pending() const
    {
        return BackupArchive::hasPending(directory);
    }
    int progress() const
    {
        return percentage;
    }
    QString error() const
    {
        return message;
    }
    QString resultPath() const
    {
        return output;
    }
    QUrl resultUrl() const
    {
        return QUrl::fromLocalFile(output);
    }
    QString operation() const
    {
        return task;
    }
    Q_INVOKABLE QVariantMap inspect(const QString &folder);
    Q_INVOKABLE void exportTo(const QString &parent);
    Q_INVOKABLE void prepareRestore(const QString &folder);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE bool cancelPreparedRestore();
  signals:
    void changed();

  private:
    void start(const QString &folder, bool restore);
    QString directory, message, output, task;
    int percentage = 0;
    QFutureWatcher<BackupResult> watcher;
    std::shared_ptr<std::atomic_bool> cancellation;
};
