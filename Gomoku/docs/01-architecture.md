# 架构与实现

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

落一子只需重算它 4 条线上 ±4 范围内的点，这就是「增量维护」的全部内容。

**为什么空点要分两套**：同一个空点，黑落和白落的意义不同，等级不同、组合分也不同，所以 `empty_levels` / `empty_val` 各有两份。这也让 `AI_check_win` 能直接读 `empty_val[me][place] >= S_5` 判「我落这里能不能成五」。

## 3. 撤销栈

因为搜索树里「落子—递归—撤销」三步反复执行，各步开销必须对称，所以 `do_move` 在改动任何缓存之前先把旧值压进 `UndoRec` 栈，`undo_move` 逆序弹栈还原，回溯时完全不需要重算窗口。

```cpp
struct UndoRec { ui16 place; ui8 d, kind; Level lv; i64 v; };
constexpr ui16 UNDO_MAX   = AI_DEPTH * 64;   // 77 × 64 = 4928
constexpr ui8  UNDO_DEPTH = AI_DEPTH + 7;
```

`undo_base[depth]` 记录每层进入时的栈顶，`undo_move` 只弹到该位置，保证层间不串。

## 4. 局面评估

### 4.1 棋型查表

沿每个方向取以目标点为中心的 **6 格窗口**（判型用），扫一条线时用 9 格窗口滑出 4 个 6 格窗口：

```cpp
constexpr Level enlevel(const ui8* window, i16 k = -1)
{
    return g_enlevel.v[enlevel_index(window) + (k < 0 ? 0 : POW2X2[k])];
}
```

`g_enlevel` 是 4096 项的编译期表（每格 2 位，编码 空/己/敌/非法）。参数 `k` 表示「把窗口第 k 格改成己方」，用来算空点落子后的等级，正好等于 `index + POW2X2[k]`。

等级序：

```
LV_NONE → LV_JJO2 → LV_JO2 → LV_CO2 → LV_S3 → LV_JO3 → LV_CO3 → LV_S4 → LV_O4 → LV_5
```

四个方向的等级组成 4 元组，查 `g_combo`（10000 项编译期表）得到该点总分，能识别双活三、四三等组合。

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
i16 n = gen_moves(nd.me, child_limit(nd.depth), nd.list);
if (n <= 0) { return board_val[nd.me] - board_val[nd.me ^ 1]; }
```

根节点先 `AI_check_win` 查「起手成五」，命中直接返回；其余手依次 `do_move` → 递归 → `undo_move`。第一手用全窗口，之后用零窗口试探，超出再补搜（PVS）。

超时处理：

```cpp
if (!intime()) { return nd.best.score; }
```

被打断的这一层是不完整搜索，**不写置换表**，否则会污染下一轮迭代。

搜索参数封装进 `Node` 结构体（`alpha` / `beta` / `tt` / `list` / `bigger` / `pvs` / `cut`），随递归层传引用，避免十几个形参来回搬。

### 5.2 迭代加深

```cpp
for (ui8 d = 2; d <= AI_DEPTH; d += 2)
```

只搜偶数深度。奇数层在五子棋里几乎全是「我方落子」节点，收益低、代价高。时间到即中断，保留上一轮完整结果。

### 5.3 Zobrist 置换表

- 每个 `(色, 格)` 一个 64 位随机数，`g_key` 随落子异或；
- 表按 `key & mask` 直接寻址，条目存 `深度 / 分数 / 最佳手 / 边界类型`；
- 只覆盖不比自己更深的条目。

每步开头清表（`tt_clear`）。这步在 `timer_start()` **之前**执行，和 `eval_board` / `hash_board` / 根节点 `gen_moves` 都不占搜索预算。清表理由是根节点候选分数来源不一致（部分来自上一步遗留的深条目、部分来自本步新搜索），取最大值时不是同一把尺子。但**清与不清实测各有胜负，差异在噪声内**（见 [04-validation.md](04-validation.md) 3.1），不是严格更优。

### 5.4 候选生成与排序

5 格模板掩码圈出「离已有子足够近」的点：

```cpp
gen_cand(cand);                                       // 每行一个 ui64 位图
ui64 bits = cand[y] & ~(board[0][y] | board[1][y]);   // 只留空格
```

再按落点分数用**单趟插入排序**维护 top-`limit`：小 `limit` 下每次位移只有个位数元素、L1 命中，比选择排序和分治都快（见 [02-optimizations.md](02-optimizations.md) 1）。

当前口径：根节点候选池一次生成到 `MAX_DEPTH`，每层迭代取 `d + i8log2(d)` 手；子节点取 `depth + i8log2(depth)`。历史上的三种模式（根 17 / 根 `d*2` / 根 `min(17, d+log2(d))`）和 70% 分数筛选开关都已删除，重测数据见 [04-validation.md](04-validation.md) 3.4 / 3.5。

## 6. 分层

```
src/main_game.cpp            唯一编译单元
src/core/    TYPE.hpp  DEF.hpp  GLOBAL.hpp
src/engine/  AI_OPEN.hpp  ai.hpp  ai_def.hpp  ai_global.hpp
             point_score.hpp  board_score.hpp  gen_moves.hpp  hash.hpp  tt.hpp
             try_move.hpp  time.hpp  search.hpp
