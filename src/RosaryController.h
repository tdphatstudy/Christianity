#pragma once
#include <QDate>
#include <QObject>
#include <QSettings>
#include <QVariantList>

// The position is the step currently displayed, not a score or prayer history.
// Keep stable set IDs and sequence version: persisted offsets depend on them.
class RosaryController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString selectedSet READ selectedSet NOTIFY changed)
    Q_PROPERTY(int position READ position NOTIFY changed)
    Q_PROPERTY(bool complete READ complete NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
  public:
    static constexpr int StepCount = 74;
    explicit RosaryController(QObject *parent = nullptr);
    QString selectedSet() const
    {
        return selected;
    }
    int position() const
    {
        return step;
    }
    bool complete() const
    {
        return step == StepCount;
    }
    QString error() const
    {
        return message;
    }
    static QStringList setIds();
    static QString suggestedSet(const QDate &date);
    Q_INVOKABLE QString suggestion() const;
    Q_INVOKABLE QVariantList sets(const QString &language) const;
    Q_INVOKABLE QVariantList mysteries(const QString &language) const;
    Q_INVOKABLE QVariantMap current(const QString &language) const;
    // The step after the current one, so that read-along can prepare it early.
    Q_INVOKABLE QVariantMap upcoming(const QString &language) const;
    Q_INVOKABLE bool selectSet(const QString &id);
    Q_INVOKABLE bool advance();
    Q_INVOKABLE bool previous();
    Q_INVOKABLE bool restart();
    Q_INVOKABLE bool goToDecade(int index);
  signals:
    void changed();

  private:
    QVariantMap describe(int position, const QString &language) const;
    bool move(int value);
    int savedPosition(const QString &id) const;
    QString selected, message;
    int step = 0;
    QVariantMap content;
    QSettings settings;
};
