"""Import the source-identified historical Vietnamese Catholic prayer book."""
from pathlib import Path
from urllib.request import Request, urlopen
from urllib.parse import urlencode, quote
from urllib.error import HTTPError
import ctypes
import hashlib
import json

ROOT = Path(__file__).resolve().parents[1]
TITLE = 'File:Sách kinh địa phận Vinh 1932.pdf'
FILENAME = 'sach-kinh-dia-phan-vinh-1932.pdf'

def get(url):
    with urlopen(Request(url, headers={'User-Agent': 'LumenReader/0.4'}), timeout=120) as response:
        return response.read(80 * 1024 * 1024 + 1)

def main():
    api = 'https://commons.wikimedia.org/w/api.php?'
    metadata = json.loads(get(api + urlencode(dict(action='query', format='json', prop='imageinfo|revisions',
                    iiprop='url|extmetadata|sha1', rvprop='content', rvslots='main', titles=TITLE))))
    page = next(iter(metadata['query']['pages'].values()))
    rationale = page['revisions'][0]['slots']['main']['*']
    if '{{PD-Vietnam}}' not in rationale or '{{PD-1996|country=Vietnam}}' not in rationale:
        raise RuntimeError('Source licensing rationale changed; review before distribution')
    info = page['imageinfo'][0]
    path = ROOT / 'content/books' / FILENAME
    catalog_path = path.parent / 'sources.json'
    catalog = json.loads(catalog_path.read_text(encoding='utf-8'))
    if path.exists():
        data = path.read_bytes()
    else:
        try:
            data = get(info['url'])
        except HTTPError as error:
            if error.code != 429: raise
            # Original institutional source named in the Commons credit.
            data = get('https://dlib.vuc.vn/files/original/9e12042a379c76c0b713526a9d26586ff1fdaf57.pdf')
    if hashlib.sha1(data).hexdigest() != info['sha1']:
        raise RuntimeError('Source PDF differs from the Commons-identified edition')
    if not data.startswith(b'%PDF-') or len(data) > 80 * 1024 * 1024:
        raise RuntimeError('Invalid or oversized source PDF')
    digest = hashlib.sha256(data).hexdigest()
    previous = next((item for item in catalog if item['file'] == FILENAME), None)
    if previous and previous['sha256'] != digest:
        raise RuntimeError('Edition changed; retain the current book until reviewed')
    pdf = ctypes.CDLL(str(ROOT / '.tools/pdfium/bin/pdfium.dll'))
    pdf.FPDF_InitLibrary()
    pdf.FPDF_LoadMemDocument64.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_char_p]
    pdf.FPDF_LoadMemDocument64.restype = ctypes.c_void_p
    pdf.FPDF_GetPageCount.argtypes = [ctypes.c_void_p]
    pdf.FPDF_CloseDocument.argtypes = [ctypes.c_void_p]
    buffer = ctypes.create_string_buffer(data)
    document = pdf.FPDF_LoadMemDocument64(buffer, len(data), None)
    if not document: raise RuntimeError('Unreadable source PDF')
    pages = pdf.FPDF_GetPageCount(document)
    pdf.FPDF_CloseDocument(document)
    pdf.FPDF_DestroyLibrary()
    if not 100 <= pages <= 1500: raise RuntimeError('Unexpected incomplete edition')
    path.write_bytes(data)
    source = 'https://commons.wikimedia.org/wiki/' + quote(TITLE.replace(' ', '_'))
    entry = dict(file=FILENAME, title='Sách kinh địa phận Vinh · 1932', displayTitle='Sách kinh địa phận Vinh · 1932',
                 year=1932, language='Tiếng Việt', tradition='catholic', category='prayer', source=source,
                 download=info['url'], pages=pages, sha256=digest,
                 rights='Historical Vietnamese Catholic prayer book, third printing, 11 April 1932; unknown author. '
                        'Source marks PD-Vietnam and PD-1996 (Vietnam). Original scan retained unchanged. '
                        'Historical spelling and devotional practice; not a current approved liturgical edition. '
                        'Other territories require review. Source/license checked 17 November 2026.')
    catalog = [item for item in catalog if item['file'] != FILENAME] + [entry]
    catalog_path.write_text(json.dumps(catalog, ensure_ascii=False, indent=2), encoding='utf-8')
    (path.parent / 'vinh-1932-source-metadata.json').write_text(json.dumps(metadata, ensure_ascii=False, indent=2), encoding='utf-8')
    print(pages, 'pages;', digest, flush=True)

if __name__ == '__main__': main()
