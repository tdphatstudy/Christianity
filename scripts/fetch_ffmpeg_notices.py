"""Retain official FFmpeg notices and matching-version source for Qt's DLLs."""
from pathlib import Path
from urllib.request import Request, urlopen
import hashlib
import json

ROOT = Path(__file__).resolve().parents[1]
TARGET = ROOT / 'licenses/ffmpeg'
FILES = {
    'COPYING.LGPLv2.1': 'https://raw.githubusercontent.com/FFmpeg/FFmpeg/n7.1.5/COPYING.LGPLv2.1',
    'LICENSE.md': 'https://raw.githubusercontent.com/FFmpeg/FFmpeg/n7.1.5/LICENSE.md',
    'ffmpeg-7.1.5-source.tar.gz': 'https://codeload.github.com/FFmpeg/FFmpeg/tar.gz/refs/tags/n7.1.5',
}

def main():
    TARGET.mkdir(parents=True, exist_ok=True)
    records = []
    for filename, url in FILES.items():
        path = TARGET / filename
        if not path.exists():
            with urlopen(Request(url, headers={'User-Agent': 'LumenReader/0.4'}), timeout=180) as response:
                path.write_bytes(response.read())
        records.append(dict(file=filename, url=url, sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
    for filename in ['avcodec-61.dll', 'avformat-61.dll', 'avutil-59.dll', 'swresample-5.dll', 'swscale-8.dll']:
        path = ROOT / '.tools/qt-speech/bin' / filename
        records.append(dict(file=filename, sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
                            origin='Official Qt Multimedia 6.11.2 package; see qt-speech-source.json'))
    (TARGET / 'sources.json').write_text(json.dumps(records, indent=2), encoding='utf-8')
    (TARGET / 'NOTICE.txt').write_text('''FFmpeg 7.1.5, Copyright (c) the FFmpeg developers.
Dynamic libraries supplied unmodified by the official Qt 6.11.2 Windows package.
Binary av_version_info reports 7.1.5; avutil_license reports LGPL version 2.1 or later.
Source archive for this version and license texts accompany these libraries.
Rebuild configuration reported by the binary:
--disable-programs --disable-doc --disable-debug --enable-network --disable-lzma
--enable-pic --disable-vulkan --disable-v4l2-m2m --disable-decoder=truemotion1
--disable-avdevice --disable-avfilter --enable-shared --disable-static
Upstream: https://ffmpeg.org/ ; https://github.com/FFmpeg/FFmpeg/tree/n7.1.5
Lumen loads these replaceable DLLs through Qt Multimedia, without static linking.
Qt's SBOM names 7.1.3 while its build configuration and DLL report 7.1.5;
this notice follows the actual runtime DLL. Keep the upstream SBOM for provenance.
''', encoding='utf-8')
    print('FFmpeg notices, source and binary receipts retained')

if __name__ == '__main__': main()
