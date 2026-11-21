#pragma once
#include <QJsonObject>
#include <QString>
#include <QVariantMap>
#include <atomic>
#include <functional>

class QSettings;

struct BackupResult
{
    QString path;
    QString error;
    bool ok() const
    {
        return error.isEmpty();
    }
};

// Logical, versioned archives: no SQL statements or executable code are imported.
class BackupArchive
{
  public:
    using Progress = std::function<void(int)>;
    static QJsonObject settingsSnapshot(QSettings &settings);
    static bool writeSettings(QSettings &settings, const QJsonObject &values);
    static QVariantMap inspect(const QString &folder, QString *error);
    static BackupResult create(const QString &dataDirectory, const QString &parent,
                               const QJsonObject &settings, const Progress &progress = {},
                               const std::atomic_bool *cancelled = nullptr);
    static BackupResult prepare(const QString &folder, const QString &dataDirectory,
                                const Progress &progress = {}, const std::atomic_bool *cancelled = nullptr);
    // Called before opening application stores. Incomplete cutovers roll back first.
    static QString applyPending(const QString &dataDirectory, QSettings &settings);
    static bool hasPending(const QString &dataDirectory);
    static bool cancelPending(const QString &dataDirectory);
};
