# UI · 当前界面记录

程序的全部界面内容集中在这里：版面布局、缩放、DPI、网格线/星位对齐、截图。引擎/构建文档不再重复这些细节，只留一句引用。

界面代码（布局、绘制、交互、字体、图标）由 AI 辅助编写。界面实测由 AI 辅助完成。

## 文档

| 文件 | 讲什么 |
|---|---|
| [01-layout-scaling.md](01-layout-scaling.md) | 布局基准、线性缩放、矢量棋盘、字体渲染、exe 与 html 对拍 |
| [02-dpi.md](02-dpi.md) | 运行时系统 DPI 变化、取整、验证方法 |
| [03-grid-star.md](03-grid-star.md) | 网格线与星位的像素对齐（BugFix） |
| [04-screenshots.md](04-screenshots.md) | 截图集（exe 实机 + web 版，多档窗口） |

## 截图

截图放在 images/ 文件夹，按对应段落引用：

| 截图 | 说明 |
|---|---|
| exe_930.png | exe 默认窗口 930×638，125% 缩放屏实机 |
| exe_wide.png | exe 大窗，棋盘/侧栏按 k 铺满 |
| exe_small.png | exe 小窗 |
| web_930.png | 网页版空盘 |
| web_midgame.png | 网页版进行中局面（含最后一手黄点） |
| web_wide.png / web_narrow.png / web_small.png | 网页版大窗/竖版/小窗 |

历史 UI 演进见 [history/UI/](../history/UI/README.md)。
