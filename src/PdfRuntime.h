#pragma once
#include <QCoreApplication>
#include <QLibrary>
#include <QString>
#include <QVector>
#include <fpdf_doc.h>
#include <fpdf_searchex.h>
#include <fpdf_text.h>
#include <fpdfview.h>

class PdfRuntime
{
  public:
    QLibrary library;
    decltype(&FPDF_InitLibrary) init = nullptr;
    decltype(&FPDF_DestroyLibrary) destroy = nullptr;
    decltype(&FPDF_LoadMemDocument64) load = nullptr;
    decltype(&FPDF_CloseDocument) close = nullptr;
    decltype(&FPDF_GetPageCount) count = nullptr;
    decltype(&FPDF_LoadPage) loadPage = nullptr;
    decltype(&FPDF_ClosePage) closePage = nullptr;
    decltype(&FPDF_GetPageWidthF) width = nullptr;
    decltype(&FPDF_GetPageHeightF) height = nullptr;
    decltype(&FPDFBitmap_CreateEx) bitmap = nullptr;
    decltype(&FPDFBitmap_Destroy) destroyBitmap = nullptr;
    decltype(&FPDF_RenderPageBitmap) render = nullptr;
    decltype(&FPDFText_LoadPage) textPage = nullptr;
    decltype(&FPDFText_ClosePage) closeText = nullptr;
    decltype(&FPDFText_CountChars) textCount = nullptr;
    decltype(&FPDFText_GetText) text = nullptr;
    decltype(&FPDFText_GetCharIndexAtPos) charAt = nullptr;
    decltype(&FPDFText_CountRects) countRects = nullptr;
    decltype(&FPDFText_GetRect) getRect = nullptr;
    decltype(&FPDFText_GetCharIndexFromTextIndex) charFromText = nullptr;
    decltype(&FPDF_DeviceToPage) deviceToPage = nullptr;
    decltype(&FPDF_PageToDevice) pageToDevice = nullptr;
    decltype(&FPDFBookmark_GetFirstChild) firstBookmark = nullptr;
    decltype(&FPDFBookmark_GetNextSibling) nextBookmark = nullptr;
    decltype(&FPDFBookmark_GetTitle) bookmarkTitle = nullptr;
    decltype(&FPDFBookmark_GetDest) bookmarkDest = nullptr;
    decltype(&FPDFDest_GetDestPageIndex) destinationPage = nullptr;
    bool ready = false;
    PdfRuntime()
    {
        library.setFileName(QCoreApplication::applicationDirPath() + "/pdfium");
        if (!library.load())
            return;
        if (!resolve(init, "FPDF_InitLibrary") || !resolve(destroy, "FPDF_DestroyLibrary") ||
            !resolve(load, "FPDF_LoadMemDocument64") || !resolve(close, "FPDF_CloseDocument") ||
            !resolve(count, "FPDF_GetPageCount") || !resolve(loadPage, "FPDF_LoadPage") ||
            !resolve(closePage, "FPDF_ClosePage") || !resolve(width, "FPDF_GetPageWidthF") ||
            !resolve(height, "FPDF_GetPageHeightF") || !resolve(bitmap, "FPDFBitmap_CreateEx") ||
            !resolve(destroyBitmap, "FPDFBitmap_Destroy") || !resolve(render, "FPDF_RenderPageBitmap") ||
            !resolve(textPage, "FPDFText_LoadPage") || !resolve(closeText, "FPDFText_ClosePage") ||
            !resolve(textCount, "FPDFText_CountChars") || !resolve(text, "FPDFText_GetText") ||
            !resolve(charAt, "FPDFText_GetCharIndexAtPos") || !resolve(countRects, "FPDFText_CountRects") ||
            !resolve(getRect, "FPDFText_GetRect") ||
            !resolve(charFromText, "FPDFText_GetCharIndexFromTextIndex") ||
            !resolve(deviceToPage, "FPDF_DeviceToPage") || !resolve(pageToDevice, "FPDF_PageToDevice") ||
            !resolve(firstBookmark, "FPDFBookmark_GetFirstChild") ||
            !resolve(nextBookmark, "FPDFBookmark_GetNextSibling") ||
            !resolve(bookmarkTitle, "FPDFBookmark_GetTitle") ||
            !resolve(bookmarkDest, "FPDFBookmark_GetDest") ||
            !resolve(destinationPage, "FPDFDest_GetDestPageIndex"))
            return;
        init();
        ready = true;
    }
    ~PdfRuntime()
    {
        if (ready)
            destroy();
    }
    QString extract(FPDF_DOCUMENT doc, int index)
    {
        auto p = loadPage(doc, index);
        if (!p)
            return {};
        auto t = textPage(p);
        QString result;
        if (t)
        {
            const int size = qBound(0, textCount(t), 1000000);
            QVector<unsigned short> chars(size + 1);
            const int n = text(t, 0, size, chars.data());
            if (n > 0)
                result = QString::fromUtf16(reinterpret_cast<const char16_t *>(chars.constData()), n - 1);
            closeText(t);
        }
        closePage(p);
        return result;
    }

  private:
    template <typename Function> bool resolve(Function &function, const char *name)
    {
        function = reinterpret_cast<Function>(library.resolve(name));
        return function != nullptr;
    }
};
