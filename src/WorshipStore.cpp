#include "WorshipStore.h"
#include "FaithContent.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QTimer>
#include <QUuid>
#include <algorithm>

WorshipStore::WorshipStore(const QString &directory, QObject *parent) : QObject(parent)
{
    const auto path =
        directory.isEmpty()
            ? qEnvironmentVariable("LUMEN_DATA_DIR",
                                   QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
            : directory;
    QDir().mkpath(path);
    storagePath = path + "/worship.json";
    auto *timer = new QTimer(this);
    timer->setInterval(60000);
    connect(timer, &QTimer::timeout, this, &WorshipStore::servicesChanged);
    timer->start();
    QFile file(storagePath);
    if (!file.exists())
        return;
    if (!file.open(QIODevice::ReadOnly))
    {
        damagedStorage = true;
        fail(file.errorString());
        return;
    }
    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || document.object().value("format").toInt() != 1 ||
        !document.object().value("services").isArray())
    {
        damagedStorage = true;
        fail("Saved worship schedule is damaged. The file has been left untouched.");
        return;
    }
    entries = document.object().value("services").toArray().toVariantList();
    QSet<QString> ids;
    for (const auto &value : entries)
    {
        const auto item = value.toMap();
        const auto id = item.value("id").toString();
        if (id.isEmpty() || ids.contains(id) || item.value("name").toString().trimmed().isEmpty() ||
            item.value("source").toString().trimmed().isEmpty() || item.value("weekday").toInt() < 1 ||
            item.value("weekday").toInt() > 7 ||
            !QTime::fromString(item.value("time").toString(), "HH:mm").isValid() ||
            !FaithContent::traditions().contains(item.value("tradition").toString()))
        {
            entries.clear();
            damagedStorage = true;
            fail("Saved worship schedule contains invalid entries. The file has been left untouched.");
            return;
        }
        ids.insert(id);
    }
}

void WorshipStore::fail(const QString &message)
{
    errorMessage = message;
    emit errorChanged();
}

QDateTime WorshipStore::nextOccurrence(int weekday, QTime time, const QDateTime &now)
{
    if (weekday < 1 || weekday > 7 || !time.isValid() || !now.isValid())
        return {};
    int days = (weekday - now.date().dayOfWeek() + 7) % 7;
    auto next = now;
    next.setDate(now.date().addDays(days));
    next.setTime(time);
    if (next < now)
        next = next.addDays(7);
    return next;
}

QVariantList WorshipStore::services() const
{
    auto result = entries;
    const auto now = QDateTime::currentDateTime();
    for (auto &value : result)
    {
        auto item = value.toMap();
        const auto next = nextOccurrence(item.value("weekday").toInt(),
                                         QTime::fromString(item.value("time").toString(), "HH:mm"), now);
        item["nextStart"] = next.toString(Qt::ISODate);
        value = item;
    }
    std::sort(result.begin(), result.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value("nextStart").toString() < b.toMap().value("nextStart").toString();
    });
    return result;
}

bool WorshipStore::persist(const QVariantList &updated)
{
    if (damagedStorage)
        return false;
    QSaveFile file(storagePath);
    const QJsonObject root{{"format", 1}, {"services", QJsonArray::fromVariantList(updated)}};
    const auto bytes = QJsonDocument(root).toJson();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
    {
        fail("Could not save your worship schedule.");
        return false;
    }
    entries = updated;
    errorMessage.clear();
    emit errorChanged();
    emit servicesChanged();
    return true;
}

bool WorshipStore::saveService(const QString &name, int weekday, const QString &time, const QString &address,
                               const QString &source, const QString &tradition, const QString &id)
{
    if (name.trimmed().isEmpty() || name.size() > 200 || weekday < 1 || weekday > 7 ||
        !QTime::fromString(time, "HH:mm").isValid() || address.size() > 500 || source.trimmed().isEmpty() ||
        source.size() > 1000 || !FaithContent::traditions().contains(tradition))
    {
        fail("Enter a church name, a valid weekday and HH:mm time, and where you checked the schedule.");
        return false;
    }
    auto updated = entries;
    QVariantMap item{{"id", id.isEmpty() ? QUuid::createUuid().toString(QUuid::WithoutBraces) : id},
                     {"name", name.trimmed()},
                     {"weekday", weekday},
                     {"time", time},
                     {"address", address.trimmed()},
                     {"source", source.trimmed()},
                     {"tradition", tradition},
                     {"verifiedOn", QDate::currentDate().toString(Qt::ISODate)}};
    for (auto &entry : updated)
    {
        if (entry.toMap().value("id") == item.value("id"))
        {
            entry = item;
            return persist(updated);
        }
    }
    updated.append(item);
    return persist(updated);
}

bool WorshipStore::removeService(const QString &id)
{
    auto updated = entries;
    const auto before = updated.size();
    updated.erase(
        std::remove_if(updated.begin(), updated.end(),
                       [&](const QVariant &value) { return value.toMap().value("id").toString() == id; }),
        updated.end());
    return before != updated.size() && persist(updated);
}
