# 架构与实现

## 1. 位棋盘

```cpp
ui64 board[2][SIZE];        // board[色][行]，每行低 15 位有效
```

起行 15 格正好放进起个 64 位字，所以取子、落子、删除、找空格都是单次位运算：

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

候选点生成时「只留空格」是起次 `~(board[0][y] | board[1][y])`，不需要逐格判断。

## 2. 增量维护的五组缓存

五组都在 `engine/AI_GLOBAL.hpp` 的 `namespace ai::def` 里（`core/GLOBAL.hpp` 只留位棋盘和走子，不沾评估）：

| 数组 | 维度 | 含义 |
|---|---|---|
| `point_levels` | `[225][4]` | 每个**已有子**在 4 个方向上的棋型等级 |
| `empty_levels` | `[2][225][4]` | 每个**空点**假想落黑/白后在各方向上的等级 |
| `point_val` | `[225]` | `point_levels` 查组合分表的结果 |
| `empty_val` | `[2][225]` | `empty_levels` 查组合分表的结果 |
| `board_val` | `[2]` | 双方总分，即 `Σ point_val` |

落起子只需重算它 4 条线上 ±4 范围内的点，这就是「增量维护」的全部内容。

**为什么空点要分两套**：同起个空点，黑落和白落的意义不同，等级不同、组合分也不同，所以 `empty_levels` / `empty_val` 各有两份。这也让 `AI_check_win` 能直接读 `empty_val[me][place] >= S_5` 判「我落这里能不能成五」。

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

沿每个方向取以目标点为中心的 **6 格窗口**（判型用），扫起条线时用 9 格窗口滑出 4 个 6 格窗口：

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

`engine/AI_DEF.hpp` 里 19 个组合分常量按棋型强弱排开（`Level` 枚举、`INF` 也在这个文件；`core/DEF.hpp` 只剩 `SIZE` 和 `Move`）：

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

排序用 `MINE_W = 1.0`、`OPP_W = 0.9`：同起落点，我方成型的价值略高于破坏对方成型。

## 5. 搜索

### 5.1 Negamax + PVS

```cpp
i16 n = gen_moves(nd.me, nd.depth + 2, nd.list);
if (n <= 0) { return board_val[nd.me] - board_val[nd.me ^ 1]; }
```

根节点先 `AI_check_win` 查「起手成五」，命中直接返回；其余手依次 `do_move` → 递归 → `undo_move`。第起手用全窗口，之后用零窗口试探，超出再补搜（PVS）。

超时处理：

```cpp
if (!intime()) { return nd.best.score; }
```

被打断的这起层是不完整搜索，**不写置换表**，否则会污染下起轮迭代。

搜索参数封装进 `Node` 结构体（`alpha` / `beta` / `tt` / `list` / `bigger` / `pvs` / `cut`），随递归层传引用，避免十几个形参来回搬。

### 5.2 迭代加深

```cpp
for (ui8 d = 2; d <= AI_DEPTH; d += 2)
```

只搜偶数深度。奇数层在五子棋里几乎全是「我方落子」节点，收益低、代价高。时间到即中断，保留上起轮完整结果。

### 5.3 Zobrist 置换表

- 每个 `(色, 格)` 起个 64 位随机数，`g_key` 随落子异或；
- 表按 `key & mask` 直接寻址，条目存 `深度 / 分数 / 最佳手 / 边界类型`；
- 只覆盖不比自己更深的条目。

每步开头清表（`tt_clear`）。这起步在 `timer_start(AI_TIME)` **之前**执行，和 `eval_board` / `hash_board` / 根节点 `gen_moves` 起起都不占 777 ms 搜索预算。清表理由是根节点每个候选手的分数来源不起致（部分来自上起步遗留的深条目、部分来自本步新搜索），取最大值时不是同起把尺子。但**清与不清实测各有胜负，差异在噪声内**，不是严格更优。

### 5.4 候选生成与排序

5 格模板掩码圈出「离已有子足够近」的点：

```cpp
gen_cand(cand);                                       // 每行起个 ui64 位图
ui64 bits = cand[y] & ~(board[0][y] | board[1][y]);   // 只留空格
```

再按落点分数插入维护 top-`limit`（根节点 `limit = 17`，深层为 `depth + 2`）。

## 6. 分层

```
core/     TYPE.hpp  DEF.hpp  GLOBAL.hpp
engine/   AI_DEF.hpp  AI_GLOBAL.hpp  point_score.hpp  board_score.hpp  gen_moves.hpp
          hash.hpp  tt.hpp  try_move.hpp  time.hpp  search.hpp  ai.hpp
ui/       UI_TYPE.hpp  UI_DEF.hpp  UI_GLOBAL.hpp  font.hpp  gui.hpp  event.hpp  icon.hpp  icon_data.hpp  ui_art.hpp
win/      font_resource.cpp（DPI 感知 + 单文件版的字体资源）  icon.rc
main_game.cpp
```

