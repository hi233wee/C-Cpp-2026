#!/usr/bin/env python3
"""生成安卓启动图标（纯标准库，手写 PNG，4x 超采样抗锯齿）。

   设计：深绿渐变底 + 圆角棋板 + 暖色格线 + 一黑一白两枚带高光的棋子。
   产出 res/mipmap-{mdpi,hdpi,xhdpi,xxhdpi,xxxhdpi}/ic_launcher.png
"""
import math
import os
import struct
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
RES = os.path.join(HERE, 'res')

DENSITIES = [
    ('mipmap-mdpi', 48),
    ('mipmap-hdpi', 72),
    ('mipmap-xhdpi', 96),
    ('mipmap-xxhdpi', 144),
    ('mipmap-xxxhdpi', 192),
]

# 取色自程序内部真实棋盘（web/index.template.html 的 --board / --line 与棋子渐变）
BG_TOP = (10, 20, 16)        # 页面外围底色 #0a1410
BG_BOT = (6, 12, 9)
PANEL_TOP = (33, 66, 46)     # 棋盘 #1e3d2a 附近
PANEL_BOT = (26, 55, 38)
LINE = (85, 148, 107)        # 格线 #55946b
STAR = (110, 172, 130)


def lerp(a, b, t):
    return (a[0] + (b[0] - a[0]) * t,
            a[1] + (b[1] - a[1]) * t,
            a[2] + (b[2] - a[2]) * t)


def build(size):
    """返回 sample(x, y) -> (r, g, b)。坐标是 0..size 的浮点数。"""
    S = float(size)
    pad = S * 0.055
    x0, y0, x1, y1 = pad, pad, S - pad, S - pad
    R = S * 0.215                      # 圆角半径

    g0 = x0 + (x1 - x0) * 0.10
    g1 = x1 - (x1 - x0) * 0.10
    step = (g1 - g0) / 4.0
    grid = [g0 + i * step for i in range(5)]

    stones = [
        (S * 0.435, S * 0.545, S * 0.150, True),
        (S * 0.605, S * 0.415, S * 0.150, False),
    ]

    def in_panel(x, y):
        if x < x0 or x > x1 or y < y0 or y > y1:
            return False
        cx = min(max(x, x0 + R), x1 - R)
        cy = min(max(y, y0 + R), y1 - R)
        return (x - cx) ** 2 + (y - cy) ** 2 <= R * R

    def panel_t(x, y):
        return (y - y0) / (y1 - y0)

    def stone_px(x, y, cx, cy, r, black):
        d = math.hypot(x - cx, y - cy)
        if d > r:
            return None
        nx = (x - cx) / r
        ny = (y - cy) / r
        hx, hy = nx + 0.38, ny + 0.38
        spec = max(0.0, 1.0 - math.hypot(hx, hy) / 0.72) ** 2
        rim = d / r
        if black:
            base = lerp((6, 7, 6), (54, 58, 54), (1.0 - rim) * 0.85)
            col = lerp(base, (170, 204, 178), spec * 0.55)
            edge = (118, 176, 140)
        else:
            base = lerp((198, 206, 200), (253, 254, 253), (1.0 - rim) * 0.9)
            col = lerp(base, (255, 255, 255), spec * 0.85)
            edge = (150, 190, 165)
        if rim > 0.90:
            col = lerp(col, edge, 0.65)
        return col

    def sample(x, y):
        if not in_panel(x, y):
            return lerp(BG_TOP, BG_BOT, (y / S) ** 1.15)

        # 棋子本体优先，否则投影会盖住棋子
        for cx, cy, r, black in stones:
            c = stone_px(x, y, cx, cy, r, black)
            if c is not None:
                return c

        # 棋子投影
        for cx, cy, r, black in stones:
            d = math.hypot(x - (cx + S * 0.012), y - (cy + S * 0.020))
            if d <= r * 1.06:
                c = lerp(PANEL_TOP, PANEL_BOT, panel_t(x, y))
                return lerp(c, (6, 14, 10), 0.45)

        # 格线
        half = max(S * 0.0060, 0.55)
        inset = S * 0.012
        if (x0 + inset) < x < (x1 - inset) and (y0 + inset) < y < (y1 - inset):
            on_line = False
            for g in grid:
                if abs(x - g) < half and g0 - inset <= y <= g1 + inset:
                    on_line = True
                if abs(y - g) < half and g0 - inset <= x <= g1 + inset:
                    on_line = True
            if on_line:
                c = lerp(PANEL_TOP, PANEL_BOT, panel_t(x, y))
                return lerp(c, LINE, 0.85)

        # 星位点
        for i in (1, 3):
            for j in (1, 3):
                if math.hypot(x - grid[i], y - grid[j]) < S * 0.011:
                    c = lerp(PANEL_TOP, PANEL_BOT, panel_t(x, y))
                    return lerp(c, STAR, 0.9)

        c = lerp(PANEL_TOP, PANEL_BOT, panel_t(x, y))
        vx = (x - S / 2) / (S / 2)
        vy = (y - S / 2) / (S / 2)
        v = min(1.0, (vx * vx + vy * vy) ** 0.5)
        return lerp(c, (6, 14, 10), 0.28 * v * v)

    return sample


def write_png(path, size, sample, ss=4):
    raw = bytearray()
    inv = 1.0 / ss
    for y in range(size):
        raw.append(0)
        row = bytearray()
        for x in range(size):
            r = g = b = 0.0
            for sy in range(ss):
                for sx in range(ss):
                    c = sample(x + (sx + 0.5) * inv, y + (sy + 0.5) * inv)
                    r += c[0]; g += c[1]; b += c[2]
            n = ss * ss
            row += bytes((int(r / n), int(g / n), int(b / n)))
        raw += row

    def chunk(tag, data):
        return (struct.pack('>I', len(data)) + tag + data +
                struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF))

    ihdr = struct.pack('>IIBBBBB', size, size, 8, 2, 0, 0, 0)
    png = (b'\x89PNG\r\n\x1a\n' +
           chunk(b'IHDR', ihdr) +
           chunk(b'IDAT', zlib.compress(bytes(raw), 9)) +
           chunk(b'IEND', b''))
    with open(path, 'wb') as f:
        f.write(png)
    print('  %-42s %7d bytes' % (os.path.relpath(path, HERE), len(png)))


def main():
    for folder, size in DENSITIES:
        out = os.path.join(RES, folder)
        os.makedirs(out, exist_ok=True)
        write_png(os.path.join(out, 'ic_launcher.png'), size, build(size))


if __name__ == '__main__':
    main()
