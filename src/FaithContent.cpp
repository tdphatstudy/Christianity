#include "FaithContent.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

FaithContent::FaithContent(QObject *parent) : QObject(parent)
{
    QFile file(":/content/saints.json");
    if (!file.open(QIODevice::ReadOnly))
    {
        errorMessage = "The saints collection could not be loaded.";
        return;
    }
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isArray())
    {
        errorMessage = "The saints collection is not valid JSON.";
        return;
    }
    QSet<QString> ids;
    for (const auto &value : document.array())
    {
        const auto item = value.toObject();
        const auto id = item.value("id").toString();
        if (id.isEmpty() || ids.contains(id) || item.value("source").toString().isEmpty() ||
            item.value("imageCredit").toString().isEmpty() ||
            item.value("name").toObject().value("en").toString().isEmpty() ||
            !traditions().contains(item.value("tradition").toString()))
        {
            entries.clear();
            errorMessage = "The saints collection contains incomplete metadata.";
            return;
        }
        ids.insert(id);
        entries.append(item.toVariantMap());
    }
}

QStringList FaithContent::traditions()
{
    return {"catholic", "orthodox", "anglican", "protestant", "shared", "personal"};
}

QVariantList FaithContent::saints(const QString &language, const QString &tradition) const
{
    QVariantList result;
    for (const auto &value : entries)
    {
        auto item = value.toMap();
        const auto family = item.value("tradition").toString();
        if (tradition != "all" && family != tradition && family != "shared")
            continue;
        for (const auto &field : {"name", "theme", "story", "commemoration", "imageTitle", "imageAlt",
                                  "imageNote", "imageRights"})
        {
            if (!item.contains(field))
                continue;
            const auto translations = item.value(field).toMap();
            item[field] = translations.value(language, translations.value("en"));
        }
        result.append(item);
    }
    return result;
}
