#pragma once
#include <QVariantMap>
#include <fpdfview.h>

class PdfRuntime;

// The caller owns the document and holds its PDFium mutex for this helper's lifetime.
class PdfSelection
{
  public:
    PdfSelection(PdfRuntime &runtime, FPDF_DOCUMENT document, int page);
    ~PdfSelection();
    PdfSelection(const PdfSelection &) = delete;
    PdfSelection &operator=(const PdfSelection &) = delete;
    QVariantMap range(int start, int count) const;
    QVariantMap atPoints(double x1, double y1, double x2, double y2) const;
    QVariantMap atTextOffsets(int start, int end) const;
    QString plainText() const;

  private:
    QString rawText() const;
    int hit(double x, double y) const;
    PdfRuntime &pdf;
    FPDF_PAGE page = nullptr;
    FPDF_TEXTPAGE textPage = nullptr;
};
