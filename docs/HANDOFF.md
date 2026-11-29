# Lumen — implementation handoff, updated 18 November 2026

## START HERE — 29 November: Korva voices and UX pass complete

This section supersedes everything below, including statements that Supertonic or
VIVOS is the Vietnamese narrator, or that Vietnamese prayer text is missing.

### Request and decisions

- Improve UI/UX for end users and make speech human rather than robotic.
- Voice work follows BuddhistChain (KorvaTTS); VieNeu-TTS was not downloaded.
- Vietnamese Catholic prayers approved with source and "awaiting review" label.
- The user listened to the Korva samples and answered "Đạt, làm tiếp UI".

### Done

- Speech: see [curated voices](curated-voices.md). `PiperEngine` queue, look-ahead,
  cache and warm-up; `SpeechController` `voiceChoices`, `continueWith`,
  `setUpcoming`, `timedOut`; verse numbers are not spoken.
- Listening dialog simplified; whole pages continue automatically.
- Rosary: Vietnamese wording, optional Fatima prayer, read-along
  (`RosaryController` `spoken`/`upcoming`), progress bar.
- Home tiles (`JourneyCard.qml`; the saved `journey` preference is now unused),
  Vietnamese daily prayer (`LibraryStore::quoteIn`), recent/preferred books.
- Left-aligned sidebar, one-row library filters, reader page field with zoom under
  Tools, notes empty state, drawn book-cover cross, gear icon.

### Evidence, 29 November

- All 8 CTest groups passed (`build/windows/ctest-korva-ux.log`).
- `dist/Lumen` repackaged (about 1.4 GB); its executable matches
  `build/windows/lumen.exe`, SHA-256 begins `24369A38`. Native captures with a
  Windows-only PATH exited 0 and logged no QML errors.
- Packaged Korva synthesis on an idle machine: 7.8 s first passage with model load,
  then 2.9-4.8 s for 7-12 s of audio.
- Before/after screenshots: `build/windows/ui-before-20261128/`,
  `build/windows/ui-after-20261129/`; samples: `build/windows/voice-samples/`.

### Open

- Pastoral review of the Vietnamese prayer wording.
- Saints and worship pages received no redesign; no observed end-user session or
  screen-reader review.
- Korva fetch script download path (without `--from`) never run; PhoAudiobook terms
  and the earlier Piper/eSpeak licensing questions block public release.
- `speech_prosody.py` has no standalone unit test.
- Other interface languages still show English for newer screens.
- This work is on branch `feat/natural-voices-and-ux`, proposed for `main` through
  a pull request.

## Earlier — 28 November: reading rhythm and voice preview

User asked to keep improving UX and robotic narration. SpeechController now groups
sentences within each paragraph (max 700 chars, exact offsets) and offers a bounded
preview with a separate completion lifecycle. ReadAloudPanel has a sample button,
pace presets and an always-visible scrollbar; Escape/close stops active preview.
Compact ReaderPage hides zoom/note actions until Tools is expanded.

Speech tests passed 11 lifecycle/functional cases (11.12 seconds). The final GUI
run, including preview/stop/Escape/reopen/full-read, passed in 30.48 seconds.
Logs: `ctest-reading-rhythm.log`, `ctest-reading-preview-close.log`; images:
`reading-rhythm-native.png`. The final native VI 620×540 large-text/dark screenshot
was inspected and has no QML errors. Native capture used Windows-only PATH.
Packaged Piper generated a non-silent 7.28-second 16 kHz Vietnamese WAV without playing
audio; receipt `reading-rhythm-packaged-synthesis.json`. The optional test-executable
copy into dist was blocked by tool policy; direct packaged synthesis was used instead.
Do not claim portable Qt sequential playback was rerun this time. The pre-existing
synthetic mouse-outside-window warning still appears in the GUI log.

