# 架构与实现

> AI 参与范围：界面与布局（§7）、多平台适配与分层中涉及 UI 的代码、字体/图标由 AI 辅助编写；引擎核心（评估、搜索、TT、评估缓存）由作者实现。


## 1. 位棋盘

```cpp
ui64 board[2][SIZE];        // board[色][行]，每行低 15 位有效
```

一行 15 格正好放进一个 64 位字，所以取子、落子、删除、找空格都是单次位运算：

```cpp
inline ui8 bit_at(i16 x, i16 y)
{
    if ((board[0][y] >> x) & 1ull) { return 0; }
    if ((board[1][y] >> x) & 1ull) { return 1; }
    return 2;
}
inline void bit_put(i16 x, i16 y, ui8 me) { board[me][y] |= (1ull << x); }
inline void bit_del(i16 x, i16 y) { board[0][y] &= ~(1ull << x); board[1][y] &= ~(1ull << x); }
```

候选点生成时「只留空格」是一次 `~(board[0][y] | board[1][y])`，不需要逐格判断。

## 2. 增量维护的五组缓存

五组都在 `engine/ai_global.hpp` 的 `namespace ai` 里（`core/GLOBAL.hpp` 只留位棋盘和走子，不沾评估）：

| 数组 | 维度 | 含义 |
|---|---|---|
| `point_levels` | `[225][4]` | 每个**已有子**在 4 个方向上的棋型等级 |
| `empty_levels` | `[2][225][4]` | 每个**空点**假想落黑/白后在各方向上的等级 |
| `point_val` | `[225]` | `point_levels` 查组合分表的结果 |
| `empty_val` | `[2][225]` | `empty_levels` 查组合分表的结果 |
| `board_val` | `[2]` | 双方总分，即 `Σ point_val` |

落一子只需重算它 4 条线上 ±4 范围内的点，这就是「增量维护」的全部内容。`update_line` 对一条线一次扫出 `windows0` / `windows1` 两套 17 格窗口，内点直接 `enlevel(windows0/1 + p + 4)` 取 9 格窗口（`p-4..p+4`）查表，一次循环同时更新两色。

**为什么空点要分两套**：同一个空点，黑落和白落的意义不同，等级不同、组合分也不同，所以 `empty_levels` / `empty_val` 各有两份。这也让 `AI_check_win` 能直接读 `empty_val[me][place] >= S_5` 判「我落这里能不能成五」。

## 3. 撤销栈

因为搜索树里「落子—递归—撤销」三步反复执行，各步开销必须对称，所以 `do_move` 在改动任何缓存之前先把旧值压进 `UndoRec` 栈，`undo_move` 逆序弹栈还原，回溯时完全不需要重算窗口。

```cpp
struct UndoRec { ui16 place; ui8 d, kind; Level lv; i64 v; };
constexpr ui8  UNDO_DEPTH = MAX_DEPTH + 7;   // 84 层
constexpr ui16 UNDO_MAX   = UNDO_DEPTH * 64; // 5376 条
```

`undo_base[depth]` 记录每层进入时的栈顶，`undo_move` 只弹到该位置，保证层间不串。

## 4. 局面评估

### 4.1 棋型查表（九格窗口表）

每个点的方向等级 = 以该点为中心的 **9 格窗口**查表结果：中心格恒按己方（1）算，其余 8 格各 2 bit（0 空 / 1 己 / 2 敌或界外），跳过中心拼成 16 位下标：

```cpp
constexpr ui16 enlevel_index(const ui8* w)   // w[4]（中心）不占位
{
    return w[0] | (w[1] << 2) | (w[2] << 4) | (w[3] << 6) |
        (w[5] << 8) | (w[6] << 10) | (w[7] << 12) | (w[8] << 14);
}
Level enlevel(const ui8* window) { return g_enlevel.v[enlevel_index(window)]; }
```

`g_enlevel` 是 65536 项（64 KB）的表，表值 = 窗口内 4 个 6 格窗口的最大 `enlevel_calc`（已穷举证明等于「所有含中心 6 格窗口 max」，p±5 不影响）。`enlevel_calc` 仍是 6 格判型本体。原来 4096 项、带 `k` 偏移参数（把窗口第 k 格假想成己方）的写法已删：空点现在直接传 9 格窗口（中心格是 0，被索引忽略 = 按己方算）。

**表是运行期初始化的**（`inline EnlevelTable g_enlevel;`，构造函数里 65536×4 次 `enlevel_calc`，实测约 0.2 ms，只做一次）。不是 `constexpr`：65536 次循环 × 4 次判型需要 2～3 百万步，超过 MSVC / clang 默认的 1,048,576 步上限（`C2131` / `constexpr evaluation hit maximum step limit`）；g++ 默认 33.5M 步能过。改运行期对搜索零开销（`enlevel` 仍内联，热路径只是一次查表）。

等级序：

```
LV_NONE → LV_JJO2 → LV_JO2 → LV_CO2 → LV_S3 → LV_JO3 → LV_CO3 → LV_S4 → LV_O4 → LV_5
```

四个方向的等级组成 4 元组，查 `g_combo`（10000 项编译期表）得到该点总分，能识别双活三、四三等组合。`g_combo` / `combo_score_calc` 仍是编译期表（步数很小）。

