#include "SpeechText.h"
#include <QRegularExpression>
#include <QStringList>

QString cleanSpeechText(const QString &source)
{
    QString text;
    auto normalized = source;
    normalized.replace("\r\n", "\n").replace('\r', '\n');
    for (char32_t code : normalized.normalized(QString::NormalizationForm_C).toUcs4())
    {
        const auto category = QChar::category(code);
        if (code == '\r')
        {
            text += '\n';
            continue;
        }
        if (code == '\n' || code == '\t')
        {
            text += QChar(code);
            continue;
        }
        if (category == QChar::Other_Control || category == QChar::Other_Format ||
            category == QChar::Other_PrivateUse || category == QChar::Other_NotAssigned || code == 0xfffd ||
            code == 0x00ad || (code >= 0x2600 && code <= 0x27ff) || (code >= 0x1f000 && code <= 0x1faff) ||
            code == 0x2020 || code == 0x2021)
            continue;
        if (QChar::isSpace(code))
            text += ' ';
        else
            text += QString::fromUcs4(&code, 1);
    }
    text.replace("\n\n\n", "\n\n");
    text.remove(QRegularExpression("https?://\\S+", QRegularExpression::CaseInsensitiveOption));
    text.remove(QRegularExpression("\\[(?:[0-9]{1,3}|[a-z])\\]"));
    // Verse numbers printed against the first word ("16Vì") are not part of the sentence.
    text.remove(QRegularExpression(
        QStringLiteral("(?<![\\p{L}\\p{N}.,:])[0-9]{1,3}(?=[“\"‘]?\\p{Lu}\\p{Ll})")));
    text.replace(QRegularExpression("(?<=\\p{L})-\\s*\\n\\s*(?=\\p{Ll})"), "");
    QStringList lines;
    for (const auto &line : text.split('\n'))
    {
        auto value = line.simplified();
        if (value.isEmpty())
        {
            if (!lines.isEmpty() && !lines.last().isEmpty())
                lines.append("");
            continue;
        }
        if (!value.contains(QRegularExpression("[\\p{L}\\p{N}]")) ||
            value.contains(
                QRegularExpression("^(?:(?:page|trang|p\\.)\\s*)?[0-9]{1,5}(?:\\s*/\\s*[0-9]{1,5})?$",
                                   QRegularExpression::CaseInsensitiveOption)))
            continue;
        value.remove(QRegularExpression("(?<![\\p{L}\\p{N}])[./\\\\|_~^*•=+#]+(?![\\p{L}\\p{N}])"));
        value.replace(QRegularExpression("\\s+([,;:.!?])"), "\\1");
        lines.append(value.simplified());
    }
    auto result = lines.join('\n');
    result.replace(QRegularExpression("(?<!\\n)\\n(?!\\n)"), " ");
    return result.trimmed();
}
