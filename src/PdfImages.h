#pragma once
#include "LibraryStore.h"
#include <QQuickImageProvider>

class PdfImages : public QQuickImageProvider
{
  public:
    explicit PdfImages(LibraryStore *store)
        : QQuickImageProvider(QQuickImageProvider::Image, QQuickImageProvider::ForceAsynchronousImageLoading),
          library(store)
    {
    }
    QImage requestImage(const QString &id, QSize *size, const QSize &) override
    {
        const auto parts = id.split('/');
        if (parts.size() != 3)
            return {};
        auto image = library->render(parts[0], parts[1].toInt(), parts[2].toInt());
        if (size)
            *size = image.size();
        return image;
    }

  private:
    LibraryStore *library;
};
