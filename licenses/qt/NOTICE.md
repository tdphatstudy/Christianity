# Qt speech runtime

Lumen uses dynamically linked Qt TextToSpeech and Qt Multimedia 6.11.2, copyright The Qt Company Ltd. and contributors. Their original license texts accompany this notice. The matching Qt packages are recorded with checksums in `qt-speech-source.json` in the containing licenses directory.

Matching source:

- https://github.com/qt/qtspeech/tree/v6.11.2
- https://github.com/qt/qtmultimedia/tree/v6.11.2

These remain separate shared libraries. Lumen's source and CMake files describe their linkage. The Windows distribution uses the native SAPI speech plugin; the Qt mock plugin is only used for automated tests and is not included in the portable application.
