"""Download the source-identified public-domain assets used by the community pages."""
from pathlib import Path
from urllib.request import Request, urlopen
from urllib.parse import quote
import hashlib
import json

ROOT = Path(__file__).resolve().parents[1]
FILES = [
    ("The_Book_of_Common_Prayer.pdf", "content/books/book-of-common-prayer-1892.pdf"),
    ("Saint_François_d'Assise_par_Francisco_de_Zurbaran.jpg", "assets/saints/francis.jpg"),
    ("Sandro_Botticelli_-_St_Augustine_-_WGA02709.jpg", "assets/saints/augustine.jpg"),
    ("Icon_Life_of_Saint_Sergius_of_Radonesh_19c.jpg", "assets/saints/sergius.jpg"),
]

def main():
    manifest = []
    for name, target in FILES:
        key = hashlib.md5(name.encode()).hexdigest()
        url = f"https://upload.wikimedia.org/wikipedia/commons/{key[0]}/{key[:2]}/{quote(name)}"
        path = ROOT / target
        path.parent.mkdir(parents=True, exist_ok=True)
        if not path.exists():
            request = Request(url, headers={"User-Agent": "LumenReader/0.3"})
            with urlopen(request, timeout=120) as response:
                data = response.read()
            if target.endswith('.pdf') and not data.startswith(b'%PDF-'):
                raise RuntimeError('Not a PDF: ' + name)
            path.write_bytes(data)
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        manifest.append({"file": target, "source": "https://commons.wikimedia.org/wiki/File:" + quote(name), "sha256": digest, "rights": "Public-domain status documented on the source page; see content/saints.json and book catalog for attribution."})
        print(target, digest, flush=True)
    (ROOT / 'content/community-assets.json').write_text(json.dumps(manifest, indent=2, ensure_ascii=False), encoding='utf-8')

if __name__ == '__main__':
    main()
