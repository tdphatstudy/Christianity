# Lumen Companion 0.3

A desktop Christian reading and prayer companion built with C++20 and Qt Quick. The daily entry point is Catholic; books and saint profiles identify their own tradition. Books are copied into the local application data directory and stay available offline. No account or telemetry.

## Run on this workstation

Open `dist/Lumen/Lumen.exe`, or run `./Start-Lumen.ps1`. Keep the whole directory together. It contains Qt, PDFium, and eight source-identified PDF books (8,026 pages): seven English editions and one Vietnamese Protestant Bible. It does not require another application's Qt installation to run.

## Reader features

- Import a PDF from your device; duplicate files are detected by SHA-256.
- Render original PDF pages; whole-page fitting is the default, with page-width fitting, zoom and focus mode. Ctrl+0 fits the whole page; Ctrl+2 fits its width. The fit preference survives restart.
- Keep the last-read page and page notes across restarts. Reading notes link back to their book and page.
- Search a PDF's embedded text layer in a cancellable background worker. Image-only scans require OCR, which is not implemented.
- Select PDF text by dragging or with the keyboard in Text view; save colored highlights/reflections, edit/remove them, and return to a passage from reading notes. Highlights stay bound to the exact PDF edition. See `docs/pdf-highlights.md` for the storage contract and limits.
- Listen to a page, a selection, the daily prayer or the Rosary with offline synthetic voices. Vietnamese uses three KorvaTTS voices (two male, one female; Apache-2.0) with breath-sized phrasing and pauses; other supported languages use two Supertonic 3 presets (Open RAIL-M model, MIT SDK). Whole-page reading can continue to the following pages. Try a sample first; the chosen voice survives restart. Speed, volume, pause/resume, passage navigation and sleep timer are supported. A cleaned narration copy removes common extraction artifacts; review/edit it when extraction is poor. The PDF and highlight offsets remain unchanged. See `docs/curated-voices.md` for sources, conditions and limits.
- Bookmark PDF pages and navigate searchable embedded contents. See `docs/read-aloud-and-navigation.md` for controls, platform support and verification limits.
- Settings → Back up library / Restore from backup saves PDFs, imported books, notes, highlights, bookmarks, parish schedules, older text/audio records and preferences together. Restore previews the contents, verifies checksums and prepares replacement for the next launch; interrupted cutovers recover the prior data. See `docs/library-backup-and-recovery.md` for the format, supported limits and recovery behavior.
- Daily excerpts identify their traditional prayer and historical source; the selection changes by date and can be refreshed.
- Guided Rosary: four mystery sets, twenty mysteries, prayer-by-prayer counters, separate saved places and read-along that says each prayer and moves on. The Vietnamese interface shows traditional Vietnamese Catholic wording awaiting pastoral review; other interfaces show the historical English text with source-book links. See `docs/guided-rosary.md`.
- Home offers one-tap tasks (Rosary, books, church, saints), a Vietnamese or English daily prayer and recent books.
- A reusable translucent panel, custom toggle, button, SVG icon, and book-cover system supports light/dark themes and narrow windows.

Included editions and file checksums are in `content/books/sources.json`. Filter the library by tradition and book language independently of the interface language. The Vietnamese edition is Biblica® Thiên Ban Kinh Thánh Hiện Đại™, distributed unchanged under CC BY-SA 4.0 with its original notices. It is a Protestant translation, not an approved Catholic liturgical edition. Users may also add their own PDFs. The previous short editorial samples are retained in the old database but are no longer the main experience.

## Build and test

Install Qt 6.8+ with Quick, QuickControls2, SQLite, TextToSpeech, Multimedia and Test, CMake 3.24+, and a compatible C++20 compiler. The Windows add-on bootstrap is pinned to Qt 6.11.2 and must match the base SDK. Fetch the pinned PDFium runtime and PDF assets with Python 3.11+:

```sh
python scripts/fetch_reader_assets.py
python scripts/fetch_community_assets.py
python scripts/fetch_saint_artwork.py # pinned museum Open Content artwork
python scripts/fetch_scripture_and_liturgy.py
python scripts/fetch_catholic_bibles.py
python scripts/fetch_qt_speech.py # Windows only, Qt 6.11.2 add-ons
python scripts/fetch_neural_voices.py # Windows x64 local voice bundle
python scripts/fetch_voice_notices.py
python scripts/fetch_curated_speech.py # pinned two-voice Supertonic 3 / independent Windows runtime
python scripts/fetch_korva_speech.py # pinned Vietnamese KorvaTTS voices (--from <folder> reuses a local copy)
python scripts/fetch_ffmpeg_notices.py
cmake -S . -B build/windows -DCMAKE_PREFIX_PATH=/path/to/Qt -DBUILD_TESTING=ON
cmake --build build/windows
ctest --test-dir build/windows --output-on-failure
```

Windows packaging:

```powershell
./scripts/package-windows.ps1 -QtRoot 'C:/path/to/Qt'
```

The current fetch/deploy script targets Windows x64; macOS/Linux packaging needs matching PDFium binaries and has not been tested. Development on this workstation can reuse the compiler/Qt SDK under `devfusion-native/.tools`; only the build tools use that path.

Set `LUMEN_DATA_DIR` to a dedicated workspace directory for isolated testing. A normal run uses `AppData/Roaming/LumenCommunity/Lumen`. Use Settings → Back up library to keep the full versioned backup folder. Backups are unencrypted. The older text-only backup format is separate and does not cover the PDF library.

## Validation and limits

Tests cover the legacy text store, real PDF rendering/import/resume/notes, and UI navigation/reader/theme interactions. Screenshots produced by `--capture <path> --size 1280x860` support visual review; `--reader` captures a PDF page.

This is not a complete production Christian utility suite. OCR, annotation embedding/export, comprehensive approved multilingual content, complete translation of new labels beyond English/Vietnamese, and signed installers remain outstanding. Backup encryption and UI support for pruning/undoing raw recovery copies are not implemented. Music playback and licensed audio collections are not exposed in this revision; synthesized read-aloud is available. Weekly church plans, sourced saint profiles and tailored entry journeys are available; see `docs/current-capabilities.md` for the precise current scope, `docs/product-audit-2026-11.md` for the current product audit, and `docs/research.md` for earlier research.
