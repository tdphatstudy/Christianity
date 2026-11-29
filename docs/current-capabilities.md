# Lumen 0.3 — verified capabilities and remaining work

This file describes the current implementation rather than the intended complete product. The full user goal remains active and is not production-complete.

## Implemented

- Eight PDF editions (8,026 pages), classified and filterable by tradition and book language. The catalog records original source URLs, publication information, language, redistribution notes, and SHA-256. These are representative works, not a complete collection for all denominations.
- Offline PDF import, deduplication, original-page rendering, page navigation, zoom, page notes and reading-position persistence. Rendering runs through an asynchronous image provider; PDF search uses a cancellable worker.
- PDF text selection by dragging or using the keyboard text view; colored coordinate highlights with reflections, editing/removal, page review and a library-wide list. Records are anchored to a SHA-256 edition and revalidated before drawing; a changed file is rejected on open. See [PDF highlights](pdf-highlights.md) for behavior and limits.
- Read a PDF page, selection, daily prayer or Rosary aloud offline. Vietnamese uses three KorvaTTS voices with phrasing and pauses; other supported languages use two Supertonic 3 presets; older Piper/system engines remain fallbacks. Sample preview, three paces, speed/volume, pause/resume, segment navigation, sleep timer, continuation to following pages, one-passage look-ahead and an editable cleaned narration copy. Leaving the page stops reading. Pronunciation review beyond the user's own listening remains open. See [curated voices](curated-voices.md) and [reading and listening](read-aloud-and-navigation.md).
- Persistent page bookmarks and a searchable, virtualized PDF contents/saved-pages dialog. Explicit empty states handle PDFs with no embedded outline. Saved links do not move an unrelated book's page when their target fails to open.
- Weekly church/service plans entered by the user, with local next-occurrence calculation, schedule source, date checked, editing and removal. The application does not fabricate or claim to verify live parish times.
- Ten original bilingual saint profiles with search and source links. Four have attributed historical artwork; others use explicitly identified name monograms.
- A home screen with one-tap tasks (Rosary with today's mysteries, books, church, saints), a daily prayer in Vietnamese or English with listening, and recent books. A larger-interface-text preference and light/dark themes are stored locally.
- Reusable buttons, text fields, dropdowns, checkboxes, toggles, book covers and translucent surfaces. Dedicated reader, saints, worship and journey components replace part of the original monolithic screen.
- A shared C++ core, isolated PDF runtime adapter, data-driven book seeding, schema migration preserving personal books/notes, and automated tests for the new behaviors.
- Versioned full-library backup/restore, including PDF files, personal annotations, church schedules, preferences and older text/audio records. Preparation is cancellable and runs in a worker; startup replacement uses an exclusive session lock and a recovery journal. See [backup and recovery](library-backup-and-recovery.md) for the supported limits and remaining release work.

## Representative book coverage

| Tradition | Included content | Important limit |
|---|---|---|
| Roman Catholic | A Manual of Prayers (1888); The Imitation of Christ (1888); Douay–Rheims (1899); WEB Catholic book order | Historical English editions, not current local approved liturgical texts |
| Anglican | Book of Common Prayer (1892 reproduction of the 1662 manuscript) | Historical edition; contemporary Anglican provinces differ |
| Eastern Orthodox | Hapgood Service Book (1906) | Historical English translation; jurisdictions and calendars differ |
| Protestant | World English Bible, 66-book edition | Public-domain publisher edition; no universal denominational endorsement implied |
| Protestant, Vietnamese | Biblica® Thiên Ban Kinh Thánh Hiện Đại™, 2015 translation, 1,686-page publisher PDF | Unmodified CC BY-SA 4.0 edition with original notices; not an approved Catholic liturgical translation |

The Vietnamese edition's source and redistribution conditions are documented in [Vietnamese content review](vietnamese-content-review.md). Book-language filtering is independent of interface language. Combining Vietnamese and Catholic filters currently gives an explicit empty result rather than relabelling a Protestant translation.

## Tests and review evidence

The test executables cover the legacy text store/preferences, PDF import/render/resume and migration, background search/cancellation, saints' source/tradition metadata, weekly schedule boundaries and validation, corrupt schedule preservation, and GUI navigation/theme/reader interactions. They do not prove every UI state, every language, or the completeness of religious content.

Actual application renders are saved under `build/windows/` during visual review. Release notes must refer to the latest successful build/test/capture run, not older artifacts. Human usability interviews and acceptance by the user have not occurred.

The automated GUI test uses Qt's offscreen platform with software rendering at 125% scale, so it neither depends on desktop focus nor interferes with the user's desktop. Native Windows portable captures are checked separately. Earlier interactive test runs showed an intermittent navigation failure; a passing isolated run alone does not prove the cause or all native-window behavior.

The worship editor is tested at a 620×540 window with enlarged interface text: keyboard focus scrolls the active input fully into view, the modal blocks navigation, and the source/date-backed schedule is saved through the real dialog action. Validation messages are also brought into view after an invalid save. This checks an actual narrow-window task, rather than only checking that a `compact` flag changes.

The Vietnamese PDF test renders an actual page, finds embedded Unicode text (including accents), and reopens a saved page note. The GUI test changes book-language and tradition filters using keyboard input, checks the empty state, and confirms the home shelf is independent of library filters. These checks do not imply OCR support or universal text extraction quality.

Visual review of a hidden-process capture exposed an enlarged low-resolution PDF raster before the initial layout had been polished. Capture mode now renders a first frame before waiting for the debounced PDF request. The reader also explicitly sizes a separate Flickable page canvas and requests a raster for its displayed width and device pixel ratio. The UI test checks both page width and loaded raster resolution, in addition to Image.Ready. This prevents a successful load from masking that particular blur regression; the initial capture alone did not establish that normal interactive reading had the same defect.

## Still required for the full goal

- Approved Vietnamese Catholic prayer/Scripture content and broader multilingual collections with documented redistribution permissions. One explicitly identified Vietnamese Protestant Bible is now included.
- Much broader content across traditions, calendars, saints and practical needs; editorial review by people qualified in the relevant tradition.
- Full translation of all new flows into the original nine UI languages.
- OCR for image-only scans; embedding/exporting annotations into PDFs; backup encryption, raw recovery-copy management and native macOS/Linux restore validation. Full-library/schedule backup and restore, text-layer selection and app-local coordinate highlights are implemented on Windows.
- Richer discovery and reading plans, authorized audio assets, robust official parish-directory integration and useful reminders.
- Stronger keyboard/screen-reader/large-text testing, visual regression coverage, responsive checks on all screens, and observed tasks with the different user groups.
- macOS/Linux runtime packaging, installers, release licensing review and signing.

Passing the current tests or packaging a runnable Windows build must not be described as production-complete.

## Earlier verification — superseded for voice coverage

All six CTest groups passed after adding speech and navigation (76.75 seconds); the affected library, speech and GUI groups were rerun after the final outline/input refinements (29.17 seconds). The speech group includes actual Windows SAPI PCM synthesis alongside deterministic mock-engine interaction tests. The GUI group now includes bookmarks, voice playback controls and focus scrolling for narrow voice settings. Later native-window captures and the final saved-link UI regression are recorded in the working build logs. Earlier GUI passes do not replace native user acceptance or complete accessibility review.

`dist/Lumen/Lumen.exe` was repackaged after the speech/navigation changes. Native English-book and Vietnamese-book settings captures both exited with code 0 with PATH limited to Windows directories and Qt/QML plugin-path overrides cleared. The English-book capture displays Microsoft Zira Desktop and an enabled read action. The Vietnamese-book capture has no matching installed voice selected and correctly disables playback until an explicit voice choice. Evidence: `build/windows/read-aloud-native-packaged.png` and `build/windows/read-aloud-vietnamese-voice-state.png`. The first native run logged DirectWrite fallback warnings for legacy bitmap font families; reviewed text remained legible, but this does not constitute full font compatibility validation. No QML error or missing-DLL error appeared.

Offscreen artifacts `build/windows/read-aloud-config-verified.png` and `build/windows/read-aloud-narrow-verified.png` use Qt's mock voice backend for UI testing; they must not be presented as native voice evidence. Existing highlight captures remain valid for their separate flows. The final saved-link UI regression passed in 15.43 seconds after the broader six-group run.

## Current reader/content update

See [whole-page fitting, neural voices and expanded content](reader-fit-neural-content.md) for the current behavior, source conditions and verification. Older statements above about missing Vietnamese voices describe the earlier SAPI-only package. Whole-page fit is now the default and persists across restart.

## Verification update — 17 November 2026

The final speech group passed all nine cases, including real offline Vietnamese synthesis, saved neural speaker selection and muted sequential playback through FFmpeg. The same playback case passed from the portable directory with PATH limited to Windows directories (build/windows/portable-neural-playback.txt, 7.39 seconds). The Windows Media Foundation backend previously stalled and was replaced by the official Qt FFmpeg backend in the package; source/license receipts accompany its dynamic libraries.

The broader run passed storage, library, annotations, speech and community groups. Its GUI case exposed timing assumptions during layout changes. Offscreen interactions now polish the layout before mouse coordinate calculation. The final affected GUI case passed in 10.84 seconds, including a generated A4 fixture at 1920×1080 and 1280×800 with large text/dark mode and raster-resolution assertions before recording captures. The final portable native-reader capture exited with code 0 using only Windows directories in PATH (`build/windows/reader-final-native.png`).

The Vinh 1932 Vietnamese Catholic prayer book is a researched candidate, not currently bundled. Commons documents PD-Vietnam/PD-1996, but file delivery was rate-limited. Its institutional-source PDF has a different hash, and review found many image-only pages and damaged OCR. It remains in QA pending edition/text-quality review; it is not counted among the eight included books.

## Full-library backup verification — 17 November 2026

The seven-group Windows CTest run passed in 161.36 seconds before the final
backup refinements. The affected final backup run passed 24 cases, with no
failures and one skip because the restricted environment denied NTFS junction
creation (55.17 seconds). A separate native junction test passed without a skip.
The latest GUI interaction run passed in 26.47 seconds, including narrow-window
restore review, preparation and cancellation, plus selection during PDF raster
refresh. Logs: `backup-test-results.txt`, `backup-native-junction-results.txt`
and `ui-test-results.txt` under `build/windows/`.

The final portable package passed the lossless backup/restore/re-export case
with PATH limited to Windows directories: three lifecycle/case passes, no skips,
24.93 seconds (`backup-portable-results.txt`). Temporary test-only binaries were
removed afterward. Its executable hash matches the final build. A hidden native
Vietnamese settings capture exited with code 0 and no QML errors
(`backup-settings-native-vi.png`); automated keyboard/button interaction evidence
comes from the GUI suite, not that static capture. No desktop input was used.

The folder backup includes PDFs, reading state, PDF/text annotations, registered
audio, worship schedules and preferences. It is unencrypted. Restore is prepared
without changing the active library and applied under a session lock at the next
launch, retaining the previous managed data. Recovery-copy management, encryption,
large-library startup UX and macOS/Linux validation remain open. This is not a
claim that the broader application is production-complete.

## Guided Rosary — 18 November 2026

The app now has a separate guided Rosary module with twenty mysteries across four
sets, a prayer-by-prayer five-decade counter, back/next, direct decade choice,
confirmed restart and separate saved places. Prayer words are historical English
text from the bundled 1888 Manual; navigation and original reflection prompts are
EN/VI. The interface explicitly states the available prayer language and links
to the correct original PDF page. An approved Vietnamese prayer translation is
still outstanding. See [behavior and sources](guided-rosary.md).

The whole eight-group CTest run passed in 170.03 seconds. Actual narrow visual
review then prompted fixed controls above an independent prayer viewport; a
native capture subsequently exposed an initially blank set selector, now fixed
with an initial-state regression. The final affected Rosary/GUI groups passed
in 36.44 seconds (`ctest-rosary-final.log`). The GUI task includes 620×540 large-text
Vietnamese interaction, scroll-stable controls, keyboard reset/selection and
source-book navigation. The full backup fixture includes Rosary preferences.

The final portable Rosary tests passed eight lifecycle/functional cases, no skips,
in 1.14 seconds with Windows-only PATH. The reviewed native dark Vietnamese capture
exited 0 without QML errors (`rosary-native-portable.png`). Dist was repackaged;
executable SHA-256 is 2A092AD9D8C85471178784DA90F90570558AA8BD2842D678BE9230C0734C79CB.
Human pastoral/usability review, approved Vietnamese prayer text and the broader
production requirements remain open.

## Reading UX and phrasing — 28 November 2026

The speech queue now retains adjacent sentences within each paragraph instead of
requesting a separate synthesis for every sentence. It preserves paragraph breaks,
Unicode offsets and a 700-character bound. The voice dialog adds a short cancellable
sample, three pace presets and a visible scroll indicator. A preview completing
does not mark the document finished; closing its dialog stops an active sample.
Compact reader windows put zoom/note controls behind Tools to leave more page space.

The affected speech group passed 11 cases in 11.12 seconds; the final GUI run passed
in 30.48 seconds. Native portable capture and direct packaged Vietnamese synthesis
both passed with Windows-only PATH. The original VIVOS x_low model is unchanged;
better phrase grouping is not proof of human-quality timbre. See
[reading rhythm evidence and limitations](reading-rhythm.md). Dist was repackaged;
the executable SHA-256 is 368986967FDC024CD07E768EE4F7F4F781D6B4B6CC13D66552FF33B9E518819F.