### 4.2 权重常量

`engine/ai_def.hpp` 里 19 个组合分常量按棋型强弱排开（`Level` 枚举、`INF` 也在这个文件；`core/DEF.hpp` 只剩 `SIZE` 和 `Move`）：

| 棋型 | 值 | 棋型 | 值 |
|---|---:|---|---:|
| `S_5` | 77,777,777,777 | `S_O3S3` | 37,777 |
| `S_O4` / `S_S4S4` | 7,777,777,777 | `S_O3O2` | 17,777 |
| `S_S4O3` | 77,777,777 | `S_CO3` | 17,777 |
| `S_O3O3` | 7,777,777 | `S_JO3` | 12,777 |
| `S_S4S3` | 1,777,777 | `S_S3S3` | 1,777 |
| `S_S4O2` | 777,777 | `S_S3O2` | 1,277 |
| `S_S4` | 177,777 | `S_S3` | 777 |
| | | `S_O2O2` | 177 |
| | | `S_CO2` | 37 |
| | | `S_JO2` | 17 |
| | | `S_JJO2` | 7 |

排序用 `MINE_W = 1.0`、`OPP_W = 0.9`：同一落点，我方成型的价值略高于破坏对方成型。

## 5. 搜索

### 5.1 Negamax + PVS

```cpp
i16 n = gen_moves(nd.me, nd.depth + i8log2(nd.depth), nd.list);
if (n <= 0) { return board_val[nd.me] - board_val[nd.me ^ 1]; }
```

根搜索在 `root.hpp` 的 `root()`（迭代加深 + 根节点 `AI_check_win` 早胜 + 根层 `put_first`），递归部分在 `search.hpp` 的 `negamax()`：`gen_moves` 后走 `put_first`（查 TT 表手，深度够直接返回 / 收窄窗口 / 失败后先搜表手），主循环用 `search_move()`（拆出来的单手法：`AI_check_win` 早返、PVS 空窗、`do_move` / `undo_move`、更新 `best` / `alpha` / `bigger` / `cut`）。第一手用全窗口，之后用零窗口试探，超出再补搜（PVS）。

超时处理：

```cpp
if (over_time()) { return board_val[nd.me] - board_val[nd.me ^ 1]; }  // negamax 入口
...
if (!intime()) { return nd.best.score; }                              // 主循环之后
```

`over_time()` 每 1024 节点做一次真实时钟检查，命中后本节点直接按静态估值返回；`intime()` 只读标志位，不再看时钟。被打断的这一层是不完整搜索，**不写置换表**，否则会污染下一轮迭代。

搜索参数封装进 `Node` 结构体（`alpha` / `beta` / `tt` / `list` / `bigger` / `pvs` / `cut`），随递归层传引用，避免十几个形参来回搬。

### 5.2 迭代加深

```cpp
for (ui8 d = 2; d <= MAX_DEPTH; d += 2)
```

只搜偶数深度。奇数层在五子棋里几乎全是「我方落子」节点，收益低、代价高。时间到即中断，保留上一轮完整结果。

### 5.3 Zobrist 置换表

- 每个 `(色, 格)` 一个 64 位随机数，`g_key` 随落子异或；
- **2 路 bucket**：`TTE_SIZE = 1 << 18` 个条目分成 `TTB_SIZE = TTE_SIZE / TTB_WAYS`（`TTB_WAYS = 2`）个 bucket，`tt_bucket(key) = &g_tt[(key >> 1) & (TTB_SIZE - 1)]`；
- 条目 `TTEntry{ key, score, mx, my, depth, flag }`（`depth` 改成了 `ui8`，`MAX_DEPTH = 77` 装得下）；
- `tt_probe` 扫 bucket 两槽找同 key；`tt_store`：空槽直接写，同 key 不覆盖更深的，两槽都满时替换 `depth` 较浅的那槽；
- 每步开头清表（`tt_clear`）。这步在 `timer_start()` **之前**执行，和 `eval_board` / `hash_board` / 根节点 `gen_moves` 都不占搜索预算。清表理由是根节点候选分数来源不一致（部分来自上一步遗留的深条目、部分来自本步新搜索），取最大值时不是同一把尺子。但**清与不清实测各有胜负，差异在噪声内**（见 [04-validation.md](04-validation.md) 3.1），不是严格更优。

### 5.4 候选生成与排序

行掩码圈出「距已有子列差 ≤2 且行差 ≤2」的点：每行先算出本行所有子的 ±2 列掩码，再 OR 到上下 5 行：

```cpp
for (i16 y = 0; y < SIZE; ++y)
{
    ui64 occ = board[0][y] | board[1][y];
    if (!occ) { continue; }
    ui64 m = (occ | (occ << 1) | (occ << 2) | (occ >> 1) | (occ >> 2)) & LOW15;
    for (i16 yy = y0; yy <= y1; ++yy) { cand[yy] |= m; }   // y0..y1 = clamp(y±2, 0, SIZE-1)
}
```

