# Lumen reader restructure — 2026-11-14

## Product decision

The app now starts with a real, local PDF library. The earlier short editorial samples remain in the legacy database but are no longer presented as the core product. Navigation is Today, Books, Reading notes, and Settings. Audio and other unfinished tools are removed from navigation until usable.

## Reader flow

Add PDF → validate → copy into app data under its SHA-256 → show book → read original pages → persist page automatically → add a page note → return to that page. Identical files are deduplicated. Invalid and password-protected documents report a recoverable error. Imported files stay available if the original is moved. Personal imports do not imply redistribution rights.

## Design system

Slate blue text, restrained champagne accents, translucent panels with a fine light edge, serif reading headings, and compact sans-serif controls. Glass is limited to navigation and tool surfaces. The PDF page stays opaque to preserve contrast. Reusable components: GlassPanel, GlassToggle, LButton, BookCover, and consistent SVG navigation icons. Narrow windows collapse the navigation labels; the book grid changes columns; reader controls wrap. Focus mode gives the page more space.

## Included content and daily excerpts

The bundled book is *A Manual of Prayers for the Use of the Catholic Laity* (Catholic Publication Society, 1888), 684 scanned English pages. Source and public-domain-in-US record: https://commons.wikimedia.org/wiki/File:A_manual_of_prayers_for_the_use_of_the_Catholic_laity_(IA_manualofprayersf00cath).pdf . This is a historical edition, not a claim that its wording matches current liturgical practice or a Vietnamese edition. Territory-specific redistribution must be checked before international public release.

Also included: *The Imitation of Christ* (Routledge, 1888), 326 pages, Public Domain Mark 1.0: https://commons.wikimedia.org/wiki/File:The_imitation_of_Christ_(IA_imitationofchris00thomuoft).pdf . Download checksums and source records are in content/books/sources.json.

Daily text is a curated set of short excerpts from traditional English prayers. Selection is stable for a calendar day, with an explicit action for another passage. Excerpts identify the prayer and edition rather than inventing spiritual advice. Adding licensed Vietnamese editions and reviewed extracts remains an editorial task.

## Verification

Automated tests cover actual PDF parsing/rendering, import deduplication, corrupted input rejection, page bounds, notes and page persistence across a new store instance. Visual captures must inspect home, library, settings, and a real PDF page at wide and narrow sizes. A smoke test alone is insufficient evidence of UX quality.

## Remaining limitations

Two bundled English books; no claim of a complete multi-language collection. Search depends on the PDF text layer, and cannot OCR image-only pages. Current search is synchronous and may take time for a long text-heavy PDF. The reader supports page notes rather than coordinate-based PDF annotation. The original text-data backup does not include the new PDF library; keep the whole app-data/books folder and library.sqlite together for manual backup. The new labels are English/Vietnamese; complete translation review is still needed for the other UI languages. macOS/Linux runtime packaging is not validated.
