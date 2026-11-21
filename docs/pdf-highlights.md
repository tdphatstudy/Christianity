# PDF highlights and reflections

## Reading flow

Open a book, choose **Select text**, and drag from the first letter to the last. A preview follows the drag. On release, review the extracted passage, choose amber/sage/rose, optionally add a reflection, and save. Turn selection off to drag the page normally; the mouse wheel still scrolls in selection mode.

For keyboard selection, open **Text view**, select a passage with Shift and the arrow keys (Ctrl+Shift selects words), then choose **Highlight selection**. The dialog retains the selected offsets when its action button receives focus. Selecting only whitespace, unavailable text positions, or a page with no text layer does not create a fabricated highlight. This feature is not OCR.

**Highlights (n)** opens the passages on the current page. Edit a reflection/color or remove a passage with confirmation. The reading-notes area also lists highlights across the library and links back to the original book and page. Updating the same character range updates its existing highlight rather than creating a duplicate.

## Anchoring and storage

PDF bytes remain unchanged. Highlights live in `library.sqlite`, in a separate `pdf_highlights` table. Each record contains a UUID, the book's SHA-256 identity, page, PDFium character range, selected text, normalized rectangles, color, reflection and creation time.

Saving re-extracts the current range and validates its text; it does not trust rectangles supplied by QML. Page display validates the saved range again and recomputes its rectangles. If the text no longer matches, the reflection and original excerpt remain available with a review notice, but no position is painted. Opening a library PDF whose bytes no longer match its SHA-256 is rejected; users can import the changed file as a new edition. An updated content pack with different bytes has a different identity and does not inherit old annotations silently.

The geometry helper uses PDFium's page/device transforms, so normalized rectangles are independent of zoom, raster resolution and intrinsic page rotation. The alternate text view normalizes CRLF/CR line breaks to LF, then maps selected UTF-16 text offsets back through PDFium's text-to-character-index API. It does not assume text-edit offsets equal PDF character indices. Contracts: [text API](https://pdfium.googlesource.com/pdfium/+/refs/heads/main/public/fpdf_text.h), [index mapping](https://pdfium.googlesource.com/pdfium/+/refs/heads/main/public/fpdf_searchex.h), and [page/device transforms](https://pdfium.googlesource.com/pdfium/+/refs/heads/main/public/fpdfview.h).

## Limits

- A selection is limited to 20,000 PDF characters; reflections to 20,000 UTF-16 code units.
- Extraction order and OCR quality belong to the source PDF. A historical scan may already contain imperfect OCR. Review the passage in the save dialog; Lumen does not correct its wording or infer liturgical approval.
- Marks currently belong to Lumen, rather than being embedded into/exported with a modified PDF. Copying only the original PDF will not carry its highlights.
- Comprehensive app backup/restore is still outstanding. With Lumen closed, preserving the entire application-data directory keeps its database and local content together; the legacy text-only backup is not a complete backup of these features.
- Tests do not establish usability with all assistive technologies, every PDF producer, complex multicolumn text, every script, or all platforms.

## Verification

`annotations_test` checks actual PDFs at 0/90/180/270 degrees, point/character round trips, reverse selection, normalized bounds, multiple raster sizes, no-text pages, invalid input, persistence, duplicate updates, edition isolation, changed extraction and externally altered files. The real Vietnamese publisher PDF is checked for an accented selection and reflection after reopening.

`ui_test` directs Qt events to its own offscreen window: it selects text with Shift+arrows, activates the highlight action, saves a Vietnamese reflection, drags over the PDF page to save another passage, and checks nonzero overlay geometry. At 620×540 it verifies the text dialog fits within the window and Escape dismisses it without leaving the reader. QML warnings fail the test. Screenshots are review artifacts, not automatically approved baselines.
