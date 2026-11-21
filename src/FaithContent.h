#pragma once

#include <QObject>
#include <QVariantList>

// Read-only editorial content. The UI never invents missing translations or sources.
class FaithContent : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString error READ error CONSTANT)
  public:
    explicit FaithContent(QObject *parent = nullptr);
    QString error() const
    {
        return errorMessage;
    }
    Q_INVOKABLE QVariantList saints(const QString &language, const QString &tradition = "all") const;
    static QStringList traditions();

  private:
    QVariantList entries;
    QString errorMessage;
};
