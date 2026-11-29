# Curated local voices — updated 29 November 2026

## Vietnamese: KorvaTTS (current narrator)

The user rejected the Supertonic Vietnamese delivery as robotic and asked for the
approach of their BuddhistChain reader. Vietnamese now offers **Nam · trầm ấm
(Hữu Đạt)**, **Nam · chững chạc (Quang Huy)** and **Nữ · dịu trầm (Phương Linh)**
from [KorvaTTS](https://huggingface.co/dogenthq/KorvaTTS), Apache-2.0, pinned in
`content/korva-speech-lock.json` (korvatts 0.1.3; 381 MB of assets). The model card
states training on PhoAudiobook plus a private corpus; the dataset's own terms need
review before public release. License and notice files are in `licenses/korva/`.
These are synthetic voices, not recordings or endorsements of any clergy.

Install after the curated runtime: `python scripts/fetch_korva_speech.py`
(`--from <folder>` reuses a local copy, checked by SHA-256; only that path has been
exercised so far).

`scripts/speech_prosody.py` splits text into breath-sized phrases, adds pauses by
punctuation, trims model silence, levels loudness and adds a light room reflection
at calm and steady paces. The worker uses 12 steps and at most four threads. The
app prepares one passage ahead, keeps 16 recent passages (a repeated Hail Mary
plays at once) and loads the model when the listening dialog opens.

Measured on 29 November from the packaged runtime on an idle i5-12450H: first
passage 7.8 s including model load, then 2.9-4.8 s for 7-12 s of audio. Under heavy
background load on 28 November synthesis was sometimes slower than playback.

The user listened to samples on 29 November and accepted the new voices ("Đạt").
This is one listener, not a pronunciation review of religious vocabulary.

## Other languages: Supertonic 3

The rest of this page describes the two Supertonic presets, which remain the voices
for the other supported languages and the Vietnamese fallback when Korva is absent.

The listening dialog presents two synthetic presets: **Nam · hiền hòa** (male,
M1) and **Nữ · dịu dàng** (female, F1). These are descriptive product labels,
not recordings, impersonations, or endorsements of named clergy or teachers.
The user requested both genders with at most two or three choices. The full
model's ten factory styles are deliberately not exposed.

The new bundle uses [Supertonic 3](https://huggingface.co/Supertone/supertonic-3),
pinned to revision `3cadd1ee6394adea1bd021217a0e650ede09a323`, and the
[Supertonic Python SDK](https://github.com/supertone-oss-archive/supertonic-py)
1.3.1. The model and style assets use **BigScience Open RAIL-M**, including its
downstream use restrictions and disclosure requirements. This is not MIT or
public-domain model data. The SDK is MIT; Python and dependency notices are
retained separately. Read the complete model license before redistributing.

`content/curated-speech-lock.json` pins source URLs, byte sizes and SHA-256 for
the model, two styles, Python runtime and dependency wheels. Run
`scripts/fetch_curated_speech.py` after the legacy bootstrap to install them.
The script verifies the inputs and publishes the manifest last. Runtime workers
use the packaged Python with isolated imports and `auto_download=False`; no
account, cloud synthesis or external Python installation is required. The
current deployment is Windows x64 only. Legacy Piper bundles have separate
licenses, including VIVOS non-commercial conditions, and remain in the bundle.

The model supports Vietnamese and seven other requested UI languages;
Filipino is not supported. UI language and document language stay independent.
Unsupported-language selection must not imply correct pronunciation.
The chosen preset is saved per document language. A one-time migration selects
the new recommended preset instead of silently retaining the old VIVOS choice;
subsequent explicit choices are preserved, including backup/restore.

The worker uses eight generation steps, four CPU threads, 44.1 kHz mono output
and a warm model shared between the two presets. Reading chunks are bounded to
180 characters for this model to limit synthesis latency, with sentence and
paragraph boundaries preferred. Speech is generated locally before playback;
slower machines can have a noticeable preparation delay between chunks. There
is currently no look-ahead audio generation. Sample rate alone does not prove
naturalness, correct religious pronunciation or a calm delivery.

Automated tests generate different real WAV data for M1 and F1 without audible
playback, and check selection migration/persistence. Human listening acceptance
is still required; no claim that the robotic quality is fully solved is made.