`& ((1ull << SIZE) - 1)` 不能省：`occ << 2` 会把位推到 15/16，下游 `ctz` 会给出 x=15/16 的非法候选（实测去掉后单子局面 24 个候选里 10 个非法）。之后 `bits = cand[y] & ~(board[0][y] | board[1][y])` 只留空格。

gen_cand 之后按落点分数用**单趟插入排序**维护 top-`limit`：小 `limit` 下每次位移只有个位数元素、L1 命中，比选择排序和分治都快（见 [02-optimizations.md](02-optimizations.md) 1）。

当前口径：根节点候选池一次生成到 `MAX_DEPTH`，每层迭代取 `d + i8log2(d)` 手；子节点取 `depth + i8log2(depth)`。历史上的三种模式（根 17 / 根 `d*2` / 根 `min(17, d+log2(d))`）和 70% 分数筛选开关都已删除，重测数据见 [04-validation.md](04-validation.md) 3.4 / 3.5。

## 6. 分层

```
src/main_game.cpp            唯一编译单元
src/core/    TYPE.hpp  DEF.hpp  GLOBAL.hpp
src/engine/  AI_OPEN.hpp  root.hpp  ai_def.hpp  ai_global.hpp
             point_score.hpp  board_score.hpp  gen_moves.hpp  hash.hpp  tt.hpp
             try_move.hpp  time.hpp  search.hpp
src/ui/      UI_OPEN.hpp  FONT_EMBED.hpp  gui.hpp  ui.hpp  layout.hpp  art.hpp
             ui_type.hpp  ui_def.hpp  ui_global.hpp  font.hpp  event.hpp
             icon.hpp  icon_data.hpp  font_data.hpp(生成)
tools/       make_font_header.cpp  make_font_subset.py  msyh.ttf
             make_icon_win.py  make_icon_android.py  make_icons.py
             pack.py  pack_apk.py  make_zips.py
             build_single.ps1  build_apk.ps1  build.sh  build.bat  icon.rc  icon.ico
platform/web/      api.cpp（WASM 入口）  index.template.html  pwa/
platform/android/  AndroidManifest.xml  src/  res/  assets/
platform/build/    构建中间目录（VS obj、脚本 obj，全部忽略）
```

代码分 `src/` 与 `tools/` 两块：`src/` 只有会进产物的东西（一个编译单元 + 三组头文件），`tools/` 全是构建工具和图标资源，不参与链接；`platform/` 放各平台专属的入口、套壳工程和构建中间产物。

命名空间按「谁用」分四层：

- 只有主程序用 → `app`（不能叫 `main`，会和入口函数 `int main()` 重名冲突）。
- 只有 UI 用 → `ui`，内部实现留在 `ui`，不再单独设 `def` 层。
- 只有 AI 用 → `ai`，内部实现留在 `ai`，不再单独设 `def` 层。
- 主程序 / AI / UI 中任意两方都要用 → `core` 的 `TYPE.hpp` / `DEF.hpp` / `GLOBAL.hpp`，不进上面三个命名空间。

`AI_OPEN.hpp` 和 `UI_OPEN.hpp` 只放 `namespace app` 的转发函数（`app::init()`、`app::poll()`、`app::draw()`、`app::ai_think()` 等），主程序只调用这些壳，不直接碰 `ui::` / `ai::`。`#ifdef _WIN32`、字体内嵌、窗口/DPI/字体初始化全部收在 `UI_OPEN.hpp`，`main_game.cpp` 里一个条件编译都没有。

`main_game.cpp` 只包含 5 个大写头：`core/TYPE.hpp`、`core/DEF.hpp`、`core/GLOBAL.hpp`、`engine/AI_OPEN.hpp`、`ui/UI_OPEN.hpp`；要嵌字体再额外 include 一行 `ui/FONT_EMBED.hpp`（不写就在运行时读同目录 `msyh.ttf`。它只管嵌字体，不等于单文件 exe，见 [05-build-release.md](05-build-release.md) 2.5）。AI/UI 的 `def` / `global` / `type` 文件名全部小写。

include 一律从 `src/` 写起（`engine/search.hpp`、`ui/gui.hpp`），所以编译时 include 根是 `src`：CMake 用 `target_include_directories(... PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)`，vcxproj 用 `$(ProjectDir)src`，单文件脚本用 `/I"src"`，WASM 用 `-I../src`。下文提到的头文件路径也都是相对 `src/` 的 include 写法。

**共享状态**：`board`、`bit_at/put/del`、`g_dirs`、`line_span`、`check_win` 放 `core/GLOBAL.hpp` 全局（AI 评估和主程序/网页入口都用）；`g_step_count`、`g_turn_side`、`g_last_x/y` 也是全局（UI 显示、主程序维护）；`g_think_ms` 由 UI 滑条写、AI 读；`g_last_depth/score/ms` 由 AI 写、UI 读——这些都放全局，所以 `ui/ui.hpp` 不再需要 include 任何 `engine/` 头。`step_x/step_y/step_count/me/winner` 只有主程序用，放 `namespace app`。

**界面层与引擎层解耦**：`main_game.cpp` 只用 `bit_put` / `bit_del` / `bit_at` / `check_win` 操作棋盘，不碰任何评估缓存。缓存的唯一同步点是 `ai::root()` 入口的 `eval_board()` + `hash_board()`。`check_win` 特意写成扫描版（不读 `empty_val`），网页入口也能直接复用。