Dist now matches executable hash
`368986967FDC024CD07E768EE4F7F4F781D6B4B6CC13D66552FF33B9E518819F`.
All build/test/capture sessions for this work are complete; no process to resume.
Source changes are local and not committed/pushed. The GitHub repository was
initialized on 21 November at main commit 24ad7dd; remote origin is HTTPS. No automatic
push was performed for the current improvement request.

Important: the VIVOS x_low voice model has not changed. Do not claim natural/human
pronunciation is solved. A better Vietnamese model/runtime is the next major
speech work: the older VAIS1000 snapshot has Lessac-base licensing questions; the
current upstream retraining requires Piper 1.5+. Research and validate an independent
modern runtime and model in a separate directory before replacing the working
bundle. Keep offline operation and model/runtime license/source receipts. See
`docs/reading-rhythm.md`. The broader production goal remains incomplete.

## Update — 18 November: guided Rosary implemented and packaged

This update supersedes the older research-only status below. `RosaryController`,
`RosaryPage.qml`, `content/rosary.json` and Rosary icons now exist. There is a new
page6 navigation entry, bounded 74-step sequence, twenty bilingual mystery labels
and original reflection prompts, English prayer words transcribed from the bundled
1888 book, separate saved progress for each set, reset confirmation and source-book
links. Rosary settings are included in backup validation and round-trip coverage.
See `docs/guided-rosary.md` for exact behavior and content limitations.

The eight-group CTest run passed in 170.03 seconds. Narrow visual review then led
to fixed Rosary controls above a separate reading viewport; the affected GUI
scenario passed again in 32.19 seconds, including source-book navigation to PDF46.
The first portable package passed all seven Rosary lifecycle/functional cases
without an SDK in PATH. Its native capture exposed an initially blank mystery
selector, so do not treat that first capture as accepted UI.

The selector now explicitly synchronizes after model/count readiness, with a GUI
assertion for its initial index/text. Selecting the already-suggested group also
saves the explicit choice. The final affected Rosary and GUI groups passed in
36.44 seconds (`ctest-rosary-final.log`); the GUI group itself took 32.28 seconds.
Final portable Rosary tests passed eight lifecycle/functional cases with no skips
in 1.14 seconds (`rosary-portable-results.txt`). Temporary test binaries were removed.
The native dark Vietnamese capture exited 0 with Windows-only PATH and no QML
errors; it was visually reviewed and the selector correctly shows Năm sự Mừng.
`build/windows/rosary-native-portable.png` is the final reviewed image.

Dist is now repackaged with these fixes. Final app SHA-256:
`2A092AD9D8C85471178784DA90F90570558AA8BD2842D678BE9230C0734C79CB`.
Launch remains `./Start-Lumen.ps1`; choose Cùng đọc Mân Côi. No live process/session
remains from this work. Sessions 50376, 19772, 54754 also completed successfully.

New tests: `tests/rosary_test.cpp`; the GUI scenario exercises actual narrow
Vietnamese next/back/reset/keyboard set-selection actions; full backup fixture has
Rosary positions. Older sessions 82830, 17592, 69372 and 49110 are completed.

The remaining sections describe the 17 November baseline. Their research-only
Rosary status and earlier executable hashes are historical, superseded above.
Next meaningful work is approved Vietnamese prayer content, broader guided
devotions/reading plans and the outstanding production gaps in the capability
report; do not reimplement this completed Rosary utility or claim the full goal
finished.

## Start here

Continue in `C:/Users/tdpha/Documents/personal/Christianity`, Windows PowerShell.
Read this file, `docs/current-capabilities.md`, `docs/product-audit-2026-11.md`,
and current source before changing anything. The broad thread goal remains active
and incomplete. Retrieve it with `get_goal` if needed. Do not narrow it to the
features already implemented or mark it production-complete.

The user requested this handoff because the conversation context was getting long.
No new thread or worktree was created. The preceding completed turn made concrete
progress: final backup validation, portable proof, documentation and packaging.
The next turn began Rosary research only; **no Rosary implementation exists yet**.

## User intent and constraints

