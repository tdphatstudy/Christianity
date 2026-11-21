# Library backup and recovery

## User flow

Settings → **Back up library** asks for a destination folder and creates a named
`Lumen-backup-…` subfolder. Keep that entire folder. Nothing is sent by Lumen;
the folder contains unencrypted private data, so choose its location accordingly.

Settings → **Restore from backup** previews the creation date and counts of
books, notes, highlights, saved pages and parish schedules. **Prepare restore**
validates the archive and constructs fresh databases in a staging folder while
leaving the current library intact. Close and reopen Lumen to apply it, or use
**Cancel prepared restore**. Restoration replaces the current library; it does
not silently merge two libraries.

## Included data

- All referenced PDF files, including personal imports; book metadata and rights;
  last-read pages; page notes; edition-bound highlights; page bookmarks.
- The older text library, installed text content, progress, bookmarks, notes and
  registered local audio files, even though its music UI is currently disabled.
- Parish schedules, their source and checked date.
- Interface/content languages, theme, text/spacing preferences, fit mode, reading
  journey, speech rate/volume and per-language voice choice.

Voice model/runtime files shipped with the executable are not personal library
data and are not duplicated into backups. On another machine a saved system
voice might be unavailable; normal voice selection/fallback rules still apply.

## Format and trust boundaries

Version 1 consists of `lumen-backup.json`, its `lumen-backup.sha256` receipt,
`books/<sha256>.pdf` and optional `audio/<sha256>.<extension>` assets. Metadata
contains logical rows, not executable SQL or a database supplied by the archive.
Restoration builds fresh SQLite tables from the application's known schema and
uses bound values for every row. PDF filenames, IDs and highlight anchors remain
bound to the original SHA-256 edition. Absolute paths are rebuilt for the target
machine.

Version, table inventory, settings ranges, schedule fields, book/page references,
asset inventory, file sizes and checksums are validated before preparing a
restore. Paths must match the restricted asset-name format; symbolic links and
Windows junctions in referenced paths are rejected. Labels and text editors use
plain text so imported titles/notes do not become HTML resources. Checksums
detect accidental changes; they are not signatures or encryption.

Supported limits: 32 MB of metadata, 100,000 rows, 10,000 assets, 512 MB per asset
and 20 GB of assets in total. PDF import itself retains its 150 MB limit. Missing
or unsupported files stop the operation rather than being silently omitted.

Export runs in a worker, streams asset copies and publishes the completed folder
only after metadata and checksum receipt are saved. Cancellation does not
publish a partial archive. Restore preparation also runs in a worker and can be
cancelled. Interrupted unpublished folders may remain after an OS crash; they
are not treated as a pending restore without the completed request marker.

## Cutover and recovery

An application-session lock prevents two instances from opening the same data
directory. Pending installation runs before AppStore, LibraryStore and
WorshipStore open their data. A journal records the prior presence of each
managed file/directory; database WAL/SHM/journal sidecars are included so they
cannot attach to replacement databases accidentally.

The previous files and preferences are retained in `.restore-recovery-<id>`.
An interrupted `moving` phase restores those files and preferences. A durable
`committed` or `rolled-back` phase only finishes marker cleanup; it never replays
the installation. Cleanup clears the request before clearing the journal so a
crash between the two cannot restart a completed operation.

If validation fails before cutover, the startup recovery window can cancel the
prepared request and close, keeping the current library. Damaged request JSON
is quarantined under a fixed generated filename without following paths from
that JSON. A failed rollback leaves its recovery journal intact and prevents
opening application stores. The recovery window provides the data-folder link;
do not remove a recovery folder while an unresolved journal refers to it.

Recovery copies are deliberately retained after successful restores and are not
automatically deleted. There is not yet a product UI for restoring from that raw
recovery copy or pruning old copies. Backups are not password protected. Native
macOS/Linux installation, very large-library startup progress and removable-drive
failure simulations remain release work; passing the Windows tests does not
establish those cases.

## Verification scope

The backup suite exercises real PDF, text, annotation, schedule and settings
round trips; re-exported logical tables and file inventories must match. It also
checks malformed/future formats, metadata and asset corruption, path traversal,
duplicate inventories, cancellation, modified staging files, interrupted file
replacement, both terminal journal phases and damaged request quarantine.

The GUI suite exercises narrow-window focus scrolling, backup progress, preview,
preparation and cancellation. A separate application process checks refusal to
open a locked library. Junction rejection has a Windows-specific test; when the
environment denies junction creation, that case is explicitly skipped rather
than claimed as verified. Native and packaged results are recorded in the build
logs and capability report after validation.
