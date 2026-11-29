#pragma once
#include <QFutureWatcher>
#include <QImage>
#include <QMutex>
#include <QObject>
#include <QSqlDatabase>
#include <QVariantList>
#include <atomic>
#include <memory>

class PdfRuntime;
struct fpdf_document_t__;
class LibraryStore : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList books READ books NOTIFY libraryChanged)
    Q_PROPERTY(QString currentId READ currentId NOTIFY documentChanged)
    Q_PROPERTY(QString title READ title NOTIFY documentChanged)
    Q_PROPERTY(QString documentLanguage READ documentLanguage NOTIFY documentChanged)
    Q_PROPERTY(bool pageBookmarked READ pageBookmarked NOTIFY bookmarksChanged)
    Q_PROPERTY(int pageCount READ pageCount NOTIFY documentChanged)
    Q_PROPERTY(int pageNumber READ pageNumber WRITE setPageNumber NOTIFY pageChanged)
    Q_PROPERTY(double pageAspect READ pageAspect NOTIFY pageChanged)
    Q_PROPERTY(QString pageText READ pageText NOTIFY pageChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(QVariantMap dailyQuote READ dailyQuote NOTIFY quoteChanged)
    Q_PROPERTY(bool searching READ searching NOTIFY searchChanged)
    Q_PROPERTY(QVariantList pageHighlights READ pageHighlights NOTIFY highlightsChanged)
    Q_PROPERTY(QString selectionPageText READ selectionPageText NOTIFY pageChanged)
  public:
    explicit LibraryStore(QObject *parent = nullptr);
    ~LibraryStore();
    QVariantList books() const;
    QString currentId() const
    {
        return bookId;
    }
    QString title() const
    {
        return bookTitle;
    }
    QString documentLanguage() const
    {
        return bookLanguage;
    }
    bool pageBookmarked() const;
    Q_INVOKABLE bool toggleBookmark();
    Q_INVOKABLE bool removeBookmark(const QString &id, int pageIndex);
    Q_INVOKABLE QVariantList allBookmarks() const;
    Q_INVOKABLE QVariantList contents() const;
    int pageCount() const
    {
        return pages;
    }
    int pageNumber() const
    {
        return page;
    }
    double pageAspect() const
    {
        return pageAspectValue;
    }
    void setPageNumber(int value);
    QString pageText() const;
    QString error() const
    {
        return message;
    }
    QVariantMap dailyQuote() const;
    Q_INVOKABLE QVariantMap quoteIn(const QString &language) const;
    Q_INVOKABLE bool importPdf(const QString &url);
    Q_INVOKABLE bool openBook(const QString &id);
    Q_INVOKABLE void savePageNote(const QString &text);
    Q_INVOKABLE QVariantList pageNotes() const;
    Q_INVOKABLE QVariantList allNotes() const;
    bool searching() const
    {
        return searchActive;
    }
    Q_INVOKABLE void findText(const QString &text);
    Q_INVOKABLE void cancelSearch();
    Q_INVOKABLE void anotherQuote();
    Q_INVOKABLE QVariantMap selectText(double x1, double y1, double x2, double y2) const;
    Q_INVOKABLE QVariantMap selectTextOffsets(int start, int end) const;
    QString selectionPageText() const;
    Q_INVOKABLE bool saveHighlight(const QVariantMap &selection, const QString &color, const QString &note);
    Q_INVOKABLE bool removeHighlight(const QString &uid);
    QVariantList pageHighlights() const;
    Q_INVOKABLE QVariantList allHighlights() const;
    QImage render(const QString &id, int pageIndex, int width);
  signals:
    void libraryChanged();
    void documentChanged();
    void pageChanged();
    void errorChanged();
    void quoteChanged();
    void notesChanged();
    void searchChanged();
    void highlightsChanged();
    void bookmarksChanged();

  private:
    void seedBundledBooks();
    bool initializeAnnotations();
    bool initializeReadingTools();
    void refreshPageAspect(); // Caller holds the PDF mutex.
    bool addBook(const QString &path, const QString &title, const QString &source, const QString &rights);
    void fail(const QString &text);
    QSqlDatabase db;
    std::unique_ptr<PdfRuntime> pdf;
    mutable QMutex mutex;
    QByteArray documentBytes;
    fpdf_document_t__ *document = nullptr;
    QString bookId, bookTitle, bookLanguage, message, dataDir;
    int page = 0, pages = 0, quoteOffset = 0;
    double pageAspectValue = 1.4142135623730951;
    QFutureWatcher<int> searchWatcher;
    std::atomic_bool stopSearch{false};
    bool searchActive = false;
    QString searchBookId;
};
