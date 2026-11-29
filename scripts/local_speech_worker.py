"""Local JSON-lines adapter for the curated offline voices (KorvaTTS and Supertonic 3).

Stdout is protocol only: one completed WAV path per request, in request order. No
downloads or server. The Qt process owns cancellation, look-ahead and the private
temporary output directory.
"""
import argparse
import contextlib
import hashlib
import json
import os
from pathlib import Path
import sys
import uuid
import wave

import numpy as np

# Isolated mode does not put the script's own folder on the import path.
sys.path.append(str(Path(__file__).resolve().parent))
from speech_prosody import finish_phrase, split_phrases  # noqa: E402

# Flow-matching steps. More steps are smoother but slower than a laptop CPU can read.
KORVA_STEPS = 12
KORVA_VOICES = ('huu_dat', 'quang_huy', 'phuong_linh')
SUPERTONIC_STYLES = ('M1', 'F1')


def thread_count():
    # More threads than performance cores makes ONNX Runtime markedly slower.
    return max(2, min(4, (os.cpu_count() or 8) // 2))


def pace(rate):
    """Map the listener's -0.6..0.6 pace to (speech speed, base pause in seconds)."""
    speed = min(1.25, max(0.7, 0.92 + rate * 0.45))
    pause = min(0.95, max(0.25, 0.6 - rate * 0.8))
    return speed, pause


class Korva:
    def __init__(self, assets):
        from korvatts import TTS

        self.engine = TTS(assets_dir=assets, auto_download=False, device='cpu',
                          num_threads=thread_count())
        self.sample_rate = self.engine.sample_rate

    def render(self, text, speaker, lang, rate):
        speed, pause = pace(rate)
        pieces = []
        for phrase, multiplier in split_phrases(text):
            # A fixed seed per phrase keeps a repeated prayer sounding the same.
            seed = int.from_bytes(hashlib.sha256(phrase.encode('utf-8')).digest()[:4], 'little')
            audio, _ = self.engine.synthesize(phrase, voice=KORVA_VOICES[speaker], lang='vi',
                                              total_steps=KORVA_STEPS, speed=speed,
                                              silence_between_chunks=0.2, seed=seed)
            pieces.append(finish_phrase(audio, self.sample_rate, pause * multiplier, rate <= 0.05))
        if not pieces:
            raise ValueError('Nothing to read')
        return np.concatenate(pieces)


class Supertonic:
    def __init__(self, assets):
        from supertonic import TTS

        self.engine = TTS(model='supertonic-3', model_dir=assets, auto_download=False,
                          intra_op_num_threads=4, inter_op_num_threads=1)
        self.styles = [self.engine.get_voice_style(name) for name in SUPERTONIC_STYLES]
        self.sample_rate = self.engine.sample_rate

    def render(self, text, speaker, lang, rate):
        speed, pause = pace(rate)
        # Read document text as text, not model expression/control tags.
        text = text.replace('<', ' ').replace('>', ' ')
        audio, _ = self.engine.synthesize(text, voice_style=self.styles[speaker], lang=lang,
                                          total_steps=12, speed=speed, verbose=False)
        return finish_phrase(audio, self.sample_rate, pause, False)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--runtime', choices=('korva', 'supertonic3'), required=True)
    parser.add_argument('--assets', required=True)
    parser.add_argument('--output-dir', required=True)
    args = parser.parse_args()
    destination = Path(args.output_dir).resolve(strict=True)
    kind = Korva if args.runtime == 'korva' else Supertonic
    voices = len(KORVA_VOICES if kind is Korva else SUPERTONIC_STYLES)
    with contextlib.redirect_stdout(sys.stderr):
        engine = kind(args.assets)
    for raw in sys.stdin.buffer:
        if len(raw) > 16384:
            raise ValueError('Speech request too large')
        request = json.loads(raw.decode('utf-8'))
        text = request['text']
        speaker = request.get('speaker_id', 0)
        rate = float(request.get('rate', 0.0))
        if not isinstance(text, str) or not text.strip() or len(text) > 2000:
            raise ValueError('Invalid speech text')
        if speaker not in range(voices) or not -0.6 <= rate <= 0.6:
            raise ValueError('Invalid voice configuration')
        with contextlib.redirect_stdout(sys.stderr):
            audio = engine.render(text, speaker, request.get('lang', 'vi'), rate)
        samples = np.asarray(audio).flatten()
        if not samples.size or not np.isfinite(samples).all():
            raise ValueError('Invalid generated audio')
        pcm = (np.clip(samples, -1, 1) * 32767).astype('<i2').tobytes()
        path = destination / (uuid.uuid4().hex + '.wav')
        with wave.open(str(path), 'wb') as output:
            output.setnchannels(1)
            output.setsampwidth(2)
            output.setframerate(engine.sample_rate)
            output.writeframes(pcm)
        print(str(path), flush=True)


if __name__ == '__main__':
    main()
