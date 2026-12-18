#!/usr/bin/env python3
"""把 release/ 里的成品重打成五个 zip（都是平铺单文件，不带目录）。

    python tools/make_zips.py
"""
import os
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
RELEASE = os.path.join(os.path.dirname(os.path.dirname(HERE)), 'release')

EXE64 = 'Gomoku.win64.exe'
EXE32 = 'Gomoku.win32.exe'
WEB = 'Gomoku.web.html'
APK = 'gomoku.apk'

PACKS = [
    ('Gomoku.zip', [EXE64, EXE32, WEB, APK]),
    ('Gomoku.win64.zip', [EXE64]),
    ('Gomoku.win32.zip', [EXE32]),
    ('Gomoku.web.zip', [WEB]),
    ('gomoku.apk.zip', [APK]),
]


def main():
    for name, items in PACKS:
        out = os.path.join(RELEASE, name)
        with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
            for item in items:
                path = os.path.join(RELEASE, item)
                if not os.path.exists(path):
                    raise SystemExit('[x] 缺少 %s' % path)
                z.write(path, item)
        print('  %-20s %9d bytes  (%s)' % (name, os.path.getsize(out), ', '.join(items)))


if __name__ == '__main__':
    main()
