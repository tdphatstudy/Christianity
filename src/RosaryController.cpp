#include "RosaryController.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <cmath>

namespace
{
QString translated(const QVariant &value, const QString &language)
{
    const auto words = value.toMap();
    return words.value(language, words.value("en")).toString();
}
} // namespace
QStringList RosaryController::setIds()
{
    return {"joyful", "luminous", "sorrowful", "glorious"};
}
QString RosaryController::suggestedSet(const QDate &date)
{
    switch (date.dayOfWeek())
    {
    case 1:
    case 6:
        return "joyful";
    case 2:
    case 5:
        return "sorrowful";
    case 4:
        return "luminous";
    default:
        return "glorious";
    }
}
QString RosaryController::suggestion() const
{
    return suggestedSet(QDate::currentDate());
}
RosaryController::RosaryController(QObject *parent) : QObject(parent)
{
    QFile file(":/content/rosary.json");
    if (file.open(QIODevice::ReadOnly))
        content = QJsonDocument::fromJson(file.readAll()).object().toVariantMap();
    const auto groups = content.value("sets").toMap();
    const auto prayers = content.value("prayers").toMap();
    bool valid = content.value("sequenceVersion").toInt() == 1 && groups.size() == 4;
    for (const auto &id : setIds())
    {
        const auto group = groups.value(id).toMap();
        valid &= !translated(group.value("title"), "en").isEmpty() &&
                 group.value("mysteries").toList().size() == 5;
        for (const auto &entry : group.value("mysteries").toList())
            valid &= !translated(entry.toMap().value("title"), "en").isEmpty();
    }
    for (const auto &id : {"cross", "creed", "father", "hail", "glory", "queen"})
        valid &= !prayers.value(id).toMap().value("body").toString().isEmpty();
    if (!valid)
        message = "The Rosary guide could not be loaded. / Không thể mở hướng dẫn Mân Côi.";
    selected = settings.value("rosary/set-v1").toString();
    if (!setIds().contains(selected))
        selected = suggestion();
    step = savedPosition(selected);
}
int RosaryController::savedPosition(const QString &id) const
{
    const auto value = settings.value("rosary/step-v1/" + id, 0);
    bool ok = false;
    const auto number = value.toDouble(&ok);
    return ok && std::isfinite(number) && number >= 0 && number <= StepCount && std::floor(number) == number
               ? static_cast<int>(number)
               : 0;
}
QVariantList RosaryController::sets(const QString &language) const
{
    QVariantList result;
    const auto groups = content.value("sets").toMap();
    for (const auto &id : setIds())
        result.append(QVariantMap{{"id", id},
                                  {"title", translated(groups.value(id).toMap().value("title"), language)}});
    return result;
}
QVariantList RosaryController::mysteries(const QString &language) const
{
    QVariantList result;
    const auto group = content.value("sets").toMap().value(selected).toMap();
    for (const auto &entry : group.value("mysteries").toList())
    {
        auto item = entry.toMap();
        item["title"] = translated(item.value("title"), language);
        item["reflection"] = translated(item.value("reflection"), language);
        result.append(item);
    }
    return result;
}
QVariantMap RosaryController::current(const QString &language) const
{
    return describe(step, language);
}
QVariantMap RosaryController::upcoming(const QString &language) const
{
    return step < StepCount ? describe(step + 1, language) : QVariantMap();
}
// "spoken" is what read-along says for a step, in the language named by "textLanguage".
QVariantMap RosaryController::describe(int position, const QString &language) const
{
    const bool vi = language == "vi";
    QVariantMap result{{"decade", -1}, {"bead", 0},    {"body", ""},   {"prayerId", ""},
                       {"pdfPage", 0}, {"optional", ""}, {"spoken", ""}, {"textLanguage", vi ? "vi" : "en"}};
    if (position >= StepCount)
    {
        const QString title = vi ? "Khép lại giờ cầu nguyện" : "A moment of peace";
        const QString instruction =
            vi ? "Bạn đã đi hết năm chục kinh. Hãy ở lại trong thinh lặng nếu muốn."
               : "You have reached the end of five decades. Stay in silence if you wish.";
        result["title"] = title;
        result["instruction"] = instruction;
        result["spoken"] = title + ".\n\n" + instruction;
        return result;
    }
    QString id;
    if (position < 7)
    {
        id = QStringList{"cross", "creed", "father", "hail", "hail", "hail", "glory"}.at(position);
        if (position >= 3 && position <= 5)
            result["bead"] = position - 2;
        result["instruction"] = vi ? "Khởi đầu chậm rãi. Bạn có thể dâng một ý nguyện trong lòng."
                                   : "Begin slowly. You may bring a prayer intention to mind.";
    }
    else if (position < 72)
    {
        const int decade = (position - 7) / 13;
        const int offset = (position - 7) % 13;
        const auto mystery = mysteries(language).at(decade).toMap();
        result["decade"] = decade;
        result["mystery"] = mystery["title"];
        result["reference"] = mystery["reference"];
        result["instruction"] = mystery["reflection"];
        if (offset == 0)
        {
            const auto ordinal =
                (vi ? QStringList{"thứ nhất", "thứ hai", "thứ ba", "thứ bốn", "thứ năm"}
                    : QStringList{"first", "second", "third", "fourth", "fifth"})
                    .at(decade);
            result["title"] = mystery["title"];
            result["prayerId"] = "meditation";
            result["spoken"] = (vi ? "Mầu nhiệm " + ordinal : "The " + ordinal + " mystery") + ": " +
                               mystery["title"].toString() + ".\n\n" + mystery["reflection"].toString();
            return result;
        }
        id = offset == 1 ? "father" : offset == 12 ? "glory" : "hail";
        if (id == "hail")
            result["bead"] = offset - 1;
    }
    else
    {
        id = position == 72 ? "queen" : "cross";
        result["instruction"] =
            vi ? "Bạn có thể thêm lời nguyện kết theo sách kinh của cộng đoàn."
               : "You may add the concluding prayer used in your community's prayer book.";
    }
    const auto prayers = content.value("prayers").toMap();
    const auto prayer = prayers.value(id).toMap();
    auto text = vi ? prayer.value("bodyVi").toString() : QString();
    if (text.isEmpty())
    {
        text = prayer.value("body").toString();
        result["textLanguage"] = "en";
    }
    result["prayerId"] = id;
    result["title"] = translated(prayer.value("title"), language);
    result["body"] = text;
    result["pdfPage"] = prayer.value("pdfPage");
    // A common addition after each decade; shown and read, without adding a step.
    if (vi && id == "glory" && result["decade"].toInt() >= 0)
        result["optional"] = prayers.value("fatima").toMap().value("bodyVi");
    auto spoken = text;
    spoken.replace("V. ", "").replace("R. ", "");
    if (!result["optional"].toString().isEmpty())
        spoken += "\n\n" + result["optional"].toString();
    result["spoken"] = spoken;
    return result;
}
bool RosaryController::selectSet(const QString &id)
{
    if (!message.isEmpty() || !setIds().contains(id))
        return false;
    settings.setValue("rosary/set-v1", id);
    settings.sync();
    if (settings.status() != QSettings::NoError)
    {
        message = "Cannot save progress. / Không thể lưu tiến độ.";
        emit changed();
        return false;
    }
    selected = id;
    step = savedPosition(id);
    emit changed();
    return true;
}
bool RosaryController::move(int value)
{
    if (!message.isEmpty() || value < 0 || value > StepCount)
        return false;
    settings.setValue("rosary/set-v1", selected);
    settings.setValue("rosary/step-v1/" + selected, value);
    settings.sync();
    if (settings.status() != QSettings::NoError)
    {
        message = "Cannot save progress. / Không thể lưu tiến độ.";
        emit changed();
        return false;
    }
    step = value;
    emit changed();
    return true;
}
bool RosaryController::advance()
{
    return !complete() && move(step + 1);
}
bool RosaryController::previous()
{
    return step > 0 && move(step - 1);
}
bool RosaryController::restart()
{
    return move(0);
}
bool RosaryController::goToDecade(int index)
{
    return index >= 0 && index < 5 && move(7 + 13 * index);
}
