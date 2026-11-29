"""Install the pinned offline Vietnamese KorvaTTS voices; publish the manifest last.

Run after fetch_curated_speech.py (it supplies the embedded Python runtime).
``--from <folder>`` reuses a verified local copy, for example the ``.tools`` folder of
another project that already ran its Korva setup; otherwise files are downloaded from
the pinned PyPI and Hugging Face URLs. Every file is checked against its SHA-256.
"""
import argparse
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import shutil
from urllib.request import Request, urlopen
import zipfile

ROOT = Path(__file__).resolve().parents[1]
TARGET = ROOT / '.tools/neural'
CACHE = ROOT / '.tools/korva-cache'
VOICES = [('huu_dat', 'Male · deep, calm', 'Nam · trầm ấm (Hữu Đạt)', True),
          ('quang_huy', 'Male · deep', 'Nam · chững chạc (Quang Huy)', False),
          ('phuong_linh', 'Female · low, gentle', 'Nữ · dịu trầm (Phương Linh)', False)]


def digest(data):
    return hashlib.sha256(data).hexdigest()


def relative(name):
    path = PurePosixPath(name)
    if path.is_absolute() or '..' in path.parts or ':' in name:
        raise ValueError('Unsafe path: ' + name)
    return path


def download(record):
    CACHE.mkdir(parents=True, exist_ok=True)
    destination = CACHE / record['file'].replace('/', '_')
    if destination.is_file() and digest(destination.read_bytes()) == record['sha256']:
        return destination.read_bytes()
    print('Downloading', record['file'], record['bytes'], 'bytes', flush=True)
    with urlopen(Request(record['url'], headers={'User-Agent': 'LumenOfflineReader/0.4'}), timeout=600) as response:
        data = response.read(record['bytes'] + 1)
    if len(data) != record['bytes'] or digest(data) != record['sha256']:
        raise ValueError('Pinned speech resource failed verification: ' + record['file'])
    destination.write_bytes(data)
    return data


def verified(data, expected, name):
    if digest(data) != expected:
        raise ValueError('SHA-256 mismatch: ' + name)
    return data


def package_files(lock, local):
    """Yield (relative path, bytes) for the pure-Python korvatts package."""
    if local:
        for site in (local / 'korva-venv/Lib/site-packages', local):
            if (site / 'korvatts/__init__.py').is_file():
                for name, expected in lock['installed'].items():
                    yield name, verified((site / relative(name)).read_bytes(), expected, name)
                return
    wheel = zipfile.ZipFile(io.BytesIO(download(lock['wheel'])))
    for name, expected in lock['installed'].items():
        yield name, verified(wheel.read(name), expected, name)


def asset(record, local):
    if local:
        for base in (local / 'korva-assets', local):
            candidate = base / relative(record['file'])
            if candidate.is_file():
                return verified(candidate.read_bytes(), record['sha256'], record['file'])
    return download(record)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--from', dest='local', type=Path, help='verified local copy to reuse')
    local = parser.parse_args().local
    lock = json.loads((ROOT / 'content/korva-speech-lock.json').read_text(encoding='utf-8'))
    modern = TARGET / 'modern'
    site = modern / 'python/Lib/site-packages'
    manifest_path = TARGET / 'voices/manifest.json'
    if not (modern / 'python/python.exe').is_file() or not manifest_path.is_file():
        raise SystemExit('Run scripts/fetch_curated_speech.py first.')
    for name, data in package_files(lock, local):
        destination = site / relative(name)
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_bytes(data)
    for record in lock['model']['files']:
        destination = TARGET / 'voices/korva' / relative(record['file'])
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_bytes(asset(record, local))
        print('Verified', record['file'], flush=True)
    for script, name in (('local_speech_worker.py', 'worker.py'), ('speech_prosody.py', 'speech_prosody.py')):
        shutil.copyfile(ROOT / 'scripts' / script, modern / name)
    notices = modern / 'notices/korva'
    shutil.copytree(ROOT / 'licenses/korva', notices, dirs_exist_ok=True)
    shutil.copyfile(ROOT / 'content/korva-speech-lock.json', notices / 'sources.json')
    previous = json.loads(manifest_path.read_text(encoding='utf-8'))
    voices = [p for p in previous if not p['id'].startswith('korva:')]
    for speaker, (name, en, vi, recommended) in enumerate(VOICES):
        voices.append(dict(id='korva:' + name, name=en, label=en, labelEn=en, labelVi=vi,
                           locale='vi-VN', languages=['vi'], runtime='korva', curated=True,
                           tier=2, recommended=recommended, model='korva/onnx/tts.json',
                           config='korva/voice_styles/' + name + '.json', speaker=speaker,
                           rights='KorvaTTS · Apache-2.0 · synthetic voice, not a recording of any person',
                           source=lock['model']['source'] + '/tree/' + lock['model']['revision']))
    temporary = manifest_path.with_suffix('.json.prepared')
    temporary.write_text(json.dumps(voices, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    temporary.replace(manifest_path)
    print('Published three Vietnamese Korva voice profiles', flush=True)


if __name__ == '__main__':
    main()