Build a polished, practical C++20 / Qt 6 cross-platform faith companion, initially
Catholic, with clearly identified content from other Christian traditions. The user
has repeatedly rejected thin sample content, generic styling, poor responsive UX,
missing icons and untested features. They want real books, saints, practical
utilities for different user groups, reading/highlights/notes and natural speech.
Research, rights/source records, professional architecture and meaningful tests
are part of the goal. Original scope includes nine UI languages, offline operation,
no mandatory account, no ads/tracking, and eventual Windows/macOS/Linux releases.

Latest specific requests: fit a complete A4 page without scrolling on a large
screen, more books and saints, remove extraction noise from narration, offer more
natural voices. Implementations below address these, with explicit limitations.

The user previously asked to stop controlling their PC. Do not use CUA, mouse or
keyboard desktop automation. Existing QA uses Qt-owned offscreen tests or hidden
capture processes that do not request activation. No audible test playback.
Do not message external people. Do not spawn agents unless explicitly authorized
by the user or applicable repository/skill instructions. No commits were requested;
most repository files are still untracked. Preserve work.

## Current application

- CMake, Qt Quick/QML, Qt SQL/SQLite, Qt Multimedia, Qt TextToSpeech, dynamic PDFium.
- Slate/warm/light/dark styling, own SVG logo and icon set, shared buttons, fields,
  combos, toggles, dialogs and glass panels. Responsive sidebar/compact navigation.
- Home reading shelf, PDF library, personal notes, church schedules, saints, settings.
- Eight complete PDF editions, 8,026 pages, catalog `content/books/sources.json`:
  Manual of Prayers 1888; Imitation of Christ 1888; BCP 1892 (Anglican);
  Orthodox Hapgood 1906; WEB Protestant; Biblica Open Vietnamese 2015 (Protestant);
  Douay–Rheims 1899; WEB Catholic book order. Edition/tradition/rights are explicit.
  Historical texts are not labeled currently approved liturgical editions.
- Ten EN/VI saints profiles with primary sources. Three cleared portraits; seven
  explicitly credited typographic monograms. Not an exhaustive saint calendar.
- Original-page PDF reader/import/dedup/search/resume, virtualized outline, saved
  pages, notes and exact-edition coordinate highlights. Checks PDF SHA on reopening.
- Whole-page fit is default and persisted; Ctrl+0 page, Ctrl+2 width. Secondary
  tools/search collapsed, focus mode hides navigation/header. Raster uses DPI.
- Same-page raster refresh no longer disables active text selection:
  `ReaderPage.qml` readyPageKey/requestedPageKey and `LibraryStore::refreshPageAspect`.
- Narration uses a separate editable normalized/cleaned text copy. Removes control,
  replacement and punctuation-only noise, page-number lines and reference markers;
  preserves original PDF/text offsets. Heuristic, not OCR correction; meaningful
  standalone numbers may be omitted. User can review/edit before speaking.
- Qt system voices plus independent offline Piper CLI: three Vietnamese VIVOS
  speaker choices (one 65-speaker x_low model), one English LJSpeech model. Queue,
  rate, volume, pause/stop, sleep and saved per-locale voice. Human pronunciation
  acceptance remains outstanding; VIVOS emits some missing-tone-phoneme warnings.
- FFmpeg backend fixes sequential WAV completion stalls in Windows Media Foundation.
- User-entered weekly worship schedules retain source and verified date; no fake
  live parish/mass-time feed. Validates dates/traditions and preserves damaged JSON.
- UI imported metadata uses plain-text wrappers `LLabel.qml`/`LTextArea.qml` to avoid
  HTML resource interpretation. External source links allow HTTP(S) only.
- Nine locale IDs recognized, system fallback and manual choice persisted. New
  screens mainly EN/VI; full nine-language translation and Qt Linguist migration
  are incomplete. Do not claim all nine flows translated.

## Full-library backup just completed

Implementation: `src/BackupArchive*`, `BackupInstaller.cpp`, `BackupController*`,
`qml/BackupPanel.qml`; startup integration in `main.cpp`; `tests/backup_test.cpp`.
See `docs/library-backup-and-recovery.md` and `docs/review-backup-2026-11-17.md`.

