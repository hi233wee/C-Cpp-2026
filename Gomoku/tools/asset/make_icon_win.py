#!/usr/bin/env python3
"""生成 Windows 图标，图案复用 make_icon_android.py（15 路棋盘 + 一黑一白两子）。

产出：
  tools/asset/icon.ico        exe 文件图标（16/24/32/48/64/128/256，32 位 BMP + 全零 AND 掩码）
  src/ui/icon_data.hpp  窗口图标用的 64x64 PNG 字节数组（单独文件，内嵌进 exe）

    python tools/asset/make_icon_win.py
"""
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))

sys.path.insert(0, HERE)
import make_icon_android as art   # build(size) / png_bytes(size, sample)


ICO_SIZES = [16, 24, 32, 48, 64, 128, 256]
HEADER_SIZE = 64          # ui/icon.hpp 里的 PNG 边长


def dib(size, sample):
    """32 位 BMP（BITMAPINFOHEADER + BGRA 自底向上 + 全零 AND 掩码）"""
    px = [[sample(x + 0.5, y + 0.5) for x in range(size)] for y in range(size)]

    mask_row = ((size + 31) // 32) * 4
    body = bytearray()

    for y in range(size - 1, -1, -1):          # BMP 自底向上
        for x in range(size):
            r, g, b = px[y][x]
            body += bytes((int(b), int(g), int(r), 255))
    body += b'\x00' * (mask_row * size)        # AND 掩码：全 0 = 全不透明

    info = struct.pack('<IiiHHIIiiII', 40, size, size * 2, 1, 32, 0,
                       len(body), 0, 0, 0, 0)
    return bytes(info) + bytes(body)


def main():
    images = []
    for size in ICO_SIZES:
        # 小尺寸用 BMP（兼容老工具），大尺寸用 PNG（省体积，Vista 以后都认）
        if size >= 64:
            images.append((size, art.png_bytes(size, art.build(size))))
        else:
            images.append((size, dib(size, art.build(size))))

    head = struct.pack('<HHH', 0, 1, len(images))
    offset = 6 + 16 * len(images)
    entries = bytearray()
    blob = bytearray()

    for size, data in images:
        b = 0 if size >= 256 else size
        entries += struct.pack('<BBBBHHII', b, b, 0, 0, 1, 32, len(data), offset)
        blob += data
        offset += len(data)

    ico = os.path.join(HERE, 'icon.ico')
    with open(ico, 'wb') as f:
        f.write(head + bytes(entries) + bytes(blob))
    print('  %-24s %7d bytes' % ('tools/asset/icon.ico', os.path.getsize(ico)))

    # 窗口图标：64x64 PNG 内嵌成 C 数组
    png = art.png_bytes(HEADER_SIZE, art.build(HEADER_SIZE))
    lines = ['#pragma once', '',
             '#include <cstddef>', '',
             '',
             '// 窗口图标：64x64 PNG（由 tools/make_icon_win.py 生成，别手改）',
             'namespace ui',
             '{',
             '\tinline constexpr unsigned char ICON_PNG[] = {']
    for i in range(0, len(png), 16):
        chunk = ','.join('0x%02x' % c for c in png[i:i + 16])
        lines.append('\t\t' + chunk + ',')
    lines += ['\t};',
              '',
              '\tinline constexpr std::size_t ICON_PNG_SIZE = sizeof(ICON_PNG);',
              '}', '']

    hpp = os.path.join(ROOT, 'src', 'ui', 'icon_data.hpp')
    with open(hpp, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(lines))
    print('  %-24s %7d bytes (%d B png)' % ('src/ui/icon_data.hpp', os.path.getsize(hpp), len(png)))


if __name__ == '__main__':
    main()
