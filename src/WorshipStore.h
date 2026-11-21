#pragma once

#include <QDateTime>
#include <QObject>
#include <QVariantList>

class WorshipStore : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList services READ services NOTIFY servicesChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
  public:
    explicit WorshipStore(const QString &directory = {}, QObject *parent = nullptr);
    QVariantList services() const;
    QString error() const
    {
        return errorMessage;
    }
    Q_INVOKABLE bool saveService(const QString &name, int weekday, const QString &time,
                                 const QString &address, const QString &source,
                                 const QString &tradition = "catholic", const QString &id = {});
    Q_INVOKABLE bool removeService(const QString &id);
    static QDateTime nextOccurrence(int weekday, QTime time, const QDateTime &now);
  signals:
    void servicesChanged();
    void errorChanged();

  private:
    bool persist(const QVariantList &updated);
    void fail(const QString &message);
    QString storagePath;
    QString errorMessage;
    QVariantList entries;
    bool damagedStorage = false;
};
