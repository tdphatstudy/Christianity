# Read aloud and reading navigation — 16 November 2026

Update 29 November: whole-page reading continues to the following pages by default
(a checkbox turns this off; selections and edited copies stop at their end). The
sleep timer carries across pages. The voice dialog shows voice buttons, a sample
and three paces; fine speed, volume, timer, text review and rights are under "More
options". Current voices are in [curated voices](curated-voices.md). Where the text
below differs, this note applies.

## Available flows

- **Listen** opens voice, speed, volume and sleep-timer controls for the current PDF page. Playback continues through the page's sentence-sized segments. It does not automatically turn to the next page.
- **Text view → Listen to selection** reads only the selected passage. The highlight editor also offers **Listen to passage** without requiring a saved highlight.
- During playback, the reader shows the current passage, its position, previous/next passage, pause/resume, stop and settings. Voice changes require stopping playback; speed and volume can change while listening. Closing settings keeps the player accessible in the reader. Navigating to another page/book or leaving the reader stops playback and cancels queued work.
- Sleep timers offer 5/15/30 minutes. Pausing does not extend the deadline; skipping a passage preserves its remaining time. Normal completion stops playback. Rate, volume and matching-language voice preferences survive restart.
- **Bookmark** toggles the current PDF page. Saved pages survive restart, belong to the exact book ID, and appear in reading notes and the navigation dialog.
- **Contents & saved pages** searches embedded PDF outline titles and saved books, displays hierarchy and navigates to PDF destinations. The list virtualizes rows rather than constructing all chapter buttons. Editions without an outline show an explicit fallback to text search/page numbers. Traversal is bounded to 2,000 displayed entries, 4,000 visited nodes and nine levels, with cycle protection.

## Speech library and voices

The adapter uses [Qt TextToSpeech](https://doc.qt.io/qt-6/qtexttospeech.html). Windows uses the SAPI backend, macOS selects Darwin, and Linux selects an installed speechd/flite backend. Only Windows has been verified here. An independent Piper CLI now provides bundled offline VIVOS Vietnamese and LJSpeech English neural models alongside system voices. See [current voice packs and conditions](reader-fit-neural-content.md). No cloud TTS account is used; the interface language is independent of the book and voice language.

When no matching voice is installed, the app does not silently read Vietnamese using an English voice. The user can install a compatible voice and restart, or explicitly choose another installed voice with the mismatch notice visible. Windows voices exposed through other APIs, such as OneCore-only voices, may not be available through SAPI. Pronunciation quality and human listening acceptance remain to be evaluated.

Earlier SAPI-only captures displayed Microsoft Zira and no matching Vietnamese voice. That state is superseded by the bundled Vietnamese neural model; three VIVOS speaker profiles are selectable.

Image-only pages need OCR. Common extraction noise is filtered in a separate narration copy. Remaining OCR wording can be corrected in the reading preview; this is not an OCR engine. Speech is limited to the current page or selected passage, with a 200,000-code-unit input bound and chunks up to 700 UTF-16 units. Sentence and grapheme boundaries protect Vietnamese accents and supplementary characters. Document text is escaped for the SAPI backend's XML wrapper; it is not treated as speech markup.

## Build and packaging

Qt TextToSpeech requires Qt Multimedia. On this workstation the matching official 6.11.2 add-ons are installed only in `.tools/qt-speech` with `scripts/fetch_qt_speech.py`; package SHA-256 values are pinned in the script. CMake discovers this overlay without modifying another project's SDK. Other platforms should install matching Qt modules through their normal SDK.

Windows packaging creates a project-local deployment view in `.tools/qt-deploy`, with matching Qt DLLs and a private qtpaths configuration. This allows windeployqt to resolve the add-on modules without editing the base SDK. The portable app receives the speech/Multimedia DLLs, native SAPI plugin, source manifests and license texts. The mock speech plugin is confined to the build/test directory. Neural WAV playback uses the bundled official Qt FFmpeg backend and matching dynamic libraries; native SAPI synthesis remains available separately.

## Evidence and limits

`speech_test` checks Unicode segmentation and offsets, input escaping, missing-engine handling, pause/resume, cancellation, explicit language mismatch choices, rate/volume preferences and timer options using Qt's official mock backend. A separate Windows SAPI integration test verifies the native backend name and synthesizes nonzero PCM audio to `build/windows/native-read-aloud.wav` without playing it to the speakers. This proves synthesis, not human listening quality.

The GUI test uses Qt events directed to an offscreen window: it bookmarks a page, opens contents and voice settings, starts/pauses/resumes playback, changes pages and verifies cancellation. At 620×540, keyboard focus scrolls the sleep selector into view. It also checks failed book opening leaves the original book/page intact. The real Vietnamese PDF supplies outline destinations; bookmark persistence is tested across store instances.

Remaining work includes continuous reading across pages, configurable pronunciation, higher-quality voice coverage, observed accessibility/listening tasks and native macOS/Linux verification. These additions do not establish that the broader product is production-complete.