Versioned folder archive contains PDFs, both databases as logical known-table rows,
PDF/text notes/highlights/bookmarks/progress, registered audio, worship schedules,
and typed whitelisted preferences. SHA-256 asset hashes and metadata receipt,
bounded sizes/rows, restricted child paths, symlink/junction rejection, fresh static
SQL schema with bound values. No arbitrary SQL import. Export staging is published
only on success; cancellation/errors never publish a partial library.

Restore validates and prepares a stage while leaving active data untouched. Next
launch acquires session lock before stores, applies a journaled replacement, retains
old managed data, rolls back interrupted moving phase. Durable committed/rolled-back
states only clean up; request is removed before journal to prevent replay. Corrupt
pending requests can be quarantined safely at startup. Backup is **unencrypted**,
explicit in UI. Recovery-copy undo/prune UI, encryption, huge-library startup UX,
removable-drive interruption and non-Windows restore validation remain open.

## Verified evidence and current package

- Broad seven-group CTest run passed in 161.36 seconds before final backup fixes.
- Final backup run: 24 passed, zero failed, one skipped, 55.17 seconds. The skip
  was restricted environment denial of NTFS junction creation, not code acceptance.
  `build/windows/backup-test-results.txt`.
- Separate native junction rejection test: 3 lifecycle/case passes, no skips,
  10.45 seconds, `backup-native-junction-results.txt`.
- Latest GUI run: 3 lifecycle/case passes, 26.47 seconds, `ui-test-results.txt`.
  Covers real narrow-window restore review/prepare/cancel, selection while raster
  refresh occurs, source-link gate and language selector keyboard interaction.
- Final portable backup round trip/re-export passed with PATH Windows-only:
  3 lifecycle/case passes, zero skips, 24.93 seconds, `backup-portable-results.txt`.
  Test-only exe/Qt6Test.dll were removed from dist afterward.
- Speech: nine-case group passed; real Vietnamese WAV synthesis and muted sequential
  neural playback, including portable directory with no SDK in PATH. Human listening
  quality is not established by a playable WAV.
- A4 fit checked at 1920×1080 and 1280×800, large text/dark mode, full edges and raster
  resolution. `a4-fit-1920.png`, `a4-fit-1280.png` are owned generated A4 fixtures.
- `dist/Lumen/Lumen.exe` freshly repackaged from final source; SHA-256 matches
  `build/windows/lumen.exe`: E9A81CF0A1369800F0C2E56048264001C6E04D6182993F1465003E5294CD2791.
- Final actual-book native capture: `build/windows/reader-final-native.png`, exit0,
  Windows-only PATH; visually reviewed, whole historical page fits. Log has DirectWrite
  warnings for legacy bitmap fonts, no QML/missing-DLL error; do not claim no warnings.
- Native VI enlarged-text 620×540 settings capture exit0, no QML errors:
  `backup-settings-native-vi.png`. Static capture shows scrollable backup description,
  buttons below viewport; button reachability evidence comes from GUI tests.
- No confirmed live build/test session remains. Do not poll old handles 72093, 7549,
  or 19513: terminal/missing handles already verified. No restart solely for timeout.

Launch from repository: `./Start-Lumen.ps1`. Runtime is self-contained in dist;
only development reuses sibling Qt SDK, not runtime dependency on sibling app.

## Build tools

PowerShell:

```powershell
$toolRoot='C:/Users/tdpha/Documents/personal/devfusion-native/.tools'
$env:PATH="$toolRoot/Qt/bin;$toolRoot/Qt/Tools/mingw1310_64/bin;$env:PATH"
& "$toolRoot/python/cmake/data/bin/cmake.exe" --build build/windows --parallel 3
& "$toolRoot/python/cmake/data/bin/ctest.exe" --test-dir build/windows --output-on-failure --timeout 180
& ./scripts/package-windows.ps1 -QtRoot "$toolRoot/Qt"
```

