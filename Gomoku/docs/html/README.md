# html · 网页版文档

本目录提供 md 文档的网页版，深绿主题、侧栏导航、表格美化。

## 全文版

[full.html](full.html) 把全部文档的内容合在**这一个文件**里，适合单文件阅读/分享。侧栏和顶部目录点击后跳到文件内部的对应章节（内部锚点，不跳到别的 html 文件）。章节顺序：现状文档（结构/表现/构建）→ UI → 历史数据。

## 手机适配

所有 HTML 都做了手机网页适配：

- 窄屏（≤960px）自动隐藏桌面侧栏，顶部出现固定标题栏和可折叠的「☰ 目录」菜单。
- 目录菜单列出全部文档与章节锚点，点击直接跳转（全文版跳内部章节，分文件版跳对应页面）。
- 表格横向可滚动、图片自适应屏宽、代码块自动换行、字号与间距按屏宽调整。
- 顶部标题栏与锚点用 scroll-margin 错开，跳转后标题不会被遮挡。

## 分文件版

[pages/](pages/) 一篇 md 对应一个 HTML，目录结构与 docs/ 的 md 完全同构：

```
pages/
├── README.html                 对应 docs/README.md
├── 01-architecture.html        对应 docs/01-architecture.md
├── 02-optimizations.html
├── 03-performance.html
├── 04-open-issues.html
├── 05-build-release.html
├── UI/
│   ├── README.html             对应 docs/UI/README.md
│   ├── 01-layout-scaling.html
│   ├── 02-dpi.html
│   ├── 03-grid-star.html
│   └── 04-screenshots.html
├── history/
│   ├── README.html
│   ├── 01-timeline.html
│   ├── 02-fixes.html
│   ├── 03-match-data.html
│   ├── 04-build-release.html
│   └── UI/
│       ├── README.html
│       └── 01-ui-evolution.html
└── images/                     截图（与 docs/UI/images 相同）
```

每个 HTML 顶部有侧栏，可跳到任意文档；本页内部有锚点导航。

## 生成

HTML 由 tools/docs/md2html_all.py 从 md 自动生成，改动 md 后重跑：

```
python tools/docs/md2html_all.py
```
