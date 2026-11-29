"""Install pinned offline male/female Supertonic 3 voices; publish manifest last."""
import hashlib
import json
from pathlib import Path, PurePosixPath
import shutil
from urllib.request import Request, urlopen
import zipfile

ROOT = Path(__file__).resolve().parents[1]
TARGET = ROOT / '.tools/neural'
CACHE = ROOT / '.tools/curated-speech-cache'


def verified(record, candidates):
    name = record['file'].replace('/', '_')
    destination = CACHE / name
    for candidate in [destination, *candidates]:
        if candidate.is_file():
            data = candidate.read_bytes()
            if hashlib.sha256(data).hexdigest() == record['sha256']:
                destination.write_bytes(data)
                return destination
    with urlopen(Request(record['url'], headers={'User-Agent': 'LumenOfflineReader/0.4'}), timeout=180) as response:
        data = response.read(record['bytes'] + 1)
    if len(data) != record['bytes'] or hashlib.sha256(data).hexdigest() != record['sha256']:
        raise ValueError('Pinned speech resource failed verification: ' + record['file'])
    destination.write_bytes(data)
    return destination


def extract(archive, destination):
    with zipfile.ZipFile(archive) as bundle:
        for entry in bundle.namelist():
            path = PurePosixPath(entry.replace('\\', '/'))
            if path.is_absolute() or '..' in path.parts or ':' in entry:
                raise ValueError('Unsafe archive member')
        bundle.extractall(destination)


def main():
    CACHE.mkdir(parents=True, exist_ok=True)
    lock = json.loads((ROOT / 'content/curated-speech-lock.json').read_text(encoding='utf-8'))
    modern = TARGET / 'modern'
    python = modern / 'python'
    archive = verified(lock['python'], [ROOT / '.tools/neural-modern/downloads' / lock['python']['file']])
    extract(archive, python)
    (python / 'python313._pth').write_text('python313.zip\n.\nLib/site-packages\nimport site\n', encoding='utf-8')
    for wheel in lock['wheels']:
        archive = verified(wheel, [ROOT / '.tools/supertonic-review/wheels' / wheel['file']])
        extract(archive, python / 'Lib/site-packages')
        print('Installed', wheel['name'], wheel['version'], flush=True)
    for item in lock['model']['files']:
        relative = PurePosixPath(item['file'])
        if relative.is_absolute() or '..' in relative.parts:
            raise ValueError('Unsafe model path')
        cached = verified(item, [ROOT / '.tools/supertonic-review/model' / item['file']])
        destination = TARGET / 'voices/supertonic' / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(cached, destination)
    shutil.copyfile(ROOT / 'scripts/local_speech_worker.py', modern / 'worker.py')
    shutil.copyfile(ROOT / 'scripts/speech_prosody.py', modern / 'speech_prosody.py')
    (modern / 'notices').mkdir(exist_ok=True)
    shutil.copyfile(ROOT / 'content/curated-speech-lock.json', modern / 'notices/sources.json')
    shutil.copyfile(TARGET / 'voices/supertonic/LICENSE', modern / 'notices/OpenRAIL-M.txt')
    (modern / 'notices/READ-ME.txt').write_text(
        'Lumen curated synthetic voices: Supertonic 3 presets M1 and F1.\n'
        'These are AI-generated voices, not recordings or endorsements by clergy or public figures.\n'
        'Model weights and voice styles: BigScience Open RAIL-M; full license attached.\n'
        'All use is subject to that license, including its use-based restrictions.\n'
        'SDK: Supertonic 1.3.1 (MIT). Python: PSF license.\n'
        'Dependencies retain their dist-info licenses and notices under python/Lib/site-packages.\n'
        'Original model files are unchanged; two of ten provided styles are selected.\n'
        'No automatic network downloads occur during synthesis.\n', encoding='utf-8')
    manifest_path = TARGET / 'voices/manifest.json'
    previous = json.loads(manifest_path.read_text(encoding='utf-8')) if manifest_path.exists() else []
    voices = [p for p in previous if not p['id'].startswith('supertonic:')]
    languages = 'en ko ja ar bg cs da de el es et fi fr hi hr hu id it lt lv nl pl pt ro ru sk sl sv tr uk vi'.split()
    for speaker, name, en, vi in [(0, 'M1', 'Male · gentle', 'Nam · hiền hòa'),
                                   (1, 'F1', 'Female · gentle', 'Nữ · dịu dàng')]:
        voices.append(dict(id='supertonic:' + name, name=en, label=en,
                           labelEn=en, labelVi=vi, locale='vi-VN', languages=languages,
                           runtime='supertonic3', curated=True, recommended=speaker == 0,
                           model='supertonic/onnx/tts.json', config='supertonic/voice_styles/' + name + '.json',
                           speaker=speaker, rights='Supertonic 3 · BigScience Open RAIL-M · synthetic voice',
                           source='https://huggingface.co/Supertone/supertonic-3/tree/' + lock['model']['revision']))
    temporary = manifest_path.with_suffix('.json.prepared')
    temporary.write_text(json.dumps(voices, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    temporary.replace(manifest_path)
    print('Published two curated voice profiles', flush=True)


if __name__ == '__main__':
    main()