src/ui/      UI_OPEN.hpp  SINGLE_FILE.hpp  gui.hpp  ui.hpp  layout.hpp  art.hpp
             ui_type.hpp  ui_def.hpp  ui_global.hpp  font.hpp  event.hpp
             icon.hpp  icon_data.hpp  font_data.hpp(生成)
tools/       make_font_header.cpp  make_icon_win.py  make_icon_android.py
             make_icons.py  pack.py  pack_apk.py  make_zips.py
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

`AI_OPEN.hpp` 和 `UI_OPEN.hpp` 只放 `namespace app` 的转发函数（`app::init()`、`app::poll()`、`app::draw()`、`app::ai_think()` 等），主程序只调用这些壳，不直接碰 `ui::` / `ai::`。`#ifdef _WIN32`、单文件字体、窗口/DPI/字体初始化全部收在 `UI_OPEN.hpp`，`main_game.cpp` 里一个条件编译都没有。

`main_game.cpp` 只包含 5 个大写头：`core/TYPE.hpp`、`core/DEF.hpp`、`core/GLOBAL.hpp`、`engine/AI_OPEN.hpp`、`ui/UI_OPEN.hpp`；单文件模式再额外 include 一行 `ui/SINGLE_FILE.hpp`（不写就是普通模式）。AI/UI 的 `def` / `global` / `type` 文件名全部小写。

include 一律从 `src/` 写起（`engine/search.hpp`、`ui/gui.hpp`），所以编译时 include 根是 `src`：CMake 用 `target_include_directories(... PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)`，vcxproj 用 `$(ProjectDir)src`，单文件脚本用 `/I"src"`，WASM 用 `-I../src`。下文提到的头文件路径也都是相对 `src/` 的 include 写法。

**共享状态**：`board`、`bit_at/put/del`、`g_dirs`、`line_span`、`check_win` 放 `core/GLOBAL.hpp` 全局（AI 评估和主程序/网页入口都用）；`g_step_count`、`g_turn_side`、`g_last_x/y` 也是全局（UI 显示、主程序维护）；`g_think_ms` 由 UI 滑条写、AI 读；`g_last_depth/score/ms` 由 AI 写、UI 读——这些都放全局，所以 `ui/ui.hpp` 不再需要 include 任何 `engine/` 头。`step_x/step_y/step_count/me/winner` 只有主程序用，放 `namespace app`。

**界面层与引擎层解耦**：`main_game.cpp` 只用 `bit_put` / `bit_del` / `bit_at` / `check_win` 操作棋盘，不碰任何评估缓存。缓存的唯一同步点是 `ai::AI()` 入口的 `eval_board()` + `hash_board()`。`check_win` 特意写成扫描版（不读 `empty_val`），网页入口也能直接复用。

**交互单独封装**：`Event` / `EventType` 放 `core/DEF.hpp`（UI 产出、主程序消费）；`ui/event.hpp` 的 `poll_ui()`（下子 / 重置 / 撤销 / AI / 关窗）和 `poll_hover()` 负责把 SFML 事件换算成棋盘坐标。`main_game.cpp` 只消费事件，人类落子和 AI 落子共用同一个 `play(x, y)`。

