#pragma once
#include <QObject>
#include <QSettings>
#include <QSqlDatabase>
#include <QVariantList>
#ifdef LUMEN_MULTIMEDIA
#include <QAudioOutput>
#include <QMediaPlayer>
#endif

class AppStore : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(
        QString contentLanguage READ contentLanguage WRITE setContentLanguage NOTIFY contentLanguageChanged)
    Q_PROPERTY(bool dark READ dark WRITE setDark NOTIFY darkChanged)
    Q_PROPERTY(bool largeText READ largeText WRITE setLargeText NOTIFY largeTextChanged)
    Q_PROPERTY(QString readerFit READ readerFit WRITE setReaderFit NOTIFY readerFitChanged)
    Q_PROPERTY(QString journey READ journey WRITE setJourney NOTIFY journeyChanged)
    Q_PROPERTY(int fontSize READ fontSize WRITE setFontSize NOTIFY fontSizeChanged)
    Q_PROPERTY(double lineSpacing READ lineSpacing WRITE setLineSpacing NOTIFY lineSpacingChanged)
    Q_PROPERTY(QString currentId READ currentId NOTIFY currentChanged)
    Q_PROPERTY(QString currentTitle READ currentTitle NOTIFY currentChanged)
    Q_PROPERTY(QString currentBody READ currentBody NOTIFY currentChanged)
    Q_PROPERTY(QString currentSource READ currentSource NOTIFY currentChanged)
    Q_PROPERTY(QString currentLanguage READ currentLanguage NOTIFY currentChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
    Q_PROPERTY(qint64 playbackPosition READ playbackPosition NOTIFY playbackPositionChanged)
    Q_PROPERTY(qint64 playbackDuration READ playbackDuration NOTIFY playbackDurationChanged)
    Q_PROPERTY(int revision READ revision NOTIFY libraryChanged)
    Q_PROPERTY(QString lastItem READ lastItem NOTIFY currentChanged)
  public:
    explicit AppStore(QObject *parent = nullptr);
    ~AppStore();
    bool largeText() const;
    QString readerFit() const;
    void setReaderFit(const QString &value);
    void setLargeText(bool value);
    QString journey() const;
    void setJourney(const QString &value);
    QString language() const;
    void setLanguage(const QString &value);
    QString contentLanguage() const;
    void setContentLanguage(const QString &value);
    bool dark() const;
    void setDark(bool value);
    int fontSize() const;
    void setFontSize(int value);
    double lineSpacing() const;
    void setLineSpacing(double value);
    QString currentId() const
    {
        return id;
    }
    QString currentTitle() const
    {
        return title;
    }
    QString currentBody() const
    {
        return body;
    }
    QString currentSource() const
    {
        return source;
    }
    QString currentLanguage() const
    {
        return itemLanguage;
    }
    QString error() const
    {
        return lastError;
    }
    bool playing() const;
    qint64 playbackPosition() const;
    qint64 playbackDuration() const;
    int revision() const
    {
        return changeRevision;
    }
    QString lastItem() const
    {
        return settings.value("lastItem", "quiet-prayer").toString();
    }
    Q_INVOKABLE QVariantList items(const QString &category, const QString &query = QString()) const;
    Q_INVOKABLE bool openItem(const QString &itemId);
    Q_INVOKABLE void saveProgress(int position);
    Q_INVOKABLE int progress() const;
    Q_INVOKABLE void addHighlight(int start, int end, const QString &selected, const QString &note);
    Q_INVOKABLE QVariantList highlights() const;
    Q_INVOKABLE QVariantList savedItems() const;
    Q_INVOKABLE QVariantList allHighlights() const;
    Q_INVOKABLE void removeHighlight(int highlightId);
    Q_INVOKABLE bool bookmarked() const;
    Q_INVOKABLE void toggleBookmark();
    Q_INVOKABLE bool exportBackup(const QString &path);
    Q_INVOKABLE bool importBackup(const QString &path);
    Q_INVOKABLE bool playLocal(const QString &path);
    Q_INVOKABLE bool addLocalAudio(const QString &path);
    Q_INVOKABLE QVariantList audioItems() const;
    Q_INVOKABLE void removeAudio(int uid);
    Q_INVOKABLE bool installContentPack(const QString &path);
    Q_INVOKABLE void togglePlayback();
    Q_INVOKABLE void seek(qint64 position);
    Q_INVOKABLE void setVolume(float volume);
  signals:
    void readerFitChanged();
    void largeTextChanged();
    void journeyChanged();
    void languageChanged();
    void contentLanguageChanged();
    void darkChanged();
    void fontSizeChanged();
    void lineSpacingChanged();
    void currentChanged();
    void libraryChanged();
    void errorChanged();
    void playingChanged();
    void playbackPositionChanged();
    void playbackDurationChanged();

  private:
    void fail(const QString &message);
    void seed();
    QSqlDatabase db;
    QSettings settings;
#ifdef LUMEN_MULTIMEDIA
    QMediaPlayer player;
    QAudioOutput audio;
#endif
    QString id, title, body, source, itemLanguage, lastError;
    int changeRevision = 0;
};
