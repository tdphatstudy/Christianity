"""Fetch a pinned PDFium runtime and a public-domain historical prayer book.
All downloads are confined to this project; no global installation.
"""
from pathlib import Path
import hashlib, io, json, tarfile, urllib.request

ROOT = Path(__file__).resolve().parents[1]
def get(url):
    request = urllib.request.Request(url, headers={"User-Agent": "LumenReader/0.2 (desktop reader development)"})
    with urllib.request.urlopen(request, timeout=120) as response:
        return response.read()

def main():
    runtime = ROOT / '.tools' / 'pdfium'
    runtime.mkdir(parents=True, exist_ok=True)
    meta = json.loads(get('https://api.github.com/repos/bblanchon/pdfium-binaries/releases/tags/chromium/8152'))
    asset = next(a for a in meta['assets'] if a['name'] == 'pdfium-win-x64.tgz')
    data = get(asset['browser_download_url'])
    digest = hashlib.sha256(data).hexdigest()
    if asset.get('digest') != 'sha256:' + digest:
        raise RuntimeError('PDFium download digest does not match release metadata')
    with tarfile.open(fileobj=io.BytesIO(data), mode='r:gz') as archive:
        for member in archive.getmembers():
            target = (runtime / member.name).resolve()
            if not target.is_relative_to(runtime.resolve()) or member.issym() or member.islnk():
                raise RuntimeError('Unsafe archive member')
        archive.extractall(runtime)
    (runtime / 'release.json').write_text(json.dumps({'tag':meta['tag_name'], 'url':asset['browser_download_url'], 'sha256':digest}, indent=2))
    import urllib.parse
    books = ROOT / 'content' / 'books'
    catalog = json.loads((books / 'sources.json').read_text(encoding='utf-8'))
    for book in catalog:
        path = books / book['file']
        if path.exists() and hashlib.sha256(path.read_bytes()).hexdigest() == book['sha256']:
            continue
        url = book.get('download')
        if not url:
            filename = book['source'].split('File:', 1)[1].replace(' ', '_')
            key = hashlib.md5(filename.encode()).hexdigest()
            url = 'https://upload.wikimedia.org/wikipedia/commons/' + key[0] + '/' + key[:2] + '/' + urllib.parse.quote(filename)
        data = get(url)
        if not data.startswith(b'%PDF-') or hashlib.sha256(data).hexdigest() != book['sha256']:
            raise RuntimeError('Book download checksum mismatch: ' + book['file'])
        path.write_bytes(data)
    print('PDFium verified; prayer book ready', flush=True)

if __name__ == '__main__':
    main()
