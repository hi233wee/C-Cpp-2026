# 从系统微软雅黑生成内嵌用子集 (GB2312 一级 + ASCII + 中文标点 + 源码里出现的字)
#
#   python tools/asset/make_font_subset.py
#
# 依赖: pip install fonttools
# 输出: tools/asset/msyh.ttf   (约 3 MB；完整 msyh.ttc 的一个字面有 19.5 MB)

from io import BytesIO
from pathlib import Path
from fontTools import subset
from fontTools.ttLib import TTCollection

ROOT = Path(__file__).resolve().parent.parent.parent
SRC = Path(r"C:\Windows\Fonts\msyh.ttc")
DST = ROOT / "tools" / "asset" / "msyh.ttf"

chars = set(chr(c) for c in range(0x20, 0x7F))

# GB2312 一级汉字 (B0A1 - D7FE)
for b1 in range(0xB0, 0xD8):
    for b2 in range(0xA1, 0xFF):
        chars.update(bytes((b1, b2)).decode("gbk", errors="ignore"))

# 中文标点
chars.update("，。、；：？！“”‘’（）《》〈〉—…·￥％＋－×÷＝≠≤≥℃②③")

# 源码 / html 里出现的其它字符，避免以后加文案时缺字
for pat in ("src/**/*.hpp", "src/**/*.cpp", "platform/web/*.html"):
    for p in ROOT.glob(pat):
        try:
            text = p.read_text(encoding="utf-8")
        except UnicodeDecodeError:
            continue
        chars.update(c for c in text if ord(c) > 0x7F and not c.isspace())

chars.discard("\ufeff")

opts = subset.Options()
opts.name_IDs = ["*"]
opts.notdef_outline = True
opts.recalc_bounds = True
opts.layout_features = ["*"]

ttc = TTCollection(SRC, lazy=False)
buf = BytesIO()
ttc.fonts[0].save(buf)
buf.seek(0)

font = subset.load_font(buf, opts)
sub = subset.Subsetter(options=opts)
sub.populate(text="".join(sorted(chars)))
sub.subset(font)
subset.save_font(font, DST, opts)

print(f"{DST}  {DST.stat().st_size} bytes  {len(chars)} chars")
