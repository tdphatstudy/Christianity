"""Fetch reviewed museum images; verify the exact pinned bytes, also when cached.

Uses the museum's own Open Content download rather than a thumbnail or an
unverified substitute. --verify-only performs no network requests.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import tempfile
from urllib.request import Request, urlopen

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify-only', action='store_true')
    args = parser.parse_args()
    manifest = json.loads((ROOT / 'content/saint-artwork.json').read_text(encoding='utf-8'))
    for item in manifest:
        target = (ROOT / item['file']).resolve()
        target.relative_to((ROOT / 'assets/saints').resolve())
        if target.exists():
            data = target.read_bytes()
        elif args.verify_only:
            raise ValueError('Missing artwork: ' + item['file'])
        else:
            request = Request(item['download'], headers={'User-Agent': 'LumenDesktop/0.3 (Open Content download)'})
            with urlopen(request, timeout=45) as response:
                data = response.read(item['bytes'] + 1)
        if len(data) != item['bytes'] or hashlib.sha256(data).hexdigest() != item['sha256']:
            raise ValueError('Artwork failed pinned checksum/size: ' + item['file'])
        if not target.exists():
            target.parent.mkdir(parents=True, exist_ok=True)
            temporary = None
            try:
                with tempfile.NamedTemporaryFile(dir=target.parent, prefix='artwork-', suffix='.download', delete=False) as stream:
                    temporary = Path(stream.name)
                    stream.write(data)
                os.replace(temporary, target)
            finally:
                if temporary is not None and temporary.exists():
                    temporary.unlink()
        print('Verified:', item['file'], flush=True)


if __name__ == '__main__':
    main()