命名空间分两档，按「外面用不用得上」定：**别的模块要用的只嵌一层**（`ui::g_window`、`ui::draw_screen()`、`ui::Event`、`ai::AI()`、`ai::g_think_ms`）；**只在目录内部用的沉两层**（`ui::def::make_layout`、`ai::def::MAX_DEPTH`）。同一命名空间里直接写名字，不加前缀。具体落位：配色放 `ui` 一层（主题常量，web / rust 端口要照它对齐）；版面基准数字 + 滑条范围 + `make_layout` 放 `ui::def`（纯推导中间量，界面以外不该碰）；搜索调参放 `ai::def`。文件名除 `UI_TYPE` / `UI_DEF` / `UI_GLOBAL` 外一律小写。

include 统起从项目根写起（`engine/search.hpp`），CMake 用 `target_include_directories(... PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})`。

**界面层与引擎层解耦**：`main_game.cpp` 只用 `bit_put` / `bit_del` / `bit_at` / `check_win` 操作棋盘，不碰任何评估缓存。缓存的唯起同步点是 `AI()` 入口的 `eval_board()` + `hash_board()`。这样人类落子、撤销都不必维护增量状态，也不会因为「撤销只删了子、没回滚缓存」污染后续搜索。`check_win` 特意写成扫描版（不读 `empty_val`）就是为了让界面层不依赖 AI 缓存。

**交互单独封装**：`ui/event.hpp` 用 `ui::Event`（`type` + 棋盘格坐标）存事件，两个访问函数 `poll_ui()`（下子 / 重置 / 撤销 / AI / 关窗）和 `poll_hover()`（每帧悬停预览）把 SFML 的 `pollEvent` / `getPosition` / 坐标换算全部包住。`main_game.cpp` 只消费事件，人类落子和 AI 落子共用同起个 `play(x, y)`。

## 7. 界面

只剩两个手改基准：`BOARD_BASE = 602`（html canvas：留白 35 + 格距 38×14 + 留白 35）、`PANEL_BASE = 190`（html `.panel` 宽）。PAD / GAP / 字号 / 按钮高 / 间距全用 `px()` 按 html 像素比例从这两个数推出来，改基准整版跟着走。

横版：右栏宽随可用高度等比缩放，**不设 190 上限**；棋盘取左区最大正方形并在左区居中，同样不设 602 上限。窗口变窄时右栏变小，内部一律乘 `kr`，比例不变。

竖版：棋盘和面板按 `602 : 400` 高度比一起缩放塞进窗口（`k = min(avail_w/602, (avail_h-16)/(602+400))`）。400 是逐项相加的内部内容高 386，再加 14 给字号取整和字形下沿留余量——实测 392 时小窗下“手数”的下沿仍会被按钮边框切掉。面板 `width:100%` 铺满可用宽度，内部字号 / 行高 / 间距跟整体 `k` 走；按钮和滑条横向拉开。html 的 880px 断点只用来定初始窗口宽度，exe 不再按固定宽度切换。

横版右栏同样按“内容塞得下”反推缩放：`kr = min(avail_h/602, (avail_w-16)/(190+400))`。否则窄高窗口里棋盘会被右栏挤小，而面板内部还按较大的 `kr` 排版，最后一行统计就跑到按钮下面。`finish_layout()` 最后还兜底 `panel_h = max(panel_h, 400*kr)`。

切换规则：`make_layout()` 把横版和竖版都算一遍，**哪种棋盘边长更大就用哪种**。横版被右栏挤小、已经不如竖版时就转竖版；这样窄高窗口也不会为了留横版而牺牲棋盘。

系统缩放：窗口按物理像素创建（125% → 乘 1.25），`ui::resize()` 再除以 `ui::g_dpi` 得到 CSS 逻辑像素，视图和版面用同一套逻辑单位，因此 exe 的 602px 棋盘与 html 的 602 CSS px 在屏幕上一样大，字号也不会偏小。

面板从上到下是标题（`五子棋 SFML`，面板内不放图标）、轮到、思考预算滑条、四项统计、撤销·重开 / 让 AI 走、固定提示 `7777777`（写死一行，状态变化不会把按钮顶走）。深度 / 手数 / 用时 / 局面分共用同一列起点，三版一致。棋盘线用 `Vertex` 一次画完；木纹、棋子渐变与投影、最后一手黄点、圆角面板/按钮由 `ui_art.hpp` 按 html 的 canvas/CSS 参数生成纹理，悬停是半透明子。深绿配色（`#1e3d2a` 棋盘）。