**GUI / UI 分家**：`ui/gui.hpp` 只有形状原语（`circle / rectangle / rounded_box / line / sprite / text / text_center / board_grid`），参数就是窗口、中心点、大小、颜色、圆角、线宽，全部在 `namespace ui` 里，`ui/ui.hpp` 直接调用不再加前缀；`ui/ui.hpp` 才认识 `Layout` 和颜色主题，负责算版面。`ui/art.hpp` 只生成纹理（木纹、棋子渐变、圆角），不画界面。版面本身（`struct Layout` + `finish_layout` / `make_horizontal` / `make_vertical` / `make_layout`）单独放 `ui/layout.hpp`，设计像素常量在 `ui/ui_def.hpp`，`ui/ui_type.hpp` 只剩 SFML 类型别名。

## 7. 界面

只剩两个手改基准：`BOARD_BASE = 602`（html canvas：留白 35 + 格距 38×14 + 留白 35）、`PANEL_BASE = 190`（html `.panel` 宽）。PAD / GAP / 字号 / 按钮高 / 间距全用 `px()` 按 html 像素比例从这两个数推出来，改基准整版跟着走。

横版：右栏宽随可用高度等比缩放，**不设 190 上限**；棋盘取左区最大正方形并在左区居中，同样不设 602 上限。窗口变窄时右栏变小，内部一律乘 `kr`，比例不变。

竖版：棋盘和面板按 `602 : 400` 高度比一起缩放塞进窗口（`k = min(avail_w/602, (avail_h-16)/(602+400))`）。400 是逐项相加的内部内容高 386，再加 14 给字号取整和字形下沿留余量——实测 392 时小窗下“手数”的下沿仍会被按钮边框切掉。面板 `width:100%` 铺满可用宽度，内部字号 / 行高 / 间距跟整体 `k` 走；按钮和滑条横向拉开。html 的 880px 断点只用来定初始窗口宽度，exe 不再按固定宽度切换。

横版右栏同样按“内容塞得下”反推缩放：`kr = min(avail_h/602, (avail_w-16)/(190+400))`。否则窄高窗口里棋盘会被右栏挤小，而面板内部还按较大的 `kr` 排版，最后一行统计就跑到按钮下面。`finish_layout()` 最后还兜底 `panel_h = max(panel_h, 400*kr)`。

切换规则：`make_layout()` 把横版和竖版都算一遍，**哪种棋盘边长更大就用哪种**。横版被右栏挤小、已经不如竖版时就转竖版；这样窄高窗口也不会为了留横版而牺牲棋盘。

系统缩放：窗口按物理像素创建（125% → 乘 1.25），`ui::resize()` 再除以 `ui::g_dpi` 得到 CSS 逻辑像素，视图和版面用同一套逻辑单位，因此 exe 的 602px 棋盘与 html 的 602 CSS px 在屏幕上一样大。

文字单独处理：SFML 的 `setCharacterSize` 是按「逻辑像素」栅格化的，视图放大后等于把小图拉伸，高缩放屏上笔画会发虚、看着比 html 小。`ui/gui.hpp` 的 `text` / `text_center` / `text_size` 改成先把 `characterSize` 乘 `g_dpi` 栅格化，再用 `setScale(1/g_dpi)` 缩回逻辑尺寸，字形尺寸不变、分辨率和 html 一致。实测（`C:\Windows\Fonts\simhei.ttf`，em = characterSize，`FT_Set_Pixel_Sizes`）SFML 与浏览器在同一名义字号下的墨高一致：12px 时两边都是 11~12px，17px 时都是 16px，所以字号本身是齐的，差的是栅格化分辨率。

面板从上到下是标题（`五子棋 SFML`，面板内不放图标）、轮到、思考预算滑条、四项统计、撤销·重开 / 让 AI 走、固定提示 `7777777`（写死一行，状态变化不会把按钮顶走）。深度 / 手数 / 用时 / 局面分共用同一列起点，三版一致。棋盘线用 `Vertex` 一次画完；木纹、棋子渐变与投影、最后一手黄点、圆角面板/按钮由 `art.hpp` 按 html 的 canvas/CSS 参数生成纹理，悬停是半透明子。深绿配色（`#1e3d2a` 棋盘）。
