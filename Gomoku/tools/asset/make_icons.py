#!/usr/bin/env python3
"""无第三方依赖生成 PWA 图标（标准库 zlib + struct 手写 PNG）。
   产出 icon-192.png / icon-512.png：深绿圆角底 + 棋盘格 + 一黑一白两子。
"""
import math
import os
import struct
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'platform', 'web', 'pwa')

# 配色（与页面一致）
BG_OUT = (10, 20, 16)      # 外围底色
BG_IN = (26, 51, 36)       # 圆角块
LINE = (85, 148, 107)      # 格线
BLACK = (16, 18, 16)       # 黑子
BLACK_EDGE = (127, 214, 162)
WHITE = (240, 246, 240)    # 白子
WHITE_EDGE = (168, 216, 184)


def build(size):
    """返回 (w, h, pixel_fn)，pixel_fn 用 3x3 超采样抗锯齿。"""
    R = size * 0.22          # 圆角半径
    pad = size * 0.045
    inner = (pad, pad, size - pad, size - pad)

    # 格线位置（5x5 交叉）
    grid = [size * 0.30 + i * (size * 0.40 / 4) for i in range(5)]

    # 棋子：(cx, cy, r, is_black)
    stones = [
        (size * 0.50, size * 0.50, size * 0.15, True),
        (size * 0.70, size * 0.30, size * 0.15, False),
    ]

    def in_round_rect(x, y):
        x0, y0, x1, y1 = inner
        if x < x0 or x > x1 or y < y0 or y > y1:
            return False
        # 每个角只检查它自己那个圆心
        corners = (
            (x0 + R, y0 + R, x < x0 + R, y < y0 + R),
            (x1 - R, y0 + R, x > x1 - R, y < y0 + R),
            (x0 + R, y1 - R, x < x0 + R, y > y1 - R),
            (x1 - R, y1 - R, x > x1 - R, y > y1 - R),
        )
        for cx, cy, inx, iny in corners:
            if inx and iny and (x - cx) ** 2 + (y - cy) ** 2 > R * R:
                return False
        return True

    def sample(x, y):
        if not in_round_rect(x, y):
            return BG_OUT

        # 棋子优先：盖住格线
        for cx, cy, r, black in stones:
            d = math.hypot(x - cx, y - cy)
            if d <= r:
                if d > r - size * 0.009:            # 描边
                    return BLACK_EDGE if black else WHITE_EDGE
                t = 1.0 - d / r                     # 径向渐变
                if black:
                    k = 0.08 + 0.60 * t
                    return (int(10 + 20 * k), int(10 + 20 * k), int(10 + 20 * k))
                k = 0.70 + 0.30 * t
                return (int(WHITE[0] * k), int(WHITE[1] * k), int(WHITE[2] * k))

        # 格线（只在圆角块内部）
        x0, y0, x1, y1 = inner
        m = size * 0.03
        inx = x0 + m < x < x1 - m
        iny = y0 + m < y < y1 - m
        half = size * 0.0045
        for g in grid:
            if (inx and abs(x - g) < half) or (iny and abs(y - g) < half):
                return LINE

        return BG_IN

    return size, size, sample


def write_png(path, w, h, fn, aa=3):
    raw = bytearray()
    step = 1.0 / aa
    for y in range(h):
        raw.append(0)                      # filter: none
        row = bytearray()
        for x in range(w):
            r = g = b = 0
            for sy in range(aa):
                for sx in range(aa):
                    c = fn(x + (sx + 0.5) * step, y + (sy + 0.5) * step)
                    r += c[0]; g += c[1]; b += c[2]
            n = aa * aa
            row += bytes((r // n, g // n, b // n))
        raw += row

    def chunk(tag, data):
        return (struct.pack('>I', len(data)) + tag + data +
                struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF))

    ihdr = struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)
    png = (b'\x89PNG\r\n\x1a\n' +
           chunk(b'IHDR', ihdr) +
           chunk(b'IDAT', zlib.compress(bytes(raw), 9)) +
           chunk(b'IEND', b''))

    with open(path, 'wb') as f:
        f.write(png)
    print('  %-16s %7d bytes' % (os.path.basename(path), len(png)))


def main():
    os.makedirs(OUT, exist_ok=True)
    for s in (192, 512):
        w, h, fn = build(s)
        write_png(os.path.join(OUT, 'icon-%d.png' % s), w, h, fn)


if __name__ == '__main__':
    main()