**交互单独封装**：`Event` / `EventType` 放 `core/DEF.hpp`（UI 产出、主程序消费）；`ui/event.hpp` 的 `poll_ui()`（下子 / 重置 / 撤销 / AI / 关窗）和 `poll_hover()` 负责把 SFML 事件换算成棋盘坐标。`main_game.cpp` 只消费事件，人类落子和 AI 落子共用同一个 `play(x, y)`。

**GUI / UI 分家**：`ui/gui.hpp` 只有形状原语（`circle / rectangle / rounded_box / line / sprite / text / text_center / board_grid`），参数就是窗口、中心点、大小、颜色、圆角、线宽，全部在 `namespace ui` 里，`ui/ui.hpp` 直接调用不再加前缀；`ui/ui.hpp` 才认识 `Layout` 和颜色主题，负责算版面。`ui/art.hpp` 只生成纹理（木纹、棋子渐变、圆角），不画界面。版面本身（`struct Layout` + `finish_layout` / `make_horizontal` / `make_vertical` / `make_layout`）单独放 `ui/layout.hpp`，设计像素常量在 `ui/ui_def.hpp`，`ui/ui_type.hpp` 只剩 SFML 类型别名。

## 7. 界面

只剩两个手改基准：`BOARD_BASE = 602`（html canvas 的棋盘边长）、`PANEL_BASE = 200`（html `.panel` 宽）。留白固定 35，`CELL = (BOARD_BASE − 2 × OFFSET) / (SIZE − 1)`——15 路时格距 38，改 `core/DEF.hpp` 的 `SIZE` 时格距自动重算，棋盘仍是 602 见方、两侧留白不变。棋盘细节（星位半径、棋子缝隙和投影、最后一手小圆点和描边）不能再用 `px()` 写死，统一走 `board_px(v, cell) = v × cell / 38` 按格距缩放；面板的 PAD / GAP / 按钮高 / 间距 / 字号仍用 `px()` 按 html 像素比例从基准推出来（改完是 k = 1 的值，实际绘制时再乘 k），两者分开。字号常量 `FS_S / FS_M / FS_L / FS_TITLE / FS_XL = 12 / 14 / 13 / 17 / 19` 是 **f32 标称值**，不取整。

横版只有**一个**缩放基准：

```
k = h / WINDOW_H          // WINDOW_H = OUTER × 2 + BOARD_BASE = 638
```

`k = 1` 就是**初始启动窗口 930×638**（`WINDOW_W = 930`、`WINDOW_H = 638`），它的画面逐项等于 html 最大化窗口：棋盘 602×602 在 `(56, 18)`、`.panel` 200×602 在 `(674, 18)`、面板内全部尺寸就是 html 的 CSS px（`panel_l = 691`、`panel_r = 857`、`panel_pad = 16`、`panel_gap = 14`、`panel_row = 6`、描边 1、按钮高 39.5、滑条圆钮 8、轨道 4、卡片 66.5、字号 17 / 12 / 14 / 13 / 19）。这不是「差不多」：`930×638` 档与 headless Edge 实测的 27 项逐字段差 **0.0000**（见 [04-validation.md](04-validation.md) 第 7.2 节）。

之后任意窗口尺寸都是「**全部线性量 × k**」，一个不漏：

- `OUTER × k`、`STAGE_GAP × k`、`panel_w = PANEL_BASE × k`、`panel_h = h − 2 × OUTER × k`（= 602k，铺满可用高）；
- 面板内一切：`panel_pad / panel_gap / panel_row / btn_h / btn_gap / btn_round / slider_r / slider_h / slider_box_h / turn_r / panel_round / card_h / card_pad / card_round / slider_hit`；
- **描边也乘 k**：`panel_edge = 1 × k`、`btn_edge = 1 × k`、`card_edge = 2 × k`、棋盘网格线宽 `board_line_w = 1 × k`。旧实现把面板描边写死 1.0，是「大窗里描边相对变细」的根因；
- **字号存 f32 标称值**：`title_fs = 17k`、`turn_label_fs = 12k`、`turn_fs = 14k`、`slider_fs = 12k`、`stats_fs = 12k`、`btn_fs = 13k`、`hint_fs = 12k`、`card_fs = 19k`；行高 `1.5 × 标称`、统计行高 `1.75 × 标称`、字距 `1 × 标称`，几何严格线性。取整只发生在把字号交给 SFML 的那一瞬间（见下面「文字单独处理」）。

棋盘：`board = min(avail_w − panel_w − STAGE_GAP×k, panel_h)`，`avail_w = w − 2 × OUTER×k`，**无上限、无下限**（只保留 `max(0, …)` 防负数）。定位：面板**顶天立地**（`panel_y = OUTER×k`、`panel_h = 602k`），棋盘在可用高里**垂直居中**（`board_y = OUTER×k + max(0, (panel_h − board)/2)`；`board == panel_h` 时居中量为 0），棋盘 + 缝 + 面板作为整体**水平居中**（`stage_x = OUTER×k + max(0, (avail_w − (board + gap + panel_w))/2)`，对齐 html `.wrap` 的 `justify-content: center`）。

