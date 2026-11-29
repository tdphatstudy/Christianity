#include "AppStore.h"
#include "BackupController.h"
#include "FaithContent.h"
#include "LibraryStore.h"
#include "PdfImages.h"
#include "RosaryController.h"
#include "SpeechController.h"
#include "WorshipStore.h"
#include <QCryptographicHash>
#include <QFile>
#include <QPainter>
#include <QPdfWriter>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QtTest>

class UiTest : public QObject
{
    Q_OBJECT
  private slots:
    void navigationReaderAndTheme()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        qputenv("LUMEN_DATA_DIR", dir.path().toUtf8());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
        QCoreApplication::setOrganizationName("LumenUiTests");
        QCoreApplication::setApplicationName("UiTests");
        QQuickStyle::setStyle("Basic");
        AppStore store;
        store.setDark(false);
        LibraryStore library;
        FaithContent faith;
        WorshipStore worship;
        SpeechController speech(nullptr, "mock");
        BackupController backup(dir.path());
        RosaryController rosary;
        QQmlApplicationEngine engine;
        QStringList warnings;
        connect(&engine, &QQmlEngine::warnings, this, [&](const QList<QQmlError> &errors) {
            for (const auto &e : errors)
                warnings << e.toString();
        });
        engine.rootContext()->setContextProperty("store", &store);
        engine.rootContext()->setContextProperty("library", &library);
        engine.addImageProvider("pdf", new PdfImages(&library));
        engine.rootContext()->setContextProperty("faith", &faith);
        engine.rootContext()->setContextProperty("worship", &worship);
        engine.rootContext()->setContextProperty("speech", &speech);
        engine.rootContext()->setContextProperty("backup", &backup);
        engine.rootContext()->setContextProperty("rosary", &rosary);
        engine.load(QUrl("qrc:/Lumen/qml/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        for (const auto &source :
             {QString("file:///C:/temp/app.exe"), QString("javascript:alert(1)"),
              QString("mailto:example@example.invalid"), QString("httpsother://host"),
              QString("https://example.invalid/path\nfile:///unsafe"), QString("Imported from your device")})
        {
            QVariant allowed;
            QVERIFY(QMetaObject::invokeMethod(window, "isWebSource", Q_RETURN_ARG(QVariant, allowed),
                                              Q_ARG(QVariant, QVariant(source))));
            QVERIFY(!allowed.toBool());
        }
        QVariant allowedWebSource;
        QVERIFY(QMetaObject::invokeMethod(window, "isWebSource", Q_RETURN_ARG(QVariant, allowedWebSource),
                                          Q_ARG(QVariant, QVariant("https://www.vatican.va/"))));
        QVERIFY(allowedWebSource.toBool());
        auto findItem = [&](const char *name) -> QQuickItem * {
            QList<QQuickItem *> pending{window->contentItem()};
            QQuickItem *item = nullptr;
            while (!pending.isEmpty())
            {
                auto candidate = pending.takeLast();
                if (candidate->objectName() == QString::fromLatin1(name))
                {
                    item = candidate;
                    break;
                }
                pending.append(candidate->childItems());
            }
            return item;
        };
        auto click = [&](const char *name) {
            // grabWindow polishes the offscreen layout even when no swap is scheduled.
            if (window->grabWindow().isNull())
                return false;
            auto *item = findItem(name);
            if (!item || !item->isVisible())
                return false;
            const auto center = item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
            if (!window->contentItem()->contains(center))
                return false;
            QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, center);
            return true;
        };
        auto *initialRosaryPicker = findItem("rosarySetPicker");
        QVERIFY(initialRosaryPicker);
        QTRY_COMPARE(initialRosaryPicker->property("currentIndex").toInt(),
                     RosaryController::setIds().indexOf(rosary.selectedSet()));
        QVERIFY(!initialRosaryPicker->property("displayText").toString().isEmpty());
        // A real narrow-window task: choose a set with the keyboard, advance a
        // prayer with Space, leave/reopen, cancel reset, then confirm reset.
        store.setLanguage("vi");
        store.setLargeText(true);
        window->resize(620, 540);
        QVERIFY(rosary.selectSet("joyful"));
        QVERIFY(click("nav6"));
        QTRY_COMPARE(window->property("page").toInt(), 6);
        auto *rosaryNext = findItem("rosaryNext");
        auto *setPicker = findItem("rosarySetPicker");
        QVERIFY(rosaryNext);
        QVERIFY(setPicker);
        QVERIFY(click("rosaryNext"));
        QTRY_COMPARE(rosary.position(), 1);
        rosaryNext->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Space);
        QTRY_COMPARE(rosary.position(), 2);
        QVERIFY(click("nav5"));
        QVERIFY(click("nav6"));
        QCOMPARE(rosary.position(), 2);
        QVERIFY(click("rosaryRestart"));
        QTest::keyClick(window, Qt::Key_Escape);
        QCOMPARE(rosary.position(), 2);
        QVERIFY(click("rosaryRestart"));
        QVERIFY(click("confirmRosaryRestart"));
        QTRY_COMPARE(rosary.position(), 0);
        setPicker->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Down);
        QTRY_COMPARE(rosary.selectedSet(), QString("luminous"));
        QVERIFY(rosary.goToDecade(0));
        QVERIFY(rosary.advance());
        QVERIFY(rosary.advance());
        QTRY_COMPARE(findItem("rosaryStepTitle")->property("text").toString(),
                     QString::fromUtf8("Kinh Kính Mừng"));
        QVERIFY(window->grabWindow().save(QCoreApplication::applicationDirPath() + "/rosary-narrow-vi.png"));
        auto *rosaryScroll = findItem("rosaryReadingScroll");
        QVERIFY(rosaryScroll);
        auto *rosaryFlick = rosaryScroll->property("contentItem").value<QQuickItem *>();
        QVERIFY(rosaryFlick);
        const auto controlsPosition = rosaryNext->mapToScene(QPointF());
        rosaryFlick->setProperty("contentY", 160);
        QVERIFY(!window->grabWindow().isNull());
        QCOMPARE(rosaryNext->mapToScene(QPointF()), controlsPosition);
        QVERIFY(click("rosaryNext"));
        QCOMPARE(rosary.position(), 10);
        QTRY_COMPARE(rosaryFlick->property("contentY").toReal(), 0.);
        QVERIFY(findItem("rosaryPrayerText")
                    ->property("text")
                    .toString()
                    .startsWith(QString::fromUtf8("Kính mừng Maria")));
        auto *rosarySource = findItem("rosarySourceBook");
        QVERIFY(rosarySource);
        QVERIFY(!rosarySource->isVisible()); // The 1888 book holds the English wording only.
        store.setLanguage("en");
        QTRY_VERIFY(rosarySource->isVisible());
        rosarySource->forceActiveFocus();
        QTRY_VERIFY(rosarySource->mapRectToItem(rosaryScroll, rosarySource->boundingRect()).top() >= 0);
        QTRY_VERIFY(rosarySource->mapRectToItem(rosaryScroll, rosarySource->boundingRect()).bottom() <=
                    rosaryScroll->height() + 1);
        QVERIFY(click("rosarySourceBook"));
        QTRY_VERIFY(window->property("reading").toBool());
        QCOMPARE(library.pageNumber(), 45); // The visible source is PDF page 46.
        QCOMPARE(library.currentId(),
                 QString("de25a84514bcbb9755de4d5be4d1439e71972339f4ad23d0a42e75948f7f05a1"));
        QTRY_COMPARE_WITH_TIMEOUT(findItem("pdfPageImage")->property("status").toInt(), 1, 30000);
        QVERIFY(
            window->grabWindow().save(QCoreApplication::applicationDirPath() + "/rosary-source-prayer.png"));
        window->setProperty("reading", false);
        QVERIFY(rosary.goToDecade(4));
        QCOMPARE(rosary.current("en")["decade"].toInt(), 4);
        QVERIFY(click("nav0"));
        store.setLanguage("en");
        store.setLargeText(false);
        window->resize(1280, 860);
        // Home tiles go straight to a task, and read-along moves through the prayers.
        QTRY_COMPARE(window->property("page").toInt(), 0);
        QVERIFY(window->grabWindow().save(QCoreApplication::applicationDirPath() + "/home-actions.png"));
        speech.setVolume(0);
        QVERIFY(click("quick_rosary"));
        QTRY_COMPARE(window->property("page").toInt(), 6);
        QVERIFY(rosary.restart());
        QVERIFY(click("rosaryListen"));
        QTRY_VERIFY(speech.active());
        QTRY_VERIFY_WITH_TIMEOUT(rosary.position() >= 1, 30000);
        QTRY_VERIFY(speech.active());
        QVERIFY(click("nav0"));
        QTRY_VERIFY(!speech.active());
        const int stoppedAt = rosary.position();
        QTest::qWait(200);
        QCOMPARE(rosary.position(), stoppedAt);
        QVERIFY(click("openPrayerBook"));
        QTRY_VERIFY(window->property("reading").toBool());
        QVERIFY(library.pageCount() > 600);
        const auto originalBook = library.currentId();
        const int originalPage = library.pageNumber();
        QVariant opened;
        QVERIFY(QMetaObject::invokeMethod(window, "openBook", Q_RETURN_ARG(QVariant, opened),
                                          Q_ARG(QVariant, QVariant("missing-book-id"))));
        QVERIFY(!opened.toBool());
        QCOMPARE(library.currentId(), originalBook);
        QCOMPARE(library.pageNumber(), originalPage);
        QVERIFY(QMetaObject::invokeMethod(window, "openBook", Q_RETURN_ARG(QVariant, opened),
                                          Q_ARG(QVariant, QVariant(originalBook))));
        QVERIFY(opened.toBool());
        auto *pageImage = findItem("pdfPageImage");
        QVERIFY(pageImage);
        QTRY_COMPARE_WITH_TIMEOUT(pageImage->property("status").toInt(), 1, 30000);
        auto *pdfViewport = findItem("pdfViewport");
        QVERIFY(pdfViewport);
        QTRY_VERIFY(pageImage->width() <= pdfViewport->width());
        QTRY_VERIFY(pageImage->height() <= pdfViewport->height());
        for (const QSize size : {QSize(1920, 1080), QSize(1280, 800)})
        {
            window->resize(size);
            QTest::qWait(100);
            QTRY_VERIFY(pageImage->width() <= pdfViewport->width());
            QTRY_VERIFY(pageImage->height() <= pdfViewport->height());
            QVERIFY(window->grabWindow().save(QCoreApplication::applicationDirPath() + "/whole-page-" +
                                              QString::number(size.width()) + ".png"));
        }
        QTRY_VERIFY_WITH_TIMEOUT(pageImage->property("sourceSize").toSize().width() >=
                                     qRound(pageImage->width() * window->devicePixelRatio()) - 1,
                                 30000);
        int page = library.pageNumber();
        QVERIFY(click("nextPage"));
        QTRY_COMPARE(library.pageNumber(), page + 1);
        library.setPageNumber(30);
        QTRY_COMPARE_WITH_TIMEOUT(pageImage->property("status").toInt(), 1, 30000);
        QVERIFY(click("pageBookmarkButton"));
        QTRY_VERIFY(library.pageBookmarked());
        QVERIFY(click("readerToolsToggle"));
        QVERIFY(click("contentsButton"));
        auto *contentsDialog = window->findChild<QObject *>("contentsDialog");
        QVERIFY(contentsDialog);
        QTRY_VERIFY(contentsDialog->property("opened").toBool());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!contentsDialog->property("opened").toBool());
        speech.setVolume(0);
        QVERIFY(click("readAloudButton"));
        auto *speechDialog = window->findChild<QObject *>("readAloudDialog");
        QVERIFY(speechDialog);
        QTRY_VERIFY(speechDialog->property("opened").toBool());
        QVERIFY(speech.canRead());
        QVERIFY(click("previewSpeechButton"));
        QTRY_VERIFY(speech.previewing());
        QVERIFY(click("previewSpeechButton"));
        QTRY_VERIFY(!speech.active());
        QVERIFY(speechDialog->property("opened").toBool());
        QVERIFY(click("previewSpeechButton"));
        QTRY_VERIFY(speech.previewing());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!speechDialog->property("opened").toBool());
        QTRY_VERIFY(!speech.active());
        QVERIFY(!speech.previewing());
        QVERIFY(click("readAloudButton"));
        QTRY_VERIFY(speechDialog->property("opened").toBool());
        QVERIFY(window->grabWindow().save(QCoreApplication::applicationDirPath() +
                                          "/read-aloud-config-verified.png"));
        QVERIFY(click("startSpeechButton"));
        QTRY_VERIFY(speech.active());
        QTRY_VERIFY(!speechDialog->property("opened").toBool());
        if (speech.canPause())
        {
            QVERIFY(click("pauseSpeechButton"));
            QTRY_VERIFY(speech.paused());
            QVERIFY(click("pauseSpeechButton"));
            QTRY_VERIFY(!speech.paused());
        }
        // Finishing a whole page turns to the following one and keeps reading.
        speech.stop();
        const int finishedPage = library.pageNumber();
        emit speech.finished();
        QTRY_COMPARE(library.pageNumber(), finishedPage + 1);
        QTRY_VERIFY(speech.active());
        library.setPageNumber(finishedPage);
        QTRY_VERIFY(!speech.active());
        QVERIFY(click("nextPage"));
        QTRY_VERIFY(!speech.active());
        QVERIFY(!library.pageBookmarked());
        library.setPageNumber(30);
        QVERIFY(library.pageBookmarked());
        QVERIFY(click("pdfTextViewButton"));
        auto *textDialog = window->findChild<QObject *>("pdfTextDialog");
        QVERIFY(textDialog);
        QTRY_VERIFY(textDialog->property("opened").toBool());
        auto *textInput = findItem("pdfExtractedText");
        QVERIFY(textInput);
        QVERIFY(textInput->property("text").toString().length() > 30);
        textInput->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Home, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_Right, Qt::ControlModifier);
        for (int i = 0; i < 25; ++i)
            QTest::keyClick(window, Qt::Key_Right, Qt::ShiftModifier);
        QTRY_VERIFY(textInput->property("selectionEnd").toInt() >
                    textInput->property("selectionStart").toInt());
        const auto keyboardSelection = library.selectTextOffsets(
            textInput->property("selectionStart").toInt(), textInput->property("selectionEnd").toInt());
        QVERIFY2(!keyboardSelection.isEmpty(),
                 qPrintable("Selection has no glyphs: " + textInput->property("selectedText").toString()));
        QVERIFY(click("useTextSelectionButton"));
        auto *highlightDialog = window->findChild<QObject *>("highlightEditor");
        QVERIFY(highlightDialog);
        QTRY_VERIFY(highlightDialog->property("opened").toBool());
        QVERIFY(window->grabWindow().save(QCoreApplication::applicationDirPath() +
                                          "/highlight-editor-verified.png"));
        auto *highlightNote = findItem("highlightNoteInput");
        QVERIFY(highlightNote);
        highlightNote->setProperty("text", QString::fromUtf8("Đọc lại và suy ngẫm cùng gia đình"));
        QVERIFY(click("saveHighlightButton"));
        QTRY_COMPARE(library.pageHighlights().size(), 1);
        QTRY_VERIFY(!highlightDialog->property("opened").toBool());
        QCOMPARE(library.pageHighlights().first().toMap()["note"].toString(),
                 QString::fromUtf8("Đọc lại và suy ngẫm cùng gia đình"));
        QVERIFY(library.pageHighlights().first().toMap()["verified"].toBool());
        auto *highlightRect = findItem("savedHighlightRect");
        QVERIFY(highlightRect);
        QTRY_VERIFY(highlightRect->width() > 0 && highlightRect->height() > 0);
        const auto box = library.pageHighlights().first().toMap()["rects"].toList().first().toMap();
        QVERIFY(click("selectPdfTextButton"));
        auto *selectionArea = findItem("pdfTextSelection");
        QVERIFY(selectionArea);
        QTRY_VERIFY(selectionArea->isEnabled());
        // Selection guidance changes the available page height in whole-page mode.
        // Wait for the resulting frame before converting PDF boxes to mouse coordinates.
        QVERIFY(!window->grabWindow().isNull());
        const auto start = selectionArea->mapToScene(
            QPointF((box["x"].toDouble() + box["width"].toDouble() * .2) * selectionArea->width(),
                    (box["y"].toDouble() + box["height"].toDouble() * .5) * selectionArea->height()));
        const auto end = selectionArea->mapToScene(
            QPointF((box["x"].toDouble() + box["width"].toDouble() * .7) * selectionArea->width(),
                    (box["y"].toDouble() + box["height"].toDouble() * .5) * selectionArea->height()));
        QVERIFY(window->contentItem()->contains(start));
        QVERIFY(window->contentItem()->contains(end));
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, start.toPoint());
        QTest::mouseMove(window, end.toPoint());
        // Re-rasterizing the same logical page must not cancel an active selection.
        pageImage->setProperty("renderWidth", pageImage->property("renderWidth").toInt() + 200);
        QTRY_COMPARE_WITH_TIMEOUT(pageImage->property("status").toInt(), 1, 30000);
        QVERIFY(selectionArea->property("pressed").toBool());
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, end.toPoint());
        QTRY_VERIFY(highlightDialog->property("opened").toBool());
        highlightNote->setProperty("text", "Selected by dragging over the original page");
        QVERIFY(click("saveHighlightButton"));
        QTRY_COMPARE(library.pageHighlights().size(), 2);
        QTRY_VERIFY(!highlightDialog->property("opened").toBool());
        QVERIFY(window->grabWindow().save(QCoreApplication::applicationDirPath() +
                                          "/pdf-highlight-verified.png"));
        window->resize(620, 540);
        QTRY_VERIFY(window->property("compact").toBool());
        QVERIFY(click("pdfTextViewButton"));
        QTRY_VERIFY(textDialog->property("opened").toBool());
        QVERIFY(textDialog->property("y").toReal() >= 0);
        QVERIFY(textDialog->property("y").toReal() + textDialog->property("height").toReal() <=
                window->height());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!textDialog->property("opened").toBool());
        QVERIFY(window->property("reading").toBool());
        QVERIFY(click("readAloudButton"));
        QTRY_VERIFY(speechDialog->property("opened").toBool());
        auto *sleepControl = findItem("speechSleepSelector");
        auto *speechScroll = findItem("readAloudScroll");
        QVERIFY(sleepControl);
        QVERIFY(speechScroll);
        auto *advanced = findItem("speechAdvancedButton");
        QVERIFY(advanced);
        if (!sleepControl->isVisible())
        {
            advanced->forceActiveFocus();
            QTest::keyClick(window, Qt::Key_Space);
        }
        QTRY_VERIFY(sleepControl->isVisible());
        QVERIFY(!window->grabWindow().isNull());
        sleepControl->forceActiveFocus();
        QTRY_VERIFY(sleepControl->mapRectToItem(speechScroll, sleepControl->boundingRect()).top() >= 0);
        QTRY_VERIFY(sleepControl->mapRectToItem(speechScroll, sleepControl->boundingRect()).bottom() <=
                    speechScroll->height() + 1);
        QVERIFY(window->grabWindow().save(QCoreApplication::applicationDirPath() +
                                          "/read-aloud-narrow-verified.png"));
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!speechDialog->property("opened").toBool());
        window->resize(1280, 860);
        QVERIFY(click("settingsButton"));
        QTRY_VERIFY(!window->property("reading").toBool());
        QTRY_COMPARE(window->property("page").toInt(), 3);
        QVERIFY(click("darkToggle"));
        QTRY_VERIFY(store.dark());
        QVERIFY(click("largeTextToggle"));
        QTRY_VERIFY(store.largeText());
        auto *interfaceLanguage = findItem("interfaceLanguageSelector");
        QVERIFY(interfaceLanguage);
        interfaceLanguage->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_End);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(store.language(), QString("vi"));
        QCOMPARE(interfaceLanguage->property("currentText").toString(), QString::fromUtf8("Tiếng Việt"));
        window->resize(620, 540);
        auto *restoreButton = findItem("restoreLibraryButton");
        auto *mainScroll = findItem("mainContentScroll");
        QVERIFY(restoreButton && mainScroll);
        restoreButton->forceActiveFocus();
        QTRY_VERIFY(restoreButton->mapRectToItem(mainScroll, restoreButton->boundingRect()).top() >= 0);
        QTRY_VERIFY(restoreButton->mapRectToItem(mainScroll, restoreButton->boundingRect()).bottom() <=
                    mainScroll->height() + 1);
        QTemporaryDir backupParent;
        QVERIFY(backupParent.isValid());
        backup.exportTo(backupParent.path());
        QTRY_VERIFY(backup.busy());
        auto *backupProgress = window->findChild<QObject *>("backupProgressDialog");
        QVERIFY(backupProgress);
        QTRY_VERIFY(backupProgress->property("visible").toBool());
        QVERIFY(window->grabWindow().save(QCoreApplication::applicationDirPath() +
                                          "/backup-progress-narrow.png"));
        QTRY_VERIFY_WITH_TIMEOUT(!backup.busy(), 60000);
        QTRY_VERIFY(!backup.resultPath().isEmpty() || !backup.error().isEmpty());
        QTRY_VERIFY(!backupProgress->property("visible").toBool());
        QVERIFY2(backup.error().isEmpty(), qPrintable(backup.error()));
        const auto backupPath = backup.resultPath();
        auto *backupPanel = findItem("backupPanel");
        QVERIFY(backupPanel);
        backupPanel->setProperty("restoreFolder", QUrl::fromLocalFile(backupPath));
        backupPanel->setProperty("preview", backup.inspect(backupPath));
        auto *restoreConfirmation = window->findChild<QObject *>("restoreConfirmation");
        QVERIFY(restoreConfirmation);
        QVERIFY(QMetaObject::invokeMethod(restoreConfirmation, "open"));
        QTRY_VERIFY(restoreConfirmation->property("opened").toBool());
        QVERIFY(
            window->grabWindow().save(QCoreApplication::applicationDirPath() + "/restore-review-narrow.png"));
        QVERIFY(click("prepareRestoreButton"));
        QTRY_VERIFY_WITH_TIMEOUT(!backup.busy(), 60000);
        QTRY_VERIFY(!backup.resultPath().isEmpty() || !backup.error().isEmpty());
        QTRY_VERIFY(!backupProgress->property("visible").toBool());
        QVERIFY2(backup.error().isEmpty(), qPrintable(backup.error()));
        QVERIFY(backup.pending());
        QVERIFY(!window->grabWindow().isNull());
        auto *cancelRestore = findItem("cancelPreparedRestoreButton");
        QVERIFY(cancelRestore);
        cancelRestore->forceActiveFocus();
        QTRY_VERIFY(cancelRestore->mapRectToItem(mainScroll, cancelRestore->boundingRect()).top() >= 0);
        QTRY_VERIFY(cancelRestore->mapRectToItem(mainScroll, cancelRestore->boundingRect()).bottom() <=
                    mainScroll->height() + 1);
        QVERIFY(window->grabWindow().save(QCoreApplication::applicationDirPath() +
                                          "/restore-prepared-narrow.png"));
        QVERIFY(click("cancelPreparedRestoreButton"));
        QVERIFY(!backup.pending());
        window->resize(1280, 860);
        QVERIFY(click("nav1"));
        QTRY_COMPARE(window->property("page").toInt(), 1);
        auto *languageFilter = findItem("bookLanguageFilter");
        auto *traditionFilter = findItem("bookTraditionFilter");
        QVERIFY(languageFilter);
        QVERIFY(traditionFilter);
        languageFilter->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Down);
        QTRY_COMPARE(window->property("bookLanguage").toString(), QString::fromUtf8("Tiếng Việt"));
        QVariant filtered;
        QVERIFY(QMetaObject::invokeMethod(window, "filteredBooks", Q_RETURN_ARG(QVariant, filtered)));
        QCOMPARE(filtered.toList().size(), 1);
        QCOMPARE(filtered.toList().first().toMap()["tradition"].toString(), QString("protestant"));
        auto *editionDialog = window->findChild<QObject *>("editionDialog");
        QVERIFY(editionDialog);
        window->setProperty("edition", filtered.toList().first());
        QVERIFY(QMetaObject::invokeMethod(editionDialog, "open"));
        QTRY_VERIFY(editionDialog->property("opened").toBool());
        QVERIFY(editionDialog->property("height").toReal() <= window->height());
        QVERIFY(window->grabWindow().save(QCoreApplication::applicationDirPath() +
                                          "/vietnamese-edition-dialog.png"));
        QVERIFY(QMetaObject::invokeMethod(editionDialog, "close"));
        QTRY_VERIFY(!editionDialog->property("opened").toBool());
        traditionFilter->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Down);
        QTRY_COMPARE(window->property("bookTradition").toString(), QString("catholic"));
        auto *emptyState = findItem("noMatchingBooks");
        QVERIFY(emptyState);
        QTRY_VERIFY(emptyState->isVisible());
        QVERIFY(click("nav0"));
        QVERIFY(QMetaObject::invokeMethod(window, "filteredBooks", Q_RETURN_ARG(QVariant, filtered)));
        QCOMPARE(filtered.toList().size(), library.books().size());
        QVERIFY(click("nav4"));
        QTRY_COMPARE(window->property("page").toInt(), 4);
        window->resize(620, 540);
        QTRY_VERIFY(window->property("compact").toBool());
        QTest::qWait(100); // Let the narrow layout finish its polish before sending pointer input.
        QVERIFY(click("addServiceButton"));
        auto *worshipPage = findItem("worshipPage");
        QVERIFY(worshipPage);
        QTRY_VERIFY(worshipPage->property("editorOpened").toBool());
        click("nav5");
        QCOMPARE(window->property("page").toInt(), 4); // A modal editor must block navigation.
        auto *nameInput = findItem("churchNameInput");
        auto *sourceInput = findItem("serviceSourceInput");
        QVERIFY(nameInput);
        QVERIFY(sourceInput);
        nameInput->setProperty("text", "Test parish");
        sourceInput->forceActiveFocus();
        auto *editorScroll = findItem("serviceEditorScroll");
        QVERIFY(editorScroll);
        auto *editorBar = findItem("serviceEditorBar");
        QVERIFY(editorBar);
        QTRY_VERIFY(editorBar->isVisible());
        QTRY_VERIFY(sourceInput->mapRectToItem(editorScroll, sourceInput->boundingRect()).top() >= 0);
        QTRY_VERIFY(sourceInput->mapRectToItem(editorScroll, sourceInput->boundingRect()).bottom() <=
                    editorScroll->height() + 1);
        sourceInput->setProperty("text", "Test parish bulletin");
        QVERIFY(click("saveServiceButton"));
        QTRY_COMPARE(worship.services().size(), 1);
        QCOMPARE(worship.services().first().toMap()["name"].toString(), QString("Test parish"));
        QVERIFY(click("nav5"));
        QTRY_COMPARE(window->property("page").toInt(), 5);
        window->resize(620, 680);
        QTRY_VERIFY(window->property("compact").toBool());
        QVERIFY(click("nav0"));
        QTRY_COMPARE(window->property("page").toInt(), 0);
        // Exercise actual A4 geometry, rather than inferring it from a scanned book.
        const auto a4Path = dir.filePath("A4 reading fixture.pdf");
        {
            QPdfWriter writer(a4Path);
            writer.setPageSize(QPageSize(QPageSize::A4));
            writer.setResolution(96);
            QPainter painter(&writer);
            painter.drawRect(0, 0, writer.width() - 1, writer.height() - 1);
            painter.drawText(30, 40, "A4 page: all four edges must remain visible.");
        }
        QFile a4(a4Path);
        QVERIFY(a4.open(QIODevice::ReadOnly));
        const auto a4Id =
            QString::fromLatin1(QCryptographicHash::hash(a4.readAll(), QCryptographicHash::Sha256).toHex());
        a4.close();
        QVERIFY(library.importPdf(QUrl::fromLocalFile(a4Path).toString()));
        QVERIFY(QMetaObject::invokeMethod(window, "openBook", Q_RETURN_ARG(QVariant, opened),
                                          Q_ARG(QVariant, QVariant(a4Id))));
        QVERIFY(opened.toBool());
        store.setReaderFit("page");
        for (const QSize size : {QSize(1920, 1080), QSize(1280, 800)})
        {
            window->resize(size);
            QVERIFY(!window->grabWindow().isNull());
            QTRY_COMPARE_WITH_TIMEOUT(pageImage->property("status").toInt(), 1, 30000);
            QTRY_VERIFY(qAbs(pageImage->height() / pageImage->width() - 297. / 210.) < .01);
            QTRY_VERIFY(pageImage->width() <= pdfViewport->width());
            QTRY_VERIFY(pageImage->height() <= pdfViewport->height());
            QTRY_VERIFY_WITH_TIMEOUT(pageImage->property("sourceSize").toSize().width() >=
                                         qRound(pageImage->width() * window->devicePixelRatio()) - 1,
                                     30000);
            QVERIFY(window->grabWindow().save(QCoreApplication::applicationDirPath() + "/a4-fit-" +
                                              QString::number(size.width()) + ".png"));
        }
        // Artwork is a real bundled museum file; inspect the complete panel and
        // retain keyboard access to fixed controls at the minimum window size.
        window->setProperty("reading", false);
        QVERIFY(click("nav5"));
        window->resize(620, 540);
        auto *saintSearch = findItem("saintSearchInput");
        QVERIFY(saintSearch);
        saintSearch->setProperty("text", QString::fromUtf8("Biển Đức"));
        auto *discoverBenedict = findItem("saintDiscover_benedict-nursia");
        QTRY_VERIFY((discoverBenedict = findItem("saintDiscover_benedict-nursia")) != nullptr);
        discoverBenedict->forceActiveFocus();
        QTRY_VERIFY(discoverBenedict->mapToScene(QPointF()).y() + discoverBenedict->height() <=
                    window->height());
        QVERIFY(click("saintDiscover_benedict-nursia"));
        auto *artworkButton = findItem("saintArtworkButton");
        QVERIFY(artworkButton);
        artworkButton->forceActiveFocus();
        QVERIFY(click("saintArtworkButton"));
        auto *artImage = findItem("saintArtImage");
        auto *artViewport = findItem("saintArtViewport");
        QVERIFY(artImage);
        QVERIFY(artViewport);
        QTRY_COMPARE_WITH_TIMEOUT(artImage->property("status").toInt(), 1, 15000);
        QTRY_VERIFY(artImage->height() <= artViewport->height() + 1);
        QTRY_VERIFY(artImage->width() <= artViewport->width() + 1);
        QVERIFY(qAbs(artImage->height() / artImage->width() - 2400. / 857.) < .01);
        QVERIFY(
            window->grabWindow().save(QCoreApplication::applicationDirPath() + "/saint-art-fit-narrow.png"));
        const auto fittedHeight = artImage->height();
        QVERIFY(click("saintArtZoomIn"));
        QTRY_VERIFY(artImage->height() > fittedHeight);
        artViewport->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Down);
        QTRY_VERIFY(artViewport->property("contentY").toReal() > 0);
        QTest::keyClick(window, Qt::Key_0, Qt::ControlModifier);
        QTRY_VERIFY(qAbs(artImage->height() - fittedHeight) < 1);
        QTRY_COMPARE(artViewport->property("contentY").toReal(), 0.);
        QVERIFY(click("saintArtDetails"));
        QTest::keyClick(window, Qt::Key_Escape);
        QVERIFY(artImage->isVisible());
        QTest::keyClick(window, Qt::Key_Escape);
        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join('\n')));
    }
};
QTEST_MAIN(UiTest)
#include "ui_test.moc"
