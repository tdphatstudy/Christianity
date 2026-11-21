"""Keep notices and dependency source next to the independent local speech tool."""
from pathlib import Path
from urllib.request import Request, urlopen
import hashlib
import json

ROOT = Path(__file__).resolve().parents[1]
TARGET = ROOT / '.tools/neural/notices'
FILES = {
    'piper-MIT.txt': 'https://raw.githubusercontent.com/rhasspy/piper/2023.11.14-2/LICENSE.md',
    'piper-phonemize-MIT.txt': 'https://raw.githubusercontent.com/rhasspy/piper-phonemize/master/LICENSE.md',
    'espeak-ng-GPL.txt': 'https://raw.githubusercontent.com/rhasspy/espeak-ng/0f65aa301e0d6bae5e172cc74197d32a6182200f/COPYING',
    'onnxruntime-MIT.txt': 'https://raw.githubusercontent.com/microsoft/onnxruntime/v1.14.1/LICENSE',
    'onnxruntime-third-party.txt': 'https://raw.githubusercontent.com/microsoft/onnxruntime/v1.14.1/ThirdPartyNotices.txt',
    'fmt-MIT.txt': 'https://raw.githubusercontent.com/fmtlib/fmt/10.0.0/LICENSE.rst',
    'spdlog-MIT.txt': 'https://raw.githubusercontent.com/gabime/spdlog/v1.12.0/LICENSE',
    'json-MIT.txt': 'https://raw.githubusercontent.com/nlohmann/json/v3.11.2/LICENSE.MIT',
    'VIVOS-CC-BY-NC-SA-4.0.txt': 'https://creativecommons.org/licenses/by-nc-sa/4.0/legalcode.txt',
    'espeak-ng-source.zip': 'https://codeload.github.com/rhasspy/espeak-ng/zip/0f65aa301e0d6bae5e172cc74197d32a6182200f',
    'piper-source.zip': 'https://codeload.github.com/rhasspy/piper/zip/refs/tags/2023.11.14-2',
    'piper-phonemize-source.zip': 'https://codeload.github.com/rhasspy/piper-phonemize/zip/refs/heads/master',
}

def main():
    TARGET.mkdir(parents=True, exist_ok=True)
    records = []
    for filename, url in FILES.items():
        path = TARGET / filename
        if not path.exists():
            with urlopen(Request(url, headers={'User-Agent': 'LumenReader/0.4'}), timeout=180) as response:
                data = response.read()
            path.write_bytes(data)
        records.append(dict(file=filename, url=url, sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
        print(filename, flush=True)
    (TARGET / 'sources.json').write_text(json.dumps(records, indent=2), encoding='utf-8')
    (TARGET / 'READ-ME.txt').write_text('''Lumen local offline speech bundle
Piper CLI: rhasspy/piper, release 2023.11.14-2 (MIT project).
Its separate process loads eSpeak NG (GPL-3.0-or-later), piper-phonemize
and ONNX Runtime. Retain all notices and source materials with this tool.
Source snapshots and build recipes are in the adjacent archives.
The archived upstream build used a moving phonemize branch; exact binary
source correspondence remains a public-release review item. Do not treat
this local test bundle as a cleared commercial redistribution.

Vietnamese voice: rhasspy Piper VIVOS x_low, 3 profiles selected from its
65-speaker model. Training data: VIVOS, AILAB, VNU-HCM University of Science,
https://ailab.hcmus.edu.vn/vivos/ ; CC BY-NC-SA 4.0.
Personal/non-commercial use. Model is unmodified. Model card and pinned
download/checksum receipt are in ../voices/vivos and ../sources.json.
This restriction applies even though the app is free and contains no ads.

English voice: rhasspy Piper LJSpeech medium. Training from scratch on the
public-domain LJSpeech dataset, Keith Ito and Linda Johnson.
https://keithito.com/LJ-Speech-Dataset/ ; model card in ../voices/ljspeech.
No endorsement by the speakers, model authors or institutions is implied.
''', encoding='utf-8')

if __name__ == '__main__': main()
