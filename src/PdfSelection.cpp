#include "PdfSelection.h"
#include "PdfRuntime.h"
#include <QPointF>
#include <QRectF>
#include <cmath>

namespace
{
constexpr int DeviceExtent = 100000;
constexpr int MaxSelection = 20000;
bool unit(double value)
{
    return std::isfinite(value) && value >= 0 && value <= 1;
}
} // namespace

PdfSelection::PdfSelection(PdfRuntime &runtime, FPDF_DOCUMENT document, int index) : pdf(runtime)
{
    if (document && pdf.ready)
        page = pdf.loadPage(document, index);
    if (page)
        textPage = pdf.textPage(page);
}
PdfSelection::~PdfSelection()
{
    if (textPage)
        pdf.closeText(textPage);
    if (page)
        pdf.closePage(page);
}
QString PdfSelection::rawText() const
{
    if (!textPage)
        return {};
    const int count = qBound(0, pdf.textCount(textPage), 1000000);
    QVector<unsigned short> buffer(count + 1);
    const int size = pdf.text(textPage, 0, count, buffer.data());
    return size > 0 ? QString::fromUtf16(reinterpret_cast<const char16_t *>(buffer.constData()), size - 1)
                    : QString();
}
QString PdfSelection::plainText() const
{
    return rawText().replace("\r\n", "\n").replace('\r', '\n');
}
int PdfSelection::hit(double x, double y) const
{
    if (!textPage || !unit(x) || !unit(y))
        return -1;
    double px = 0, py = 0;
    if (!pdf.deviceToPage(page, 0, 0, DeviceExtent, DeviceExtent, 0, qRound(x * DeviceExtent),
                          qRound(y * DeviceExtent), &px, &py))
        return -1;
    return pdf.charAt(textPage, px, py, 3, 3);
}
QVariantMap PdfSelection::atPoints(double x1, double y1, double x2, double y2) const
{
    const int first = hit(x1, y1), last = hit(x2, y2);
    return first < 0 || last < 0 ? QVariantMap() : range(qMin(first, last), std::abs(last - first) + 1);
}
QVariantMap PdfSelection::atTextOffsets(int start, int end) const
{
    const auto raw = rawText();
    QVector<int> offsets;
    offsets.reserve(raw.size());
    for (int i = 0; i < raw.size(); ++i)
    {
        if (raw[i] == '\r' && i + 1 < raw.size() && raw[i + 1] == '\n')
            continue;
        offsets.append(i);
    }
    if (start < 0 || end <= start || end > offsets.size())
        return {};
    const int first = pdf.charFromText(textPage, offsets[start]);
    const int last = pdf.charFromText(textPage, offsets[end - 1]);
    return first < 0 || last < first ? QVariantMap() : range(first, last - first + 1);
}
QVariantMap PdfSelection::range(int start, int count) const
{
    if (!textPage || start < 0 || count <= 0 || count > MaxSelection ||
        start > pdf.textCount(textPage) - count)
        return {};
    QVector<unsigned short> buffer(count + 1);
    const int size = pdf.text(textPage, start, count, buffer.data());
    if (size <= 1)
        return {};
    const QString selected =
        QString::fromUtf16(reinterpret_cast<const char16_t *>(buffer.constData()), size - 1);
    if (selected.trimmed().isEmpty())
        return {};
    QVariantList rects;
    const int total = pdf.countRects(textPage, start, count);
    if (total <= 0 || total > MaxSelection)
        return {};
    for (int i = 0; i < total; ++i)
    {
        double left = 0, top = 0, right = 0, bottom = 0;
        if (!pdf.getRect(textPage, i, &left, &top, &right, &bottom))
            continue;
        QRectF box;
        bool first = true;
        for (const auto &point :
             {QPointF(left, top), QPointF(right, top), QPointF(left, bottom), QPointF(right, bottom)})
        {
            int x = 0, y = 0;
            if (!pdf.pageToDevice(page, 0, 0, DeviceExtent, DeviceExtent, 0, point.x(), point.y(), &x, &y))
                continue;
            const QPointF normalized(double(x) / DeviceExtent, double(y) / DeviceExtent);
            if (first)
            {
                box = QRectF(normalized, normalized);
                first = false;
            }
            else
                box = QRectF(QPointF(qMin(box.left(), normalized.x()), qMin(box.top(), normalized.y())),
                             QPointF(qMax(box.right(), normalized.x()), qMax(box.bottom(), normalized.y())));
        }
        box = box.intersected(QRectF(0, 0, 1, 1));
        if (!first && box.width() > 0 && box.height() > 0)
            rects.append(QVariantMap{
                {"x", box.x()}, {"y", box.y()}, {"width", box.width()}, {"height", box.height()}});
    }
    if (rects.isEmpty())
        return {};
    return {{"start", start}, {"count", count}, {"text", selected}, {"rects", rects}};
}
