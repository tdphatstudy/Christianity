# Product, design and engineering audit — 14 November 2026

## Verdict

The previous reader revision was not a complete faith companion. Its library was too small, its home screen repeated a few excerpts, and its navigation lacked church attendance, saints, or different user journeys. Passing a reader smoke test did not establish product completeness. The overall goal remains open.

## Audience and important distinctions

Christianity is the umbrella; Roman Catholic, Eastern Orthodox, Anglican and Protestant traditions are not interchangeable. A historical prayer book is not evidence of current local liturgical practice. Saints' commemorations depend on a named calendar. Protestant readers may study a historical Christian figure without sharing another church's devotional practices. An imported file is personal content with unknown editorial approval until classified.

The default product focus remains the originally requested Catholic daily companion. Broader Christian material must be explicitly labeled and filterable, with edition, language and source shown before opening. No claim of exhaustive coverage of all denominations is supportable yet.

## Personas and measurable tasks

| Person | Real task | Success evidence |
|---|---|---|
| Daily practitioner | Find a familiar prayer and resume reading | Two actions from Home; correct book, edition and saved page |
| Person preparing for church | Find a confirmed time and prepare a visit | Church, local date/time, source and confirmation date are visible; no fabricated schedule |
| New or returning Christian | Understand a practice without being overwhelmed | Clear language, explicit tradition, a short introduction and an original source |
| Family or group guide | Choose a short reading to discuss together | Topic and reading length are clear; original text and source remain accessible |
| Older or low-vision reader | Navigate without tiny labels and read comfortably | Large controls, keyboard focus, zoom, light/dark contrast and narrow-window testing |
| Research-minded reader | Compare editions and annotate sources | Tradition/edition filters, durable notes, identifiable source pages and a responsive search |

These are product hypotheses, not interview results. Recruitment and observed usability sessions are still needed before claiming that the UX serves these groups well.

## Findings and actions

| Priority | Evidence in the previous implementation | Impact | Action/status |
|---|---|---|---|
| P0 | Only two historical English PDFs; no tradition metadata | Readers cannot judge relevance or current authority | Declarative catalog and database metadata added; historical Anglican/Orthodox editions and modern public-domain WEB Scripture added; broader coverage still incomplete |
| P0 | No church attendance flow | A central real-world task is absent | Local weekly service planner added with source and date checked; official live schedule integration remains absent |
| P0 | Saints missing | No human stories or religious visual context | Three sourced bilingual profiles and attributed historical artworks added |
| P1 | PDF runtime and storage in one dense class | Difficult to review and test | PDF runtime extracted; shared core library introduced; C++ formatting standardized |
| P1 | Tests consisted of one long scenario per area | Green output overstates coverage | Dedicated schedule boundary, validation, damaged-file and tradition-filter tests added; broader regressions remain necessary |
| P1 | Synchronous whole-PDF search | A long PDF can block the interface | Cancellable worker search and asynchronous rendering implemented and tested; OCR and indexing remain open |
| P1 | New labels only English/Vietnamese | Original nine-language promise is incomplete | Open: translate and verify all new flows; do not imply full localization |
| P1 | Coordinate PDF highlights and OCR absent | Notes are useful but do not fulfill the full reader promise | Open: selectable text overlay, durable annotations, OCR strategy |
| P1 | Manual backup of new library | Users lack a safe recovery flow | Updated 17 November: versioned full-library backup/restore, checked assets and journaled cutover implemented; encryption, raw recovery-copy management and other-platform validation remain open |
| P2 | Repeated glass cards and sparse utility structure | Decorative layout rather than guided actions | Church visit prompt added; dedicated Saints/Worship pages extracted; more visual and usability iteration needed |

## Content evidence

- Roman Catholic historical prayer manual: `content/books/sources.json`, Catholic Publication Society, 1888.
- Spiritual reading: *The Imitation of Christ*, Routledge, 1888, same manifest.
- Anglican historical liturgy: *The Book of Common Prayer*, 1892 reproduction of the 1662 manuscript; Commons source and file SHA-256 recorded.
- Francis and Augustine: original short summaries with Vatican audience references. Sergius: original short summary with Orthodox Church in America reference. The texts avoid reproducing full copyrighted source articles.
- Three historical artworks: original Commons URLs, credits, and download hashes are recorded in `content/saints.json` and `content/community-assets.json`.

Since the initial audit, the library has gained the historical Orthodox Service Book, World English Bible, and the unchanged CC BY-SA Vietnamese edition of Biblica® Thiên Ban Kinh Thánh Hiện Đại™. These are six editions in total, with explicit tradition and language filters. See `vietnamese-content-review.md` for the source and rights record.

Still missing: approved Vietnamese Catholic prayer books and Scripture with distribution permission, broader prayer/Scripture coverage across traditions, a sufficiently broad calendar and saints collection, audio rights and assets. The current datasets are a beginning, not a comprehensive religious library.

## Design direction

Use sacred art as meaningful editorial content, never as random decoration. Keep one restrained visual language: slate blue, warm paper, a quiet gold accent, consistent line icons, readable serif headings and clear sans-serif controls. Glass belongs on navigation and control surfaces; the reading surface must remain opaque and legible. Avoid presenting artwork as historical photography. Show a human next action rather than a generic empty dashboard.

The current appearance is an iteration. It still needs independently observed tasks, readable-language review, keyboard-only and low-vision sessions, multi-locale rendering and screenshot checks on Windows/macOS/Linux. Generated screenshots alone are not a substitute for those checks.

## Completion gate

Keep the goal active until the requested user journeys, content coverage, religious labeling, visual quality, code maintainability and tests are demonstrated together. An executable, a new component, a source manifest, or passing a small test suite proves only its own limited contract. No production-complete claim is made by this audit.
