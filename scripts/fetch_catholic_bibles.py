"""Fetch complete publisher PDFs, validate with PDFium, retain source receipts."""
from pathlib import Path
from urllib.request import Request, urlopen
import ctypes
import hashlib
import json

ROOT = Path(__file__).resolve().parents[1]
ITEMS = [
    ('douay-rheims-1899.pdf', 'Douay-Rheims 1899', 'engDRA', 1899,
     'Historical Catholic translation from the Latin Vulgate. Public Domain as declared by eBible.org. Unmodified publisher PDF; not a claim of current local liturgical authorization.'),
    ('world-english-bible-catholic.pdf', 'World English Bible · Catholic book order', 'eng-web-c', 2026,
     'Public Domain as declared by eBible.org. Includes the traditional Catholic book set and order. Not a claim of ecclesiastical approval or authorization for Catholic liturgy.')
]

def main():
    folder = ROOT / 'content/books'
    catalog = json.loads((folder / 'sources.json').read_text(encoding='utf-8-sig'))
    pdf = ctypes.CDLL(str(ROOT / '.tools/pdfium/bin/pdfium.dll'))
    pdf.FPDF_LoadMemDocument64.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_char_p]
    pdf.FPDF_LoadMemDocument64.restype = ctypes.c_void_p
    pdf.FPDF_GetPageCount.argtypes = [ctypes.c_void_p]
    pdf.FPDF_CloseDocument.argtypes = [ctypes.c_void_p]
    pdf.FPDF_InitLibrary()
    for filename, title, ident, year, rights in ITEMS:
        path = folder / filename
        url = f'https://ebible.org/pdf/{ident}/{ident}_all.pdf'
        if path.exists():
            data = path.read_bytes()
        else:
            with urlopen(Request(url, headers={'User-Agent': 'LumenReader/0.4'}), timeout=180) as response:
                data = response.read(100 * 1024 * 1024 + 1)
        if len(data) > 100 * 1024 * 1024 or not data.startswith(b'%PDF-'):
            raise RuntimeError('Invalid publisher PDF')
        digest = hashlib.sha256(data).hexdigest()
        previous = next((item for item in catalog if item['file'] == filename), None)
        if previous and previous['sha256'] != digest:
            raise RuntimeError('Edition changed: review source before updating')
        buffer = ctypes.create_string_buffer(data)
        document = pdf.FPDF_LoadMemDocument64(buffer, len(data), None)
        if not document: raise RuntimeError('Unreadable PDF')
        pages = pdf.FPDF_GetPageCount(document)
        pdf.FPDF_CloseDocument(document)
        if pages < 1000: raise RuntimeError('Unexpected incomplete edition')
        temporary = path.with_suffix('.pdf.download')
        temporary.write_bytes(data)
        temporary.replace(path)
        entry = dict(file=filename, title=title, displayTitle=title, year=year, language='English',
                     tradition='catholic', category='scripture', source=f'https://ebible.org/{ident}/',
                     download=url, rights=rights + ' Download snapshot: November 2026.', pages=pages, sha256=digest)
        catalog = [item for item in catalog if item['file'] != filename] + [entry]
        print(title, pages, digest, flush=True)
    pdf.FPDF_DestroyLibrary()
    (folder / 'sources.json').write_text(json.dumps(catalog, ensure_ascii=False, indent=2), encoding='utf-8')

if __name__ == '__main__': main()
