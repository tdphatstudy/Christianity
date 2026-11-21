"""Install the matching official Windows Qt speech add-on in this workspace only."""
from pathlib import Path, PurePosixPath
from urllib.request import urlopen
import hashlib
import json
import subprocess

ROOT = Path(__file__).resolve().parents[1]
BASE = "https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/qt6_6112/qt6_6112_mingw/qt.qt6.6112.addons.qtspeech.win64_mingw/"
NAME = "6.11.2-0-202608131017qtspeech-Windows-Windows_11_24H2-Mingw-Windows-Windows_11_24H2-X86_64.7z"

def main():
    target = ROOT / '.tools/qt-speech'
    target.mkdir(parents=True, exist_ok=True)
    metadata = []
    for module in ['qtspeech', 'qtmultimedia']:
        base, name = BASE.replace('qtspeech', module), NAME.replace('qtspeech', module)
        data = urlopen(base + name, timeout=90).read()
        expected = urlopen(base + name + '.sha1', timeout=30).read().decode().strip()
        if hashlib.sha1(data).hexdigest() != expected:
            raise RuntimeError('Official Qt checksum mismatch')
        pins = {'qtspeech': 'aefce93fe97e9a9c335018c5148bd09854facdbc810c7ad0cb321251ec3ca6ce', 'qtmultimedia': '2cba6a2c69169840c8c950f720b2efd409402e92942e67b340d26ceabf051165'}
        if hashlib.sha256(data).hexdigest() != pins[module]:
            raise RuntimeError('Pinned Qt speech version changed')
        archive = target / (module + '.7z')
        archive.write_bytes(data)
        names = subprocess.run(['tar', '-tf', str(archive)], check=True, capture_output=True, text=True).stdout.splitlines()
        for entry in names:
            path = PurePosixPath(entry.replace('\\', '/'))
            if path.is_absolute() or '..' in path.parts or ':' in entry:
                raise RuntimeError('Unsafe archive path')
        subprocess.run(['tar', '-xf', str(archive), '-C', str(target)], check=True)
        metadata.append({'url': base + name, 'sha1': expected, 'sha256': hashlib.sha256(data).hexdigest()})
    (target / 'source.json').write_text(json.dumps(metadata, indent=2), encoding='utf-8')
    print(json.dumps(metadata))

if __name__ == '__main__':
    main()