**没有任何 clamp**：`min(1, …)`、`PANEL_K_MIN`、`FS_SCORE_MIN_ABS`、旧的「左区宽 < avail_w/4」宽度兜底整段全部删除。只保留三类**物理保护**（不是设计下限）：① 尺寸 `max(0, …)` 防负数、`side = 0` 时 `board_k = 0` → 格距 / 棋子 / 圆角 / 线宽全 0，绘制层对非正尺寸直接跳过；② `setCharacterSize ≥ 1`（SFML 硬要求）；③ 版面二选一仍按棋盘大小比较。
窗口最小尺寸锁在 `WINDOW_MIN_W / WINDOW_MIN_H = px(77)`（`ui.hpp` 的 `apply_min_size`，按 DPI 换成物理像素，`get_window` / `init` 的 DPI 校正分支 / `WM_DPICHANGED` 三处调用）。77 逻辑像素下棋盘 46.6、格距 2.94，只拦「拖到 0」，不保证可读；Windows 自身还有约 136×39 的系统下限，实机通常先撞到它。
可证：`930×638 → 465×319 → 1395×957 → 1860×1276 → 2325×1595` 五档下 `Layout` 全部 84 个 f32 字段的比值精确等于 0.5 / 1.5 / 2 / 2.5（最大相对偏差 1.7e-07，见 04-validation 第 7.1 节）。

> **这是 exe 有意偏离 html 的一处设计（横版不设上限）**。html 的 canvas 由 `fitCanvas()` 封顶 602、`.panel` 有 `max-width: 602px`，窗口再大两者都不再长。exe 让棋盘和侧栏按 `k` 一起铺满可用区域：1920×1080 → 1019.06（1.693 × 602）、2560×1440 → 1358.75（2.257 × 602）。**棋盘因此不吃任何纹理缩放**（第 7 条的技术结论）：整屏缓存 RenderTexture 不解决问题（固定分辨率贴图做 blit 一样会糊），正确做法是棋盘底色与木纹全部矢量绘制——`draw_screen()` 里不再有 `sprite(board_tex(), …)`，改成 `rounded_box(...)` 画底色（圆角 `BOARD_ROUND × board_k`）+ `grain_lines()` 生成 86 条木纹折线（行距 `GRAIN_STEP × board_k`、振幅 `GRAIN_AMP × board_k`、两端相位用设计基准像素，与旧 602 纹理逐条对应），一次性塞进一个 `VertexArray(PrimitiveType::Lines)`（3956 顶点 / 1 个 draw call）。落进上下圆角带的采样点按圆弧解析裁剪 x 范围，所以木纹不会越出四角（实测越界 ≤ 0.00001 px）。代价实测可忽略：1920×1080 下棋盘部分从 0.113~0.158 ms 变成 0.157~0.170 ms（+0.008~+0.051 ms）。棋子仍用 `BALL_TEX_N = 128` 纹理，因为现实窗口下棋子直径上限约 120 px（4K 全屏），**始终是缩小采样**，不会糊——这一条与棋盘相反，别一起改。

竖版按**宽**缩放：`k = w / (2 × OUTER + PANEL_W) = w / 606`（`PANEL_W = px(570)` 是面板自然宽，`PANEL_H = px(431.5)` 是自然高）。面板 `panel_w = avail_w` 横跨整行、`panel_h = PANEL_H × k`、`panel_k = k`；棋盘 `board_side = min(avail_w, max(0, avail_h − STAGE_GAP × k − panel_h))`，水平居中，整体垂直居中。

交接点 `r* = (1 + c2) / (1 + c1) = 1.2888`（`c1 = 0.395` 横版吃高、`c2 = 0.798` 竖版吃宽），`h > 1.2888w` 走竖版。因 `c2 < r*`，「被选中」必然推出「放得下面板」，`max(0, …)` 永不生效；只需 `PANEL_H < 1482` 保持成立（现在 431.5）。

横版不再有任何「宽度兜底」分支：`board = min(avail_w − panel_w − gap, panel_h)` 在窗口窄到放不下时自然退化到 0（随后 `make_layout()` 的棋盘大小比较会转竖版），不需要为了「让棋盘非零」去反算 `panel_k`。`finish_layout()` 只负责在调用方给定的 `panel_h` 内排版：上半部分从上沿顺序排，按钮和提示区从下沿反推贴底（等价 html `.actions` 的 `margin-top:auto`）。

面板行距一律由 html 的控件盒高推出：`input[type=range]` 实测 16px，4px 轨道在盒内垂直居中，所以轨道中线 = 滑条行盒顶 + `SLIDER_BOX_H / 2` = **+8px**（不是 +轨道高 4），下一段从「行盒顶 + 16 + `panel_gap`」开始。按钮高按 html 实测 **39.5**（13px × line-height 1.5 + 9px×2 padding + 2 边框），终局卡片高 **66.5**（19px × 1.5 + 18px×2 padding + 2 边框）；卡片下沿之外不再画任何细线（`.toast::after` 与 `CARD_RULE_BOTTOM` 已删）。这些数都是 headless 浏览器量 `getBoundingClientRect()` 得来的，改任一 padding / gap / 行高 / 字号都要重新实测。

