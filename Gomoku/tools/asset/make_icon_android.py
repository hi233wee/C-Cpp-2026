#!/usr/bin/env python3
"""生成安卓启动图标（纯标准库，手写 PNG，4x 超采样抗锯齿）。

   满幅棋盘：整块画布就是程序里那块深绿棋盘（#1e3d2a），
   格线（#55946b）一直延伸到边缘并向外渐隐，中间一黑一白两枚棋子。
   不做外圈边框，交给桌面启动器自己裁切圆角。

   产出 res/mipmap-{mdpi,hdpi,xhdpi,xxhdpi,xxxhdpi}/ic_launcher.png
"""
import math
import os
import struct
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
RES = os.path.join(ROOT, 'platform', 'android', 'res')

DENSITIES = [
    ('mipmap-mdpi', 48),
    ('mipmap-hdpi', 72),
    ('mipmap-xhdpi', 96),
    ('mipmap-xxhdpi', 144),
    ('mipmap-xxxhdpi', 192),
]

# 取色自程序内部真实棋盘（platform/web/index.template.html 的 --board / --line）
BOARD_TOP = (33, 68, 47)
BOARD_BOT = (22, 48, 32)
LINE = (85, 148, 107)
STAR = (110, 172, 130)


def lerp(a, b, t):
    return (a[0] + (b[0] - a[0]) * t,
            a[1] + (b[1] - a[1]) * t,
            a[2] + (b[2] - a[2]) * t)


def clamp01(v):
    return 0.0 if v < 0.0 else (1.0 if v > 1.0 else v)


def smoothstep(e0, e1, x):
    t = clamp01((x - e0) / (e1 - e0))
    return t * t * (3.0 - 2.0 * t)


def build(size):
    """返回 sample(x, y) -> (r, g, b)。坐标 0..size。"""
    S = float(size)

    # 15 路棋盘：5 条可见格线铺满整块画布
    n = 5
    step = S / (n + 1.0)
    grid = [step * (i + 1) for i in range(n)]

    stones = [
        (S * 0.395, S * 0.585, S * 0.150, True),
        (S * 0.585, S * 0.400, S * 0.150, False),
    ]

    def board_color(x, y):
        c = lerp(BOARD_TOP, BOARD_BOT, (y / S) ** 1.05)
        # 轻微暗角，避免整块死平
        vx = (x - S / 2) / (S / 2)
        vy = (y - S / 2) / (S / 2)
        v = min(1.0, (vx * vx + vy * vy) ** 0.5)
        return lerp(c, (12, 28, 19), 0.22 * v * v)

    def stone_px(x, y, cx, cy, r, black):
        d = math.hypot(x - cx, y - cy)
        if d > r:
            return None
        nx = (x - cx) / r
        ny = (y - cy) / r
        spec = max(0.0, 1.0 - math.hypot(nx + 0.38, ny + 0.38) / 0.72) ** 2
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
            col = lerp(col, edge, 0.6)
        return col

    def sample(x, y):
        # 棋子本体
        for cx, cy, r, black in stones:
            c = stone_px(x, y, cx, cy, r, black)
            if c is not None:
                return c

        # 棋子投影
        for cx, cy, r, black in stones:
            d = math.hypot(x - (cx + S * 0.012), y - (cy + S * 0.020))
            if d <= r * 1.05:
                return lerp(board_color(x, y), (8, 20, 13), 0.42)

        base = board_color(x, y)

        # 格线：越靠边缘越淡
        edge_d = min(x, y, S - x, S - y)
        fade = smoothstep(0.0, S * 0.22, edge_d)      # 0 在边，1 在内
        half = max(S * 0.0062, 0.6) * (0.55 + 0.45 * fade)

        alpha = 0.0
        for g in grid:
            if abs(x - g) < half or abs(y - g) < half:
                alpha = 0.88
                break
        # 星位
        for i in (1, 3):
            for j in (1, 3):
                if math.hypot(x - grid[i], y - grid[j]) < S * 0.0115:
                    return lerp(base, STAR, 0.75 * fade)

        if alpha > 0.0:
            return lerp(base, LINE, alpha * (0.35 + 0.65 * fade))
        return base

    return sample


def png_bytes(size, sample, ss=4):
    """返回 PNG 字节流（不落盘，win/make_icon.py 也用它）"""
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
    return (b'\x89PNG\r\n\x1a\n' +
            chunk(b'IHDR', ihdr) +
            chunk(b'IDAT', zlib.compress(bytes(raw), 9)) +
            chunk(b'IEND', b''))


def write_png(path, size, sample, ss=4):
    png = png_bytes(size, sample, ss)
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
