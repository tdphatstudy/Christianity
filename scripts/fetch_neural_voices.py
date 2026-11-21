"""Fetch an independent Piper CLI and source-identified offline voice packs."""
from pathlib import Path, PurePosixPath
from urllib.request import Request, urlopen
import hashlib
import json
import zipfile

ROOT = Path(__file__).resolve().parents[1]
TARGET = ROOT / '.tools/neural'
RELEASE = 'https://github.com/rhasspy/piper/releases/download/2023.11.14-2/piper_windows_amd64.zip'
RUNTIME_SHA256 = 'f3c58906402b24f3a96d92145f58acba6d86c9b5db896d207f78dc80811efcea'
MODEL_REVISION = 'e9ab671f2a0e50a701b34361136ba3e6a3a9eb0c'
MODELS = [
    ('vivos', 'vi/vi_VN/vivos/x_low', 'vi_VN-vivos-x_low', 'vi-VN', 'VIVOS', 'CC BY-NC-SA 4.0; personal/non-commercial voice pack', [0, 1, 2]),
    ('ljspeech', 'en/en_US/ljspeech/medium', 'en_US-ljspeech-medium', 'en-US', 'LJSpeech', 'Public-domain source dataset; MIT model repository', [0]),
]

def get(url):
    with urlopen(Request(url, headers={'User-Agent': 'Lumen-offline-reader/0.4'}), timeout=180) as response:
        return response.read()

def main():
    TARGET.mkdir(parents=True, exist_ok=True)
    archive = TARGET / 'piper.zip'
    if not archive.exists(): archive.write_bytes(get(RELEASE))
    if hashlib.sha256(archive.read_bytes()).hexdigest() != RUNTIME_SHA256:
        raise RuntimeError('Runtime archive differs from reviewed snapshot')
    with zipfile.ZipFile(archive) as bundle:
        for entry in bundle.infolist():
            path = PurePosixPath(entry.filename.replace('\\', '/'))
            if path.is_absolute() or '..' in path.parts or ':' in entry.filename:
                raise RuntimeError('Unsafe runtime archive path')
        bundle.extractall(TARGET)
    revision = MODEL_REVISION
    voices = []
    records = [{'url': RELEASE, 'sha256': hashlib.sha256(archive.read_bytes()).hexdigest()}]
    for ident, folder, name, language, label, rights, speakers in MODELS:
        destination = TARGET / 'voices' / ident
        destination.mkdir(parents=True, exist_ok=True)
        listing = json.loads(get(f'https://huggingface.co/api/models/rhasspy/piper-voices/tree/{revision}/{folder}'))
        index = {item['path'].split('/')[-1]: item for item in listing}
        for filename in [name + '.onnx', name + '.onnx.json', 'MODEL_CARD']:
            url = f'https://huggingface.co/rhasspy/piper-voices/resolve/{revision}/{folder}/{filename}'
            expected = index[filename].get('lfs', {}).get('oid')
            path = destination / filename
            if not path.exists() or (expected and hashlib.sha256(path.read_bytes()).hexdigest() != expected):
                data = get(url)
                if expected and hashlib.sha256(data).hexdigest() != expected: raise RuntimeError('Model LFS checksum mismatch')
                temporary = path.with_suffix(path.suffix + '.download')
                temporary.write_bytes(data)
                temporary.replace(path)
            records.append({'file': str(path.relative_to(TARGET)).replace('\\', '/'), 'url': url, 'sha256': hashlib.sha256(path.read_bytes()).hexdigest(), 'rights': rights})
        for speaker in speakers:
            voices.append({'id': f'{ident}:{speaker}', 'name': f'{label} {speaker + 1:02d}', 'locale': language,
                           'label': f'{label} {speaker + 1:02d} · {language} · neural' + (' · cá nhân' if ident == 'vivos' else ''),
                           'model': f'{ident}/{name}.onnx', 'config': f'{ident}/{name}.onnx.json',
                           'speaker': speaker, 'rights': rights, 'source': f'https://huggingface.co/rhasspy/piper-voices/tree/{revision}/{folder}'})
        print(ident, 'ready', flush=True)
    (TARGET / 'voices/manifest.json').write_text(json.dumps(voices, ensure_ascii=False, indent=2), encoding='utf-8')
    (TARGET / 'sources.json').write_text(json.dumps(records, ensure_ascii=False, indent=2), encoding='utf-8')
    print('Offline neural packs ready', flush=True)

if __name__ == '__main__': main()