面板宽度 200 的推导：局面分最长按 i64 下限 20 字符算，基准字号 12px 缩到 10px 时 20 字符实测 118px；加「局面分」标签列 3.6em×12px = 43.2px、左右 padding 32px、边框 2px ≈ 195 → 取 200px，数值列留下 **122.8px**。

**局面分的缩字下限是纯比例式**（2026-12-12 修正）：`fs_min = max(1, floor(FS_SCORE_MIN × k))`，`FS_SCORE_MIN = 10`。旧的 `SCORE_W_EM20 = 13.2em` 解析估算与绝对下限 `FS_SCORE_MIN_ABS = 5` 都已删除，理由是「装得下」这件事已经被比例不变性证完：数值列宽 `(200 − 2×16 − 2×1 − 3.6×12) × k = 122.8k`，20 字符 @10px 实测 118.0px，两者都是线性量，所以任意 k 下 `118.0k ≤ 122.8k`，余量恒 ≥ 4.8k；`floor` 只会让 `fs_min ≤ 10k`，仍然装得下。`ui.hpp` 里保留按**实测宽度**逐级缩字的循环作安全网，分两段：① 从 `stats_fs` 收到设计下限；② 允许越过设计下限收到 1px。第二段是必需的——SFML 的逐字形步进是整数，20 字符的 em 比在小字号下会从 11.80em（10px）升到 13.17em（6px），所以 k < 0.85 的窄窗里设计下限自己可能就装不下（700×400 的 `fs_min = 6` → 79.0 > 76.99）。标签列仍是 `3.6em × stats_fs`（CJK 1em/字，3 字标签空间足够），数值列宽记在 `Layout::stats_val_w`。

思考预算滑条是 140 个刻度（139 段）：`100..7000` 每 100 一档（70 点），`7000..77000` 每 1000 一档（71 点），7000 共用。exe 的 `tick_from_think` / `think_from_tick` 与网页的 `msToTick` / `tickToMs` 正反换算一致，圆钮位置按刻度反算，不再线性映射。圆钮中心行程与 html 原生 `input[type=range]` 的拇指对齐：**轨道视觉长度仍是内容宽**（`track_x0 = panel_l` / `track_x1 = panel_r`，绘制与已选段用它），**圆钮中心只在 `[track_x0 + slider_r, track_x1 − slider_r]` 之间走**（`slider_r = 8 × panel_k`，正是 html 拇指半径 8px），拖拽换算先把鼠标 x 夹到行程区间再算 `t`（否则两端各有一段死区，手感会「黏住」），点击判定用整盒 `[track_x0 − hit, track_x1 + hit]`（与 html 整盒可点一致）。

切换规则：`make_layout()` 把横版和竖版都算一遍，**哪种棋盘边长更大就用哪种**。横版被右栏挤小、已经不如竖版时就转竖版；这样窄高窗口也不会为了留横版而牺牲棋盘。

系统缩放：窗口按物理像素创建（125% → 乘 1.25），`ui::resize()` 再除以 `ui::g_dpi` 得到 CSS 逻辑像素，视图和版面用同一套逻辑单位，因此 exe 的 602px 棋盘与 html 的 602 CSS px 在屏幕上一样大。

系统缩放是**可运行时变更**的（改缩放、把窗口拖到另一块不同 DPI 的显示器都不用重启），实现在 `ui/UI_OPEN.hpp`：

- 建窗后把窗口过程子类化一次：`SetWindowLongPtrW(GWLP_WNDPROC)`（x86 走 `SetWindowLongW`）+ `CallWindowProcW` 转交原始 proc，只在 `#ifdef _WIN32` 下编。没选 comctl32 的 `SetWindowSubclass`：user32 本来就在链接行里（本文件已用它四个 DPI/窗口 API），comctl32 要多改 vcxproj / CMakeLists / `build_single.ps1` 三处；而且 SFML 不做子类化，本进程是该 HWND 唯一的子类化者、装完不拆，「保存的原始 proc 被第三方覆盖」这条风险在这里不成立。
- `WM_DPICHANGED`（`0x02E0`）：`wParam` 低 16 位是新 DPI，`new_scale = LOWORD / 96` 夹在 `[1, 3]`；**先**写 `ui::g_dpi`，**再**按 `lParam` 的 `RECT*` 调 `SetWindowPos(..., SWP_NOZORDER | SWP_NOACTIVATE)`。顺序不能反：`SetWindowPos` 会立刻产生 `WM_SIZE → SFML Resized → ui::resize()`，那条通路必须已经用上新比例。全程不碰 SFML 事件队列、不新增第二条重排路径。
- 防御分支：`lParam` 为空或建议尺寸为 0 时只更新 `g_dpi`，再用 `g_window.getSize()`（客户区，不是含边框的 `GetWindowRect`）重跑一次 `ui::resize()`。
- 初始尺寸用建窗后的 `GetDpiForWindow(hwnd)`（Win10 1607+）校正，取不到才退回 `GetDpiForSystem()`；混合 DPI 多屏下首次启动落到非主屏时不会算错。
- 棋盘与字体都不需要因 DPI 变化重建：棋盘是**矢量**的（2026-12-12 起不再有 `board_tex()`，`BOARD_TEX_N` 已删），每帧按逻辑坐标现画，DPI 只改「逻辑 → 物理」的比例，与内容无关；棋子纹理 `ball_tex()` 固定按 `BALL_TEX_N = 128` 生成一次，绘制时由 `sprite()` 按逻辑尺寸缩放，同样是缩小采样。字体每帧由 `pixel_ratio()` 现算 CHARACTER SIZE 再按残差补偿缩放，比例一变下一帧就是按新分辨率栅格化的字形（见下段）。
- 没改的部分：窗口初始尺寸仍是 `WINDOW_W / WINDOW_H × g_dpi`，`Resized` 仍走原来的 `ui::resize()`，事件语义、按钮 id、滑条刻度换算都不受影响。**取整方式**（2026-12-11 修正）：`g_dpi` 乘法结果必须 `std::lround` 后再转 `ui32`（`get_window()` 与 `init()` 里 `setSize` 两处一致）。旧实现用 `cast_<ui32>`（截断），125% 下 `638 × 1.25 = 797.5` 被截成 797，除以 1.25 得回 637.6 的逻辑高，`panel_h` 变成 601.6 这种非整数；改成 `lround` 后客户区 1163×798、逻辑 930.4×638.4、`panel_h = 602.4`。注意 `930 × 1.25 = 1162.5` 按「半值远离零」进位得到 1163（不是 1162），与 `WM_DPICHANGED` 里 Windows 建议的 rect（1163×798）完全一致，两条建窗路径不再差 1px。

