# 五子棋 AI —— 项目总结

15×15 无禁手五子棋，C++20 + SFML 3.1.0。引擎全部 header-only，唯一编译单元 `src/main_game.cpp`。同一份引擎跑在四个平台上：Windows x64、Windows x86、浏览器（WASM）、Android。

项目从一份课程设计起步，之后陆续做了算法调优、工程重构和多平台发布。下面的所有性能、对局数据均由 **AI 辅助测试**得出，采集时间标注在对应文档里。

## AI 参与范围

| 部分 | 说明 |
|---|---|
| 引擎核心（`core/`、`engine/`） | 作者实现与决策；AI 辅助做诊断、等价性验证、A/B 对局与性能测量 |
| 界面（`src/ui/**`、网页 / APK 界面） | 布局、绘制、交互、字体与图标等代码由 AI 辅助编写；数值对拍由 AI 完成 |
| 构建与发布（`tools/**`、VS / CMake 工程、WASM / APK 链路） | 构建脚本、单文件打包、跨平台发布流程由 AI 辅助搭建与调试 |
| 对局与验证数据 | 对局、A/B、单元回归、性能压测与统计由 AI 辅助采集 |
| 文档（`docs/*.md`、`docs/html/*.html`） | 全部文档由 AI 辅助撰写，HTML 由脚本从 md 生成 |

```
src/       main_game.cpp + core/ engine/ ui/      源码（header-only）
tools/     构建工具（cpp / py / ps1 / sh / bat）与图标资源
platform/  平台相关：web/（WASM 入口与产物）、android/（套壳工程）、build/（构建中间件）
release/   发布成品（本地生成，不进版本库）
docs/      详细文档
```

## 一句话设计

- **位棋盘**：`ui64 board[2][15]`，一行 15 格正好一个字。
- **增量评估**：有子点、空点（黑白各一套）的 4 方向棋型等级全部缓存，落一子只重算 4 条线 ±4 格；等级走 64KB 九格窗口表一次查表得到（运行期建表约 0.2 ms）。
- **搜索**：Negamax + PVS + 迭代加深 + Zobrist 置换表（2 路 bucket），候选点用行掩码圈出后插入排序取 top-limit。
- **分层**：界面层只用位操作，不碰评估缓存；缓存在 `root()` 入口同步一次。

## 三端同一套操作

| 端 | 落子 | 让 AI 走 | 思考时间 |
|---|---|---|---|
| Windows exe | 鼠标点棋盘 | 点右侧栏「让 AI 走」 | 底部滑条 140 档（100～7000 每 100，7000～77000 每 1000） |
| 网页 / APK | 手指或鼠标点棋盘 | 点面板「让 AI 走」 | 滑条同 140 档 |

三端都不在落子后自动应手：你先落子，什么时候让引擎接手由你决定。

## 运行环境

| 项 | 值 |
|---|---|
| CPU | Intel Core i7-14650HX（16 核 24 线程） |
| 内存 | 16 GB |
| 系统 | Windows 11 26100（x64） |
| 编译器 | MSVC 19.52（Visual Studio 2026），C++20 |
| 桌面构建 | `Gomoku.vcxproj`（VS 工程）或 `CMakeLists.txt`（CMake ≥ 3.21） |
| 图形库 | SFML 3.1.0（x64 与 x86 各一份） |
| 网页构建 | Emscripten（`em++`） |
| 安卓构建 | Android SDK build-tools 35.0.0 + JDK 21 |
| 计时基准 | TSC ≈ 4.6 GHz，1 周期 ≈ 0.217 ns |

## 关键数据

| 项 | 值 |
|---|---|
| 单步预算 | 默认 700 ms（三端滑条 140 档，100～7000 每 100，7000～77000 每 1000） |
| 均深（700 ms，15 局面串行） | **12.67 层**（九格窗口表之前 12.13） |
| 节点吞吐 | 九格窗口表后 **×1.56**（15 局面 700 ms 合计 268,587 → 419,524 节点） |
| 最大热点 | `update_line` 占 AI 周期 **52.7% → 30.7%**（九格窗口表）；`gen_moves` 约 28% |
| 候选生成 | 行掩码后 `gen_cand` 96 → 45 ns，`gen_moves` 单次 −20~23% |
| 对某网上算法（700 ms，24 局） | clean 基线 47.9%（11-12-1）；当前源码 45.8%（10-12-2） |

## 交付产物

四个平台成品都在 [Releases](https://github.com/hi233wee/C-Cpp-2026/releases/latest) 的附件里（仓库不存二进制，`release/` 只在本地产出）。

| 平台 | 产物 |
|---|---|
| Windows x64 | `Gomoku.win64.exe`（单文件，双击即玩） |
| Windows x86 | `Gomoku.win32.exe`（单文件） |
| 浏览器 | `Gomoku.web.html`（单文件，双击即玩） |
| Android | `gomoku.apk` |

打 tag 后由 `tools\release.ps1 -Tag <tag>` 构建并上传。

## 文档

手机上直接点下面任意一条即可打开（绝对链接，不依赖目录层级）：

- [架构与实现](https://github.com/hi233wee/C-Cpp-2026/blob/main/Gomoku/docs/01-architecture.md) — 数据结构、评估、搜索
- [优化历程与实验记录](https://github.com/hi233wee/C-Cpp-2026/blob/main/Gomoku/docs/02-optimizations.md) — 含全部负收益尝试与原因
- [性能实测](https://github.com/hi233wee/C-Cpp-2026/blob/main/Gomoku/docs/03-performance.md) — 耗时、热点分布
- [正确性验证](https://github.com/hi233wee/C-Cpp-2026/blob/main/Gomoku/docs/04-validation.md) — 验证方法、对局战绩
- [构建与发布](https://github.com/hi233wee/C-Cpp-2026/blob/main/Gomoku/docs/05-build-release.md) — 三平台流程、环境坑
- [已知问题](https://github.com/hi233wee/C-Cpp-2026/blob/main/Gomoku/docs/06-open-issues.md) — 棋力短板、性能瓶颈
- [开发历程与踩坑记录](https://github.com/hi233wee/C-Cpp-2026/blob/main/Gomoku/docs/07-history.md) — 按时间顺序，评估体系三个阶段、清表对照、QS/VCF 实验、bug 清单

## 构建

```powershell
# 桌面（VS）
打开 Gomoku.slnx，Release | x64，Ctrl+Shift+B

# 桌面（CMake）
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release

# 网页（需 Emscripten）
tools\build.bat

# 安卓（需 Android SDK + JDK 21）
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass -Force
.\tools\build_apk.ps1
```

## 已知短板

- 无 VCF（连续冲四），深度 12 够不到 20～30 步的强制线。
- 静止搜索只做窄 QS（`depth == 1` 进、成五 / 成四点必延、stand-pat），不做完整 VCF；短预算下 QS 的深度税仍未证明有净收益。
- 执白明显弱（对某网上算法六档共执黑 41-15、执白 4-48，2026-12-17），评估对先后手高度敏感。
- 对某网上算法（带成体系的战术搜索与估值增强）700 ms 24 局 45.8%（10-12-2），执白 3 胜 8 负 1 和尤其弱。2026-12-17 对某网上算法六档合计 45-63-0（41.7%），见 [04-validation.md](docs/04-validation.md) 3.10。
- 九格表让 700 ms 内多搜 1.2 层，但当前整机对旧版 32 局计分 42.2%（不显著）——更快不等于更强。

细节见 [已知问题](https://github.com/hi233wee/C-Cpp-2026/blob/main/Gomoku/docs/06-open-issues.md)。
