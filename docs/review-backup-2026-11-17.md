# Backup and reader review — 17 November 2026

## Findings resolved

| Finding | Impact | Final behavior and evidence |
|---|---|---|
| Clearing recovery markers in the wrong order could replay a completed restore after a crash | A subsequent launch could treat already-installed staging files as an incomplete request | Durable `committed`/`rolled-back` states; clear request before journal; terminal-phase and interrupted-cutover tests |
| External metadata could supply arbitrary paths or executable SQL if imported directly | Writes outside the staging area or hostile database schema | Restricted asset paths, link/junction rejection, known fresh SQL schema and bound row values; traversal, extra-table, duplicate-inventory and modified-staging tests |
| Checking only PDF hashes would miss changed notes/settings | Valid JSON could be accidentally modified without detection | Metadata checksum sidecar plus every asset's SHA-256; altered-metadata and changed-same-size-asset tests |
| Automatic rich text in a title or note could interpret imported HTML resources | Unexpected formatting or resource loads | Shared plain-text label/editor components; book-cover text also explicitly plain |
| Resize-driven `Image.Loading` disabled text selection during an active drag | A real selection could be cancelled while the visible page was merely becoming sharper | Logical displayed-page key remains ready across same-page raster updates; page aspect comes from cached native page geometry; a GUI regression forces re-rasterization during a held selection |
| Another application instance could still hold the active database during cutover | File replacement could fail or conflict with live writes | Session lock acquired before opening stores or applying pending data; separate-process locked-library test |
| A malformed pending request could block normal opening indefinitely | A user could be stuck at recovery despite untouched current data | Startup recovery can quarantine a damaged request without following its paths, then close; data-folder access remains available |

## Scope and remaining questions

The broad Windows run passed all seven CTest groups before the last preview-copy
refinements. Affected backup/GUI cases are rerun after those refinements. Evidence
is kept in `build/windows/*backup*results.txt` and `ui-test-results.txt`; the
capability report records final packaged checks.

The normal restricted test environment denies creating an NTFS junction (`Access
is denied`), so that specific rejection test is skipped there. The code checks
both QFileInfo symbolic links and junctions. A separate native run observed the
junction rejection: three test lifecycle/case passes, no skips, 10.45 seconds
(`build/windows/backup-native-junction-results.txt`).

The final affected backup run passed 24 cases with no failures and one restricted
junction-creation skip (55.17 seconds). A fresh packaged round trip passed with
only Windows directories in PATH: three lifecycle/case passes, no skips, 24.93
seconds (`build/windows/backup-portable-results.txt`). It checks files and logical
rows after restore and re-export, including Vietnamese filenames and annotations.
The latest GUI run passed in 26.47 seconds. The final native Vietnamese settings
capture exited successfully without QML errors; at 620×540 with enlarged text its
backup section is scrollable, and that capture alone does not prove button access.

Relevant implementation locations: `BackupInstaller.cpp` terminal journal cleanup
and rollback; `BackupArchive.cpp` bounded reads, row validation and verified asset
copying; `LLabel.qml`/`LTextArea.qml` plain-text defaults; `ReaderPage.qml`
`readyPageKey`; `LibraryStore.cpp` `refreshPageAspect`; and `main.cpp` startup
session locking. The failed-write regression verifies that an asset copy failure
never publishes an incomplete archive.

These are implementation and automated-interaction findings. They are not user
interviews or an accessibility audit. Native macOS/Linux restore behavior,
removable-drive interruption, huge-library startup progress, encrypted backups,
and a UI for undoing/pruning retained raw recovery copies remain release work.
The broader faith-companion goal is still incomplete.