文字单独处理：SFML 的 `setCharacterSize` 只能是**整数**，且是按「逻辑像素」栅格化的，视图放大后等于把小图拉伸，高缩放屏上笔画会发虚、看着比 html 小。`ui/gui.hpp` 的 `text` / `text_center` / `text_size` 接 **f32 字号**，内部：

```cpp
ui16 C = max(1, lround(size * pixel_ratio()));   // 按物理像素栅格化
f32  s = size / C;                               // 补偿取整残差
t.setCharacterSize(C);  t.setScale({s, s});      // 屏幕上的字形尺寸精确等于 size
```

旧实现是 `C = size × dpi`、`scale = 1 / dpi`，物理尺寸只对到整数，再加上 `Layout` 里的字号被 `ui16` 截断，`k < 1` 时行高会系统性偏大（上一轮 h=200 行盒交叠 1.18px 的根因）。新式让「几何用的标称字号」和「屏幕上的实际字号」是同一个数，所以任意 k 下 `1.5 × fs` 的行高与字形都不打架（本轮 h=120 档行盒重叠也是 0.000）。横向对齐按 CSS 的 inline 盒子算：`text_advance()` 取最后一个字形的步进宽度（含尾随空格）再乘同一个 `s`，`text()` 贴步进原点、`text_center()` 按步进宽度居中；竖直统一取墨迹盒中线（`(bounds.y + h/2) × s`），中英文混排时顶边才不会错开。实测 simhei 的墨高约为 0.895–0.926 em，雅黑约为 0.921–0.967 em，同一名义字号下前者平均小 4–6%，这就是 exe 看着比 html 字小的原因。字体因此换成从系统雅黑裁出的 `tools/msyh.ttf`（`tools/make_font_subset.py` 生成，GB2312 一级 + ASCII + 中文标点，约 3 MB），和 html 的 `"Segoe UI", "Microsoft YaHei"` 中的中文字形一致；exe 体积也由约 14 MB 降到约 8 MB。

面板从上到下是标题（`五子棋 SFML`，面板内不放图标）、轮到、思考预算滑条、四项统计、撤销·重开 / 让 AI 走、固定提示 `7777777`（写死一行，状态变化不会把按钮顶走）。深度 / 手数 / 用时 / 局面分共用同一列起点，三版一致。棋盘底色与木纹、网格线、星位、最后一手黄点、圆角面板 / 按钮全部是**矢量**绘制（网格线用 `line_w = 1 × board_k` 的细矩形，不用 `Vertex` Lines——后者只能出 1 物理像素，放大后网格线相对棋盘会越来越细）；只有棋子渐变的径向纹理来自 `art.hpp`。悬停是半透明子。深绿配色（`#1e3d2a` 棋盘）。

### 7.1 网格线与星位的像素对齐（2026-12-12）

**问题**：棋盘缩小后网格线部分消失、剩下的有的粗有的细；星位看着有的粗有的细（甚至整颗不见）。代码里**没有任何**对线宽的取整（`board_line_w` 是 `px(1) × board_k`，`f32`，严格线性），真正的整化发生在 GPU 光栅化。

`board_grid()` 用 `RectangleShape`（`rectangle()`，关抗锯齿）画网格线。无 AA 的四边形按**像素中心**采样、半开区间：

```
像素 m 被覆盖  ⇔  m + 0.5 ∈ [y0, y0 + w_phys)      w_phys = line_w × pixel_ratio()
```

`w_phys ∉ ℤ` 时，覆盖几个像素取决于这条线落在亚像素的哪个相位（`y0 = frac(边缘坐标)`）：

