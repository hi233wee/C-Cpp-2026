# tools/asset · 字体与图标资源

| 文件 | 用途 |
|---|---|
| make_font_subset.py | 从系统微软雅黑裁出子集 → msyh.ttf（需 fonttools） |
| make_font_header.cpp | TTF → C++ 头（单文件版把字体编进程序） |
| make_icon_android.py | 15 路棋盘图案（纯标准库手写 PNG），供 win / PWA 复用 |
| make_icon_win.py | Windows 图标：icon.ico（文件图标）+ src/ui/icon_data.hpp（窗口图标） |
| make_icons.py | PWA 图标 icon-192 / icon-512（深绿圆角底 + 棋盘 + 两子） |
| msyh.ttf | 字体子集源，构建依赖，入库 |
| icon.ico / icon.rc / icon.aps | Windows 图标源与资源脚本 |

## 链路

- 字体：make_font_subset.py → msyh.ttf →（build_single 调 make_font_header.cpp）→ src/ui/font_data.hpp
- 图标：make_icon_android.py 的 build() → make_icon_win.py / make_icons.py 复用同一画法

改配色或造型后重跑图标脚本，再重建产物。make_icon_win.py 与同目录的 make_icon_android.py 有 import 依赖，勿拆分。
