# Reading rhythm and voice selection — 28 November 2026

Superseded for voice selection, model and phrasing by [curated voices](curated-voices.md).
The notes below record the earlier VIVOS-only validation, not the current model.
Supertonic uses a smaller 180-character chunk bound; legacy engines retain 700.

The narrator now groups adjacent sentences within a paragraph, up to the existing
700-character bound. This lets the synthesizer shape a connected passage instead
of starting a separate WAV for every short sentence. Blank-line paragraph breaks
remain boundaries; Unicode offsets and the words themselves are preserved. This
changes phrasing opportunities and reduces sentence handoffs; it is not a new
voice model or a claim of human-quality pronunciation.

The voice dialog offers a cancellable sample of at most 240 characters from the
current reading copy, and three pace presets alongside the slider. Preview has a
separate lifecycle: completion does not mark the document finished, closing its
dialog stops a running sample, and starting the full passage replaces the sample.
Everything uses the existing local voice engines. On compact reader windows the
zoom buttons and note action move behind Tools, giving the page more room.

VIVOS x_low remains the installed Vietnamese model. Its timbre and phoneme
limitations have not been resolved by sentence grouping. A VAIS1000 alternative
was researched: the pinned older model references Lessac pretraining with a
research-license dataset; the current upstream retraining requires Piper 1.5+.
No unreviewed model or incompatible runtime has been added. Model and runtime
upgrades need their own source/license and audible acceptance checks.

The speech group passed 11 lifecycle/functional cases in 11.12 seconds, including
paragraph/offset checks, preview completion isolation, cancellation and real muted
sequential neural playback. The final affected GUI run passed in 30.48 seconds
(`ctest-reading-preview-close.log`), exercising the real sample button and Escape
while a sample is active, then reopening the dialog and reading the full passage.
The GUI log still contains the pre-existing out-of-window synthetic-mouse warning;
the pass is not a claim that every legacy GUI interaction is warning-free.

The final native 620×540 Vietnamese large-text/dark capture was inspected. The
voice, sample action and full-reading action remain visible; an always-visible
scrollbar indicates the controls below the fold. It exited 0 with Windows-only
PATH and no QML errors (`reading-rhythm-native.png`). The packaged Piper runtime
also produced a non-silent 7.28-second, 16 kHz mono Vietnamese WAV with Windows-only
PATH; it was not played (`reading-rhythm-packaged-synthesis.json`). A separate
test-executable-copy check was policy-blocked; this direct-runtime check replaced
it, so portable Qt sequential playback was not re-proven in this run. Earlier
portable playback evidence remains documented separately.

No new voice model was bundled and no human listening acceptance is claimed.