Qt 6.11.2 / MinGW13.1. Speech/multimedia overlay `.tools/qt-speech`; base SDK not
modified. PDFium `.tools/pdfium`. Piper `.tools/neural`; portable `speech/`.
Real Python: `C:/Users/tdpha/.pyenv/pyenv-win/versions/3.11.0/python.exe` (bare
python broken). Pillow available, reportlab absent. clang-format:
`.tools/format/clang_format/data/bin/clang-format.exe -i ...`; SDK qmlformat.
Build silence can last minutes: retain/poll the same exec session until terminal.
For docs prefer apply_patch/literal here-strings: PowerShell double-quoted Markdown
backticks can introduce control characters. Do not destructively clean build/dist.

## Content and release restrictions

- VIVOS model/data CC BY-NC-SA4 personal/noncommercial condition displayed and bundled.
- Separate Piper runtime includes GPL/eSpeak dependency notices/source snapshots, but
  upstream moving phonemize branch means exact binary/source correspondence unresolved.
  Local testing package is not cleared for public/commercial release.
- Dynamic Qt FFmpeg runtime self-reports 7.1.5 (upstream SBOM says7.1.3); actual
  matching source/license receipts in licenses/ffmpeg. Retain these when packaging.
- Vinh Catholic prayer book1932 is a researched candidate, **not bundled**. Commons
  PD-Vietnam/PD-1996; CDN429. Institutional PDF bytes differ from Commons SHA1 and
  many pages image-only or damaged OCR. `scripts/fetch_vietnamese_prayer_book.py`
  refuses mismatch. `build/windows/vinh-source-candidate.pdf` is QA only.
- Candidate portraits Benedict/Sano and ThereseNun weren't downloaded (HTTP429),
  so retain monograms rather than claim artwork present.

## Next concrete work: guided Rosary (research only so far)

Already told user next phase will add practical Rosary guidance with saved progress.
Need inspect current architecture and design before implementing. Prefer a focused
controller/model and separate QML page, not more logic in huge Main.qml. Integrate
progress into backup schema/settings deliberately; don't silently omit new userdata.
Provide actual useful steps, mystery selection, clear progress, back/next/reset and
reopen, accessible keyboard interaction and narrow-window layout. Do not substitute
another introductory sample paragraph for the utility. Avoid copying copyrighted
modern translations or implying project-authored translations are official prayers.
Use cleared prayer text from existing PD editions or independently verified rights;
include clear language/source/edition labels. Research complete prayer words before
claiming a self-contained Rosary is available in Vietnamese.

Sources opened and verified 17Nov:

- https://www.vatican.va/special/rosary/documents/misteri_en.html
  Four series, twenty mysteries; Monday/Saturday joyful; Thursday luminous;
  Tuesday/Friday sorrowful; Wednesday/Sunday glorious. Weekday pattern is a
  suggestion, pastoral/liturgical adaptation allowed. Each decade announces mystery,
  pauses, Our Father, ten Hail Marys, Glory Be; optional invocation; closing Marian prayer.
- https://www.vatican.va/content/john-paul-ii/en/apost_letters/2002/documents/hf_jp-ii_apl_20021016_rosarium-virginis-mariae.html
  Full apostolic letter; use section38 for flexible weekday convention.

Browser source word limits still apply; write original concise summaries and cite,
do not copy long Vatican passages. No Rosary files, models, settings, tests or UI
were created yet. Last tool was read-only research and reading existing code/skill.

## Remaining broad goal

Modern approved VI Catholic content and wider multilingual corpus; fuller saint
calendar with cleared imagery and editorial review; guided prayer/novena/reading
plans; OCR; authorized music UX; useful reminders; full nine-language localization;
stronger accessibility/usability interviews; macOS/Linux PDF/speech runtime paths,
builds and validation; signed installers and full redistribution compliance.
Review current capabilities and product audit rather than declaring success based
on current green tests. Keep the goal active until the full end state is proven.
