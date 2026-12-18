# 五子棋 · Gomoku

15 路五子棋，同一套 C++ 引擎跑在 Windows、网页、Android 三端。点击落子，点「让 AI 走」触发引擎；落子后不自动应手。

- 引擎：位棋盘 + 增量评估 + Negamax/PVS + 迭代加深 + Zobrist 置换表。
- 三端共用同一套 C++ 引擎（网页经 WASM、APK 用 WebView 套壳）。
- 单步预算默认 700 ms，滑条 140 档（100～7000 每 100，7000～77000 每 1000）。

## 文档地图

| 位置 | 内容 |
|---|---|
| [docs/01-architecture.md](docs/01-architecture.md) | 结构：位棋盘、五组缓存、评估、搜索、分层 |
| [docs/02-optimizations.md](docs/02-optimizations.md) | 表现：优化实验与负收益清单 |
| [docs/03-performance.md](docs/03-performance.md) | 表现：性能实测（2026-12-18 重测） |
| [docs/04-open-issues.md](docs/04-open-issues.md) | 表现：已知问题与后续方向 |
| [docs/05-build-release.md](docs/05-build-release.md) | 构建：四平台构建、发布、环境坑 |
| [docs/UI/](docs/UI/README.md) | **界面全部内容**：版面缩放、DPI、网格线星位、字体、截图 |
| [docs/history/](docs/history/README.md) | 历史：时间线、修复记录、对局数据、历史 UI |
| [docs/html/](docs/html/README.md) | 全文版 HTML 与分文件版 HTML |
| [tools/](tools/README.md) | 构建、资源、验证（压测/截图）、文档生成工具 |
| [platform/](platform/README.md) | 各平台源文件与生成产物的对应关系 |

UI 相关代码、记录、截图**全部**集中在 docs/UI/；历史 UI 在 docs/history/UI/。其它文档只留一句引用，不再重复细节。

## AI 辅助范围

如实说明——以下五类工作有 AI 辅助，作者负责架构决策与最终确认：

| 类别 | AI 辅助内容 | 作者负责 |
|---|---|---|
| 对局 | A/B 对局、战绩统计、胜负分析的执行与记录 | 测试方案与结论取舍 |
| 性能 | 压测程序、插桩、计时、热点统计的设计与实测（含 2026-12-18 重测） | 优化方向与验收 |
| UI | 布局、绘制、交互、字体、图标代码；版面/DPI/网格线的 harness 与对拍 | 视觉风格与交互定案 |
| 文件 | 文档撰写、目录重组、HTML 生成 | 内容审定 |
| 构建 | 跨平台构建脚本、单文件打包、发布流程的搭建与调试 | 发布决策 |

引擎核心（评估、搜索、置换表）由作者实现并决策。所有性能/对局/界面数值均标注了测试口径与日期。

## 快速上手

三端同一套操作：点棋盘落子 → 点「让 AI 走」触发引擎，落子后不会自动应手。思考预算滑条 140 档（100～7000 每 100，7000～77000 每 1000，默认 700 ms）。

| 平台 | 构建 | 产物 |
|---|---|---|
| Windows | 打开 `Gomoku.slnx` 选 Release x64 编译，或跑 `tools/build/build_single.ps1` | `release/Gomoku.win64.exe`（单文件双击即玩） |
| 网页 | `tools/build/build.bat`（需 Emscripten） | `release/Gomoku.web.html`（单文件双击即玩） |
| Android | `tools/build/build_apk.ps1`（需 Android SDK + JDK 21） | `release/gomoku.apk` |

运行环境：i7-14650HX / 16 GB / Windows 11 26100 / MSVC 19.52 (C++20) / SFML 3.1.0。
