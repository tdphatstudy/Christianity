"""Turn prayer and scripture text into breath-sized phrases and finish audio like a calm reading.

Pure text/NumPy code (no model needed) so it can be tested on its own. Adapted from the
BuddhistChain reader: the synthesizer on its own collapses line breaks and packs long
passages into one utterance, which sounds rushed and flat.
"""

import re
import unicodedata

import numpy as np

# Pause after a phrase, as a multiple of the listener's base pause.
PAUSE_COMMA = 0.55
PAUSE_LINE = 1.0
PAUSE_CLAUSE = 1.1
PAUSE_SENTENCE = 1.6
PAUSE_HEADING = 2.0

# Join short pieces until a phrase carries enough words to keep its melody.
MIN_WORDS = 6
MAX_WORDS = 22

# Eth looks like the Vietnamese D-stroke and appears in older digitised books.
_LOOKALIKES = {"Ð": "Đ", "ð": "đ", "…": "...", "—": ", ", "–": ", "}


def clean_text(text):
    text = unicodedata.normalize("NFC", text)
    for source, target in _LOOKALIKES.items():
        text = text.replace(source, target)
    # A bracketed gloss becomes a spoken aside; at the end of a line it needs no closing comma.
    text = re.sub(r"[ \t]*[(\[]\s*([^()\[\]]*?)\s*[)\]](?=[ \t]*$)", r", \1", text,
                  flags=re.MULTILINE)
    text = re.sub(r"[ \t]*[(\[]\s*([^()\[\]]*?)\s*[)\]]", r", \1,", text)
    text = re.sub(r"[\"“”‘’«»*_#|<>]", "", text)
    text = re.sub(r",[ \t]*(?=[,.;:!?])", "", text)
    return re.sub(r"[ \t]+", " ", text).strip()


def _words(text):
    return len(text.split())


def _split_long(piece):
    """Break an over-long sentence at commas, then at word boundaries as a last resort."""
    if _words(piece) <= MAX_WORDS:
        return [piece]
    result, current = [], ""
    for part in re.split(r"(?<=,)\s+", piece):
        if current and _words(current) + _words(part) > MAX_WORDS:
            result.append(current)
            current = part
        else:
            current = (current + " " + part).strip()
    if current:
        result.append(current)
    final = []
    for part in result:
        words = part.split()
        while len(words) > MAX_WORDS:
            # Never leave a one or two word stub that the model would blurt out.
            cut = MAX_WORDS if len(words) - MAX_WORDS >= 4 else len(words) // 2
            final.append(" ".join(words[:cut]))
            words = words[cut:]
        final.append(" ".join(words))
    return final


def _pause_for(piece):
    last = piece.rstrip()[-1:]
    if last in ".!?":
        return PAUSE_SENTENCE
    if last in ";:":
        return PAUSE_CLAUSE
    if last == ",":
        return PAUSE_COMMA
    return PAUSE_LINE


def split_phrases(text):
    """Return ``[(phrase, pause_multiplier), ...]`` in reading order."""
    phrases = []
    for block in re.split(r"\n\s*\n+", clean_text(text)):
        lines = [line.strip() for line in block.split("\n") if line.strip()]
        pending = ""
        for index, line in enumerate(lines):
            # A short first line with no closing punctuation is a title.
            if (index == 0 and len(lines) > 1 and line[-1] not in ".!?;:,"
                    and _words(line) <= 10):
                phrases.append((line, PAUSE_HEADING))
                continue
            for sentence in re.split(r"(?<=[.!?;:,])\s+", line):
                pending = (pending + " " + sentence).strip()
                ends_sentence = pending[-1] in ".!?" or (pending[-1] in ";:" and _words(pending) >= 4)
                if ends_sentence or _words(pending) >= MIN_WORDS:
                    pieces = _split_long(pending)
                    phrases.extend((p, _pause_for(p) if p is pieces[-1] else PAUSE_COMMA)
                                   for p in pieces)
                    pending = ""
        if pending:
            phrases.append((pending, _pause_for(pending)))
        if phrases:
            phrase, pause = phrases[-1]
            phrases[-1] = (phrase, max(pause, PAUSE_SENTENCE))
    return [(phrase, pause) for phrase, pause in phrases if re.search(r"\w", phrase)]


def trim_silence(wav, sample_rate, threshold=0.008, keep=0.04):
    """Remove the model's own leading/trailing silence so pauses are ours to decide."""
    frame = max(1, int(sample_rate * 0.01))
    count = len(wav) // frame
    if count == 0:
        return wav
    energy = np.sqrt(np.mean(wav[: count * frame].reshape(count, frame) ** 2, axis=1))
    loud = np.flatnonzero(energy > threshold)
    if not len(loud):
        return wav
    margin = int(sample_rate * keep)
    start = max(0, loud[0] * frame - margin)
    end = min(len(wav), (loud[-1] + 1) * frame + margin * 2)
    return wav[start:end]


def _room(wav, sample_rate, wet):
    """A short, quiet room reflection: takes the dryness off without sounding like an echo."""
    length = int(sample_rate * 0.35)
    rng = np.random.default_rng(11)
    impulse = rng.standard_normal(length) * np.exp(-np.linspace(0.0, 7.0, length))
    impulse[: int(sample_rate * 0.012)] = 0.0
    # Soften the reflections' top end.
    kernel = np.ones(12) / 12.0
    impulse = np.convolve(impulse, kernel, mode="same")
    impulse /= np.sqrt(np.sum(impulse ** 2)) + 1e-9
    size = 1
    while size < len(wav) + length:
        size *= 2
    tail = np.fft.irfft(np.fft.rfft(wav, size) * np.fft.rfft(impulse, size), size)
    tail = tail[: len(wav) + length]
    out = tail * wet
    out[: len(wav)] += wav
    return out


def finish_phrase(wav, sample_rate, pause_seconds, ambience):
    """Trim, level, fade, add the room and the closing pause. Output never clips."""
    wav = np.asarray(wav, dtype=np.float64).reshape(-1)
    wav = trim_silence(wav, sample_rate).copy()
    if not len(wav):
        return np.zeros(int(pause_seconds * sample_rate), dtype=np.float32)
    voiced = wav[np.abs(wav) > 0.02]
    if len(voiced):
        rms = float(np.sqrt(np.mean(voiced ** 2)))
        wav *= min(3.0, 0.13 / (rms + 1e-9))
    fade_in = min(len(wav), int(sample_rate * 0.012))
    fade_out = min(len(wav), int(sample_rate * 0.06))
    wav[:fade_in] *= np.linspace(0.0, 1.0, fade_in)
    wav[-fade_out:] *= np.linspace(1.0, 0.0, fade_out)
    if ambience:
        wav = _room(wav, sample_rate, 0.07)
        spoken = len(wav) - int(sample_rate * 0.35)
        total = max(len(wav), spoken + int(pause_seconds * sample_rate))
    else:
        total = len(wav) + int(pause_seconds * sample_rate)
    out = np.zeros(total, dtype=np.float64)
    out[: len(wav)] = wav
    # Soft knee above 0.8 instead of hard clipping loud syllables.
    knee = 0.8
    over = np.abs(out) > knee
    out[over] = np.sign(out[over]) * (knee + (0.97 - knee) * np.tanh((np.abs(out[over]) - knee) / (0.97 - knee)))
    return out.astype(np.float32)
