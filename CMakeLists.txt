cmake_minimum_required(VERSION 3.24)
project(Lumen VERSION 0.3.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(WIN32 AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.tools/qt-speech/lib/cmake/Qt6TextToSpeech")
    list(APPEND QT_ADDITIONAL_PACKAGES_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/.tools/qt-speech")
endif()
find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2 Sql Concurrent)
find_package(Qt6 REQUIRED COMPONENTS TextToSpeech Multimedia)
option(LUMEN_ENABLE_LEGACY_AUDIO "Build the legacy text-sample audio API" OFF)
qt_standard_project_setup()

add_library(lumen_core STATIC
    src/AppStore.cpp src/AppStore.h
    src/LibraryStore.cpp src/LibraryStore.h src/PdfRuntime.h
    src/LibraryAnnotations.cpp src/PdfSelection.cpp src/PdfSelection.h
    src/LibraryReadingTools.cpp src/SpeechController.cpp src/SpeechController.h
    src/SpeechText.cpp src/SpeechText.h
    src/PiperEngine.cpp src/PiperEngine.h
    src/BackupArchive.cpp src/BackupArchive.h src/BackupArchive_p.h src/BackupInstaller.cpp
    src/BackupController.cpp src/BackupController.h
    src/FaithContent.cpp src/FaithContent.h src/RosaryController.cpp src/RosaryController.h
    src/WorshipStore.cpp src/WorshipStore.h)
target_include_directories(lumen_core PUBLIC src PRIVATE .tools/pdfium/include)
target_link_libraries(lumen_core PUBLIC Qt6::Sql Qt6::Gui Qt6::Concurrent Qt6::TextToSpeech Qt6::Multimedia)
if(LUMEN_ENABLE_LEGACY_AUDIO AND Qt6Multimedia_FOUND)
    target_link_libraries(lumen_core PUBLIC Qt6::Multimedia)
    target_compile_definitions(lumen_core PUBLIC LUMEN_MULTIMEDIA=1)
endif()

set(LUMEN_QML qml/Main.qml qml/LLabel.qml qml/LTextArea.qml qml/LButton.qml qml/LField.qml qml/LCombo.qml qml/LCheck.qml qml/GlassPanel.qml
    qml/GlassToggle.qml qml/BookCover.qml qml/I18n.js qml/SaintsPage.qml qml/WorshipPage.qml qml/ReaderPage.qml qml/JourneyCard.qml
    qml/PdfHighlights.qml qml/HighlightCard.qml qml/LDialog.qml qml/LSlider.qml qml/ReadAloudPanel.qml qml/ReadingNavigator.qml qml/BackupPanel.qml qml/RosaryPage.qml qml/SaintArtViewer.qml)
file(GLOB_RECURSE LUMEN_ASSETS CONFIGURE_DEPENDS assets/*.svg assets/*.jpg)

qt_add_executable(lumen src/main.cpp)
qt_add_qml_module(lumen URI Lumen VERSION 1.0 QML_FILES ${LUMEN_QML})
qt_add_resources(lumen content PREFIX "/" BASE "${CMAKE_SOURCE_DIR}"
    FILES content/starter.json content/saints.json content/rosary.json ${LUMEN_ASSETS})
target_link_libraries(lumen PRIVATE lumen_core Qt6::Quick Qt6::QuickControls2)
add_custom_target(lumen_runtime ALL
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/.tools/pdfium/bin/pdfium.dll" "$<TARGET_FILE_DIR:lumen>/pdfium.dll"
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:lumen>/books"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/content/books" "$<TARGET_FILE_DIR:lumen>/books")
add_dependencies(lumen lumen_runtime)
if(WIN32 AND EXISTS "${CMAKE_SOURCE_DIR}/.tools/qt-speech/bin/Qt6TextToSpeech.dll")
    add_custom_command(TARGET lumen_runtime POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/.tools/qt-speech/bin/Qt6TextToSpeech.dll" "$<TARGET_FILE_DIR:lumen>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/.tools/qt-speech/bin/Qt6Multimedia.dll" "$<TARGET_FILE_DIR:lumen>"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/.tools/qt-speech/plugins/texttospeech" "$<TARGET_FILE_DIR:lumen>/texttospeech"
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:lumen>/multimedia"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/.tools/qt-speech/plugins/multimedia/windowsmediaplugin.dll" "$<TARGET_FILE_DIR:lumen>/multimedia")
endif()
if(WIN32 AND EXISTS "${CMAKE_SOURCE_DIR}/.tools/qt-speech/plugins/multimedia/ffmpegmediaplugin.dll")
    add_custom_command(TARGET lumen_runtime POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/.tools/qt-speech/plugins/multimedia/ffmpegmediaplugin.dll" "$<TARGET_FILE_DIR:lumen>/multimedia")
    foreach(codec avcodec-61 avformat-61 avutil-59 swresample-5 swscale-8)
        add_custom_command(TARGET lumen_runtime POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/.tools/qt-speech/bin/${codec}.dll" "$<TARGET_FILE_DIR:lumen>")
    endforeach()
endif()
if(EXISTS "${CMAKE_SOURCE_DIR}/.tools/neural/voices/manifest.json")
    add_custom_command(TARGET lumen_runtime POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/.tools/neural/piper" "$<TARGET_FILE_DIR:lumen>/speech/piper"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/.tools/neural/voices" "$<TARGET_FILE_DIR:lumen>/speech/voices")
endif()
if(EXISTS "${CMAKE_SOURCE_DIR}/.tools/neural/modern/python/python.exe")
    add_custom_command(TARGET lumen_runtime POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/.tools/neural/modern" "$<TARGET_FILE_DIR:lumen>/speech/modern"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/scripts/local_speech_worker.py" "$<TARGET_FILE_DIR:lumen>/speech/modern/worker.py"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/scripts/speech_prosody.py" "$<TARGET_FILE_DIR:lumen>/speech/modern/speech_prosody.py")
endif()
install(TARGETS lumen BUNDLE DESTINATION . RUNTIME DESTINATION bin)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(store_test tests/store_test.cpp)
    target_link_libraries(store_test PRIVATE lumen_core Qt6::Test)
    qt_add_resources(store_test test_content PREFIX "/" FILES content/starter.json)
    add_test(NAME reading_and_persistence COMMAND store_test)

    qt_add_executable(library_test tests/library_test.cpp)
    target_link_libraries(library_test PRIVATE lumen_core Qt6::Test)
    add_test(NAME pdf_library COMMAND library_test)
    add_dependencies(library_test lumen_runtime)

    qt_add_executable(annotations_test tests/annotations_test.cpp)
    target_link_libraries(annotations_test PRIVATE lumen_core Qt6::Test)
    add_test(NAME pdf_annotations COMMAND annotations_test -o "${CMAKE_CURRENT_BINARY_DIR}/annotation-test-results.txt,txt")
    add_dependencies(annotations_test lumen_runtime)

    qt_add_executable(speech_test tests/speech_test.cpp)
    target_link_libraries(speech_test PRIVATE lumen_core Qt6::Test Qt6::Multimedia)
    add_test(NAME read_aloud COMMAND speech_test -o "${CMAKE_CURRENT_BINARY_DIR}/speech-test-results.txt,txt")
    add_dependencies(speech_test lumen_runtime)

    qt_add_executable(community_test tests/community_test.cpp)
    target_link_libraries(community_test PRIVATE lumen_core Qt6::Test)
    qt_add_resources(community_test saints_content PREFIX "/" FILES content/saints.json content/saint-artwork.json ${LUMEN_ASSETS})
    add_test(NAME community_content_and_worship COMMAND community_test)

    qt_add_executable(ui_test tests/ui_test.cpp)
    qt_add_executable(rosary_test tests/rosary_test.cpp)
    target_link_libraries(rosary_test PRIVATE lumen_core Qt6::Test)
    qt_add_resources(rosary_test rosary_content PREFIX "/" FILES content/rosary.json)
    add_test(NAME guided_rosary COMMAND rosary_test -o "${CMAKE_CURRENT_BINARY_DIR}/rosary-test-results.txt,txt")
    qt_add_executable(backup_test tests/backup_test.cpp)
    target_link_libraries(backup_test PRIVATE lumen_core Qt6::Test)
    qt_add_resources(backup_test backup_content PREFIX "/" FILES content/starter.json content/saints.json)
    add_dependencies(backup_test lumen lumen_runtime)
    target_compile_definitions(backup_test PRIVATE LUMEN_TEST_APP_PATH="$<TARGET_FILE:lumen>")
    add_test(NAME library_backup_restore COMMAND backup_test -o "${CMAKE_CURRENT_BINARY_DIR}/backup-test-results.txt,txt")
    target_link_libraries(ui_test PRIVATE lumen_core Qt6::Test Qt6::Quick Qt6::QuickControls2)
    qt_add_resources(ui_test ui_files PREFIX "/Lumen" FILES ${LUMEN_QML})
    qt_add_resources(ui_test ui_content PREFIX "/" BASE "${CMAKE_SOURCE_DIR}"
        FILES content/starter.json content/saints.json content/rosary.json ${LUMEN_ASSETS})
    add_test(NAME ui_navigation_reader_theme COMMAND ui_test -o "${CMAKE_CURRENT_BINARY_DIR}/ui-test-results.txt,txt")
    add_dependencies(ui_test lumen_runtime)
    set(LUMEN_UI_TEST_ENV "QT_QUICK_BACKEND=software;QT_QPA_PLATFORM=offscreen;QT_SCALE_FACTOR=1.25")
    if(WIN32)
        list(APPEND LUMEN_UI_TEST_ENV "QT_QPA_FONTDIR=$ENV{WINDIR}/Fonts")
    endif()
    set_tests_properties(ui_navigation_reader_theme PROPERTIES ENVIRONMENT "${LUMEN_UI_TEST_ENV}")
endif()
