"""Fetch source-identified Scripture and liturgy, retaining original PDF notices."""
from pathlib import Path
from urllib.request import Request, urlopen
import ctypes
import hashlib
import json

ROOT = Path(__file__).resolve().parents[1]
PINNED_HASHES = {
    "orthodox-service-book-1906.pdf": "464ccecf498b68bd0a65f728ac08d378ab3132043b832941879c7e90ace8ac7c",
    "world-english-bible-66-books.pdf": "4a3b960d9642c480cda55898a97bb1eeb1769129eb456ef5c5332e73c211ab92",
    "biblica-open-vietnamese-contemporary-bible.pdf": "ff5534b4a1c0872d2bdeffa8cfb40792ff735049c5b0eb80bc4dc17f744f02a0",
}
ITEMS = [
    {
        "file": "orthodox-service-book-1906.pdf",
        "title": "Service Book of the Holy Orthodox-Catholic Apostolic (Greco-Russian) Church",
        "displayTitle": "Orthodox Service Book · 1906",
        "year": 1906, "language": "English", "tradition": "orthodox", "category": "liturgy",
        "source": "https://archive.org/details/servicebookofhol00orth_0",
        "download": "https://ia600402.us.archive.org/6/items/servicebookofhol00orth_0/servicebookofhol00orth_0.pdf",
        "rights": "Historical 1906 English translation by Isabel F. Hapgood (1850–1928). Public domain in the United States (1906 publication); other territories require review. Practices and calendars vary by Orthodox jurisdiction. Not a claim of current local liturgical authorization."
    },
    {
        "file": "world-english-bible-66-books.pdf",
        "title": "World English Bible — Protestant Edition",
        "displayTitle": "World English Bible · 66 books",
        "year": 2026, "language": "English", "tradition": "protestant", "category": "scripture",
        "source": "https://ebible.org/engwebp/",
        "download": "https://ebible.org/pdf/engwebp/engwebp_all.pdf",
        "rights": "Public Domain as declared by eBible.org. Publisher identifies this as the 66-book Protestant Edition. No claim of endorsement by every denomination or of approval for Catholic liturgy. Download snapshot: November 2026."
    },
    {
        "file": "biblica-open-vietnamese-contemporary-bible.pdf",
        "title": "Biblica® Thiên Ban Kinh Thánh Hiện Đại™",
        "displayTitle": "Biblica® Thiên Ban Kinh Thánh Hiện Đại™",
        "year": 2015, "language": "Tiếng Việt", "tradition": "protestant", "category": "scripture",
        "source": "https://ebible.org/details.php?id=vieovcb",
        "download": "https://ebible.org/pdf/vieovcb/vieovcb_all.pdf",
        "rights": "Biblica® Thiên Ban Kinh Thánh Hiện Đại™ / Biblica® Open Vietnamese Contemporary Bible™. Copyright © 1982, 1987, 1994, 2005, 2015 by Biblica, Inc. CC BY-SA 4.0 International: https://creativecommons.org/licenses/by-sa/4.0/ . Unmodified publisher PDF, including original copyright and trademark notices; no endorsement of Lumen implied. Protestant translation, not an approved Catholic liturgical edition. Source: https://ebible.org/details.php?id=vieovcb . Download snapshot: November 2026."
    }
]

def main():
    library = ctypes.CDLL(str(ROOT / '.tools/pdfium/bin/pdfium.dll'))
    library.FPDF_LoadMemDocument64.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_char_p]
    library.FPDF_LoadMemDocument64.restype = ctypes.c_void_p
    library.FPDF_GetPageCount.argtypes = [ctypes.c_void_p]
    library.FPDF_CloseDocument.argtypes = [ctypes.c_void_p]
    library.FPDF_InitLibrary()
    catalog_path = ROOT / 'content/books/sources.json'
    catalog = json.loads(catalog_path.read_text(encoding='utf-8-sig'))
    for item in ITEMS:
        path = catalog_path.parent / item['file']
        if not path.exists():
            request = Request(item['download'], headers={"User-Agent": "LumenReader/0.3"})
            with urlopen(request, timeout=120) as response:
                data = response.read(150 * 1024 * 1024 + 1)
        else:
            data = path.read_bytes()
        if len(data) > 150 * 1024 * 1024 or not data.startswith(b'%PDF-'):
            raise RuntimeError('Invalid or oversized PDF: ' + item['file'])
        digest = hashlib.sha256(data).hexdigest()
        if digest != PINNED_HASHES[item['file']]:
            raise RuntimeError('Publisher file changed; review edition and rights before updating: ' + item['file'])
        buffer = ctypes.create_string_buffer(data)
        doc = library.FPDF_LoadMemDocument64(buffer, len(data), None)
        if not doc:
            raise RuntimeError('Unreadable PDF: ' + item['file'])
        item['pages'] = library.FPDF_GetPageCount(doc)
        library.FPDF_CloseDocument(doc)
        if not path.exists():
            temporary = path.with_suffix('.pdf.download')
            temporary.write_bytes(data)
            temporary.replace(path)
        item['sha256'] = digest
        catalog = [entry for entry in catalog if entry['file'] != item['file']]
        catalog.append(item)
        print(item['file'], item['pages'], item['sha256'], flush=True)
    library.FPDF_DestroyLibrary()
    catalog_path.write_text(json.dumps(catalog, indent=2, ensure_ascii=False), encoding='utf-8')

if __name__ == '__main__':
    main()
