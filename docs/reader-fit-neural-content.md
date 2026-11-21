# Whole-page reading and offline voices — 16 November 2026

## Behavior

The reader defaults to whole-page fit: the smaller of the viewport width and
height constraints determines page size. A4 and other page aspect ratios retain
their original proportions. Width fitting remains an explicit choice. Zooming
above 1× may require scrolling. Ctrl+0 selects whole page; Ctrl+2 selects width.
Fit mode persists across restarts. Secondary tools and search are collapsed
initially, and focus mode hides the main section heading as well as navigation.

Narration uses a separate NFC-normalized text copy. It removes invisible control
characters, replacement characters, punctuation-only lines, isolated extraction
noise, numeric page labels and bracketed reference markers; joins wrapped lines;
and preserves accents and useful punctuation such as decimals. This is a
heuristic, not OCR correction or a new authoritative edition. An editable reading
preview allows correction before speaking. Neither original PDFs nor annotation
offsets are modified. Meaningful standalone numbers can be omitted by this
heuristic; review the preview for numbered passages.

## Offline neural speech

The independent Piper CLI synthesizes each passage to a temporary WAV, played by
Qt Multimedia's FFmpeg backend. The older Windows Media Foundation backend
stalled after loading a WAV in integration testing; FFmpeg passed sequential
muted playback and completion. The UI exposes preparation state, cancellation,
pause/resume and synthesis failures. A 60-second preparation deadline prevents a
stalled subprocess from leaving the player indefinitely busy. No cloud account,
network request or voice cloning is involved during listening.

There are three selectable VIVOS Vietnamese speaker profiles from one 65-speaker
model and one English LJSpeech model, in addition to installed system voices.
They are alternatives to SAPI, not a guarantee of studio-quality pronunciation.
VIVOS x_low is a lightweight model and its runtime emits missing-phoneme warnings
for some Vietnamese tone symbols. Human listening acceptance is still required.

VIVOS's model card identifies CC BY-NC-SA 4.0 training data from AILAB at VNU-HCM
University of Science. Its personal/non-commercial condition is displayed in the
voice settings and retained in the local bundle. Free software and free-to-listen
do not automatically remove this restriction. LJSpeech's model card identifies
training from scratch on the public-domain LJSpeech dataset. Model cards, pinned
URLs and checksums accompany the voices. The Piper runtime archive is pinned to a
locally reviewed hash; the upstream release supplied no independent digest.

Piper, phonemize, ONNX Runtime and dependency notices are retained alongside the
separate tool. The bundle includes upstream source archives, including the
eSpeak NG GPL source. The archived upstream build used a moving phonemize branch:
exact correspondence between binary and source must be resolved before public
redistribution. This local test package is not a commercial release clearance.

## Content expansion

Eight complete PDF editions total 8,026 pages. The two new editions are
Douay–Rheims 1899 (1,364 pages) and World English Bible, Catholic book order
(1,454 pages). Both publishers identify their text as public domain. Catholic
book order does not imply current ecclesiastical approval for liturgical use.
SHA-256, source links and edition notes are in `content/books/sources.json`.

Ten bilingual profiles now cover Francis, Augustine, Sergius, Benedict, Clare,
Thomas Aquinas, Thérèse of Lisieux, Teresa of Calcutta, Andrew Dũng-Lạc with the
Vietnamese Martyrs, and John Paul II. Search covers names, themes and biographies.
Each new profile is an original concise summary with a Vatican source link.
Profiles lacking a cleared portrait display a typographic monogram, explicitly
identified as such in the credit. This remains a growing selection, not a full
calendar or an exhaustive database of saints.

## Verification

Automated checks cover fit geometry at 1,920×1,080 and 1,280×800, existing narrow
reader interactions, persistence of fit mode, Unicode narration cleanup and
actual offline Vietnamese WAV synthesis. The generated WAV supports listening
review but does not establish pronunciation quality. Windows is the verified
target; neural runtime packaging for macOS/Linux remains outstanding.

Two additional public-domain portrait candidates were reviewed (Benedict by
Sano di Pietro and the historical photograph “Therese as a nun”). Wikimedia
returned HTTP 429 on both attempts to retrieve the files. They are not included
in the current package, and their profiles keep their explicit monograms.
