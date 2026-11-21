#pragma once
#include "BackupArchive.h"
#include <QFileInfo>
#include <QJsonArray>
#include <QSqlDatabase>

namespace BackupDetail
{
constexpr qint64 MetadataLimit = 32 * 1024 * 1024;
constexpr qint64 AssetLimit = 512ll * 1024 * 1024;
struct Table
{
    QString database, name, definition;
    QStringList columns;
};
const QList<Table> &tables();
QString localFolder(const QString &value);
bool child(const QString &root, const QString &relative, QString *path);
bool linked(const QFileInfo &info);
bool removeChild(const QString &root, const QString &relative);
bool writeJson(const QString &path, const QJsonObject &object);
QJsonObject readJson(const QString &path, QString *error);
QJsonObject readArchive(const QString &folder, QString *error);
QString digest(const QString &path);
bool settingKey(const QString &key);
bool validSettings(const QJsonObject &settings);
bool validSchedule(const QJsonObject &schedule);
bool cancelled(const std::atomic_bool *value);
bool copyVerified(const QString &source, const QString &destination, const QString &expected,
                  const std::atomic_bool *cancelled, QString *error);
bool validate(const QJsonObject &archive, QString *error);
BackupResult buildPrepared(const QJsonObject &archive, const QString &source, const QString &dataDirectory,
                           const BackupArchive::Progress &progress, const std::atomic_bool *cancelled);
} // namespace BackupDetail