- `w_phys = 0.78`（125% 屏、`k = 0.63`）：约 **1/5 的线一个像素中心都没盖到 → 整条消失**；
- `w_phys = 1.25`（125% 屏、`k = 1.0`）：约 **1/4 的线跨两个中心 → 2px**，其余 1px → 粗细不均；
- 每条线的落点 `i × cell × pixel_ratio` 的小数部分各不相同，所以每条线独立"掷骰子"；横线一组、竖线一组，两组的图案还不一致。

**结论**：位置必须严格 ∝ k（否则棋盘比例会变），但**粗细不能**——粗细分母是"整像素"，亚像素宽度在无 AA 的管线里没有表达能力，不是 0 就是多算一个像素。所以只对**网格线宽**做像素吸附：

```cpp
// ui/gui.hpp —— 只给网格线用
inline f32 stroke_w(cf32 logical_w)     // 入参 / 返回都是逻辑像素
{
    if (logical_w <= 0.f) { return 0.f; }
    cf32 d = pixel_ratio();
    return std::max(1.f, std::round(logical_w * d)) / d;   // w_phys / d
}
```

- 返回 `w_phys / d` 而不是物理值：调用方的坐标系统是逻辑的。
- 用 `round` 不用 `ceil`：误差在 ±0.5 物理像素内**双向**分布，长期看线宽最接近设计值；`ceil` 会系统性偏粗 0.5px。
- 吸附后宽度恒为整数物理像素，任何落点都恰好覆盖整数个像素中心（`N = 1` 时对所有相位恒为 1），粗细恒定且不会消失。
- `board_grid()` 里进函数算一次、循环里不再算；`dpi` 只从 `pixel_ratio()` 取，`layout.hpp` 仍是**纯计算**（不 include 任何运行期状态）。

**星位是另一套规则，不能照抄线宽**。星位是**实心圆**（`CircleShape`，默认 30 边形，无 AA），消失条件比线苛刻：

- 半径 0.5 物理像素的圆，只有圆心恰好落在像素中心时才盖住 1 个像素；圆心落在像素**角**上时到 4 个相邻中心的距离都是 `√2/2 ≈ 0.707 > 0.5` → **一个像素都不盖，整颗消失**。所以"直径 ≥ 1 物理像素"不够，最坏要 `√2/2`；
- 即使不消失，各颗星位的落点小数部分不同，半径不变时覆盖像素数会在 **0~4 之间变**，视觉上就是"有的星位大一点有的小一点"。

因此星位做**两件事**（都在 `board_grid()` 内部，`ui.hpp` 不用动）：

```cpp
cf32 d = pixel_ratio();
cf32 star_rp = std::max(0.5f, std::round(star_r * d)) / d;   // 半径：整数物理像素，≥0.5
// 圆心：吸附到物理像素中心
cx = (std::floor(sx * d) + 0.5f) / d;  cy = (std::floor(sy * d) + 0.5f) / d;
```

圆心在像素中心 + 半径是整数物理像素 ⇒ 每颗星位覆盖的像素个数**与形状完全一致**、且恒 ≥ 1（实测：125% 屏 930×638 → 5 颗都是 **45 个像素**、外接框 8×7；700×400 → 25 个、外接 6×5；640×360 / 400×300 → 9 个、外接 4×3；模拟与实机逐像素一致）。像素数比外接框少，是因为 `CircleShape` 是 30 边形、顶点恰好压在外接框上，top-left 填充规则会剔掉贴边那一侧，不要按 `w×h` 反推像素个数。
代价：圆心**每轴**最多偏 0.5 物理像素（双轴同时吸附，欧氏上界 `√2/2 ≈ 0.707` 物理像素 ≈ 0.566 逻辑像素；这是"两轴都吸附"的数学下界，只吸一轴会破坏 5 颗形状一致性，故接受）、半径取整误差 ≤ 0.5 物理像素；星位相对网格交点可能差 0.6 逻辑像素，肉眼不可见。

**不吸附的部分**（本次范围明确收缩，见 04-validation 第 8 章）：

| 项 | 处理 | 说明 |
|---|---|---|
| 网格线宽 `board_line_w` | `stroke_w` | 本轮唯一目标 |
| 星位圆心 / 半径 | 吸附（如上，规则不同源） | 用户追加要求 |
| 面板 / 按钮 / 终局卡片 / 最后一手圆点描边 | **不吸附**，直接传 `Layout` 原值 | 同一机理的隐患，**已知遗留**：`k < 0.8`（125% 屏窗高 < 510）时个别边可能缺失 |
| 滑条轨道高 `slider_h` | **不吸附** | 同上 |
| 木纹 | 不动 | `PrimitiveType::Lines` 由硬件光栅化成 1 物理像素线，无亚像素宽度问题 |
| 一切位置 / 布局量 | **不吸附** | `board_x / cell / panel_w / btn_h / …` 仍严格 `设计值 × k`，`Layout` 一个字段都没改 |

**带来的可见副作用**：`k = 1`（125% 屏）时网格线从 1.25 物理像素变成 1 物理像素、星位半径从 4.25 变成 4，线/点略细一点点。这是"粗细恒定"的代价，也是唯一可行的取舍——1.25px 是画不出来的。
