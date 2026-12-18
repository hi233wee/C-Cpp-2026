# 架构与实现

引擎核心（位棋盘、评估、搜索、置换表）由作者实现并决策，AI 辅助诊断与等价性验证。界面相关内容全部在 [UI/](UI/README.md)（界面代码实现与实测由 AI 辅助），本文只讲引擎与分层。

## 1. 位棋盘

```
board[色][行]   // ui64 board[2][15]，每行低 15 位有效
```

一行 15 格正好放进一个 64 位字，取子、落子、删除、找空格全是单次位运算。候选点生成时「只留空格」是一次按位取反与或运算，不逐格判断。

## 2. 增量维护的五组缓存

五组都在 engine/ai_global.hpp 的 ai 命名空间里（core/GLOBAL.hpp 只留位棋盘和走子，不沾评估）：

| 数组 | 维度 | 含义 |
|---|---|---|
| point_levels | [225][4] | 每个已有子在 4 个方向上的棋型等级 |
| empty_levels | [2][225][4] | 每个空点假想落黑/白后各方向的等级 |
| point_val | [225] | point_levels 查组合分表的结果 |
| empty_val | [2][225] | empty_levels 查组合分表的结果 |
| board_val | [2] | 双方总分，即 Σ point_val |

落一子只需重算它 4 条线上 ±4 范围内的点。update_line 对一条线一次扫出两套 17 格窗口，内点直接查九格窗口表，一次循环同时更新两色。

空点分两套的原因：同一个空点，黑落和白落的意义不同，等级与组合分也不同。这让胜负判断能直接读 empty_val[me][place] ≥ S_5。

## 3. 撤销栈

搜索树里「落子—递归—撤销」反复执行，各步开销必须对称。do_move 在改缓存前先把旧值压进 UndoRec 栈，undo_move 逆序弹栈还原，回溯时无需重算窗口。

```
UndoRec{ place, d, kind, lv, v }
UNDO_DEPTH = MAX_DEPTH + 7 = 84 层
UNDO_MAX   = 84 × 64 = 5376 条
```

undo_base[depth] 记录每层进入时的栈顶，undo_move 只弹到该位置，保证层间不串。

## 4. 局面评估

### 4.1 九格窗口表

每个点的方向等级 = 以该点为中心的 9 格窗口查表结果，中心格恒按己方算，其余 8 格各 2 位（0 空 / 1 己 / 2 敌或界外），跳过中心拼成 16 位下标。

g_enlevel 是 65536 项（64 KB）的表，表值 = 窗口内 4 个 6 格窗口 enlevel_calc 的最大值，已穷举证明等于「所有含中心 6 格窗口 max」。

表是运行期初始化的（65536 × 4 次判型，实测约 0.2 ms，只做一次），不是 constexpr：2～3 百万步会超 MSVC / clang 默认的 1048576 步上限（C2131）。改运行期对搜索零开销。

等级序：

```
LV_NONE → LV_JJO2 → LV_JO2 → LV_CO2 → LV_S3 → LV_JO3 → LV_CO3 → LV_S4 → LV_O4 → LV_5
```

四个方向的等级组成 4 元组，查 g_combo（10000 项编译期表）得到该点总分，能识别双活三、四三等组合。

### 4.2 权重常量

engine/ai_def.hpp 里 19 个组合分常量按棋型强弱排开：

| 棋型 | 值 | 棋型 | 值 |
|---|---:|---|---:|
| S_5 | 77,777,777,777 | S_O3S3 | 37,777 |
| S_O4 / S_S4S4 | 7,777,777,777 | S_O3O2 | 17,777 |
| S_S4O3 | 77,777,777 | S_CO3 | 17,777 |
| S_O3O3 | 7,777,777 | S_JO3 | 12,777 |
| S_S4S3 | 1,777,777 | S_S3S3 | 1,777 |
| S_S4O2 | 777,777 | S_S3O2 | 1,277 |
| S_S4 | 177,777 | S_S3 | 777 |
| | | S_O2O2 | 177 |
| | | S_CO2 | 37 |
| | | S_JJO2 | 7 |

排序用 MINE_W = 1.0、OPP_W = 0.9：同一落点，我方成型价值略高于破坏对方。

## 5. 搜索

### 5.1 Negamax + PVS

```
n = gen_moves(me, depth + i8log2(depth), list)
if (n <= 0) { return board_val[me] - board_val[me^1]; }
```

根搜索在 root.hpp 的 root()（迭代加深 + 根节点胜负早返 + 根层表手优先），递归在 search.hpp 的 negamax()：gen_moves 后走 put_first（查置换表表手），主循环用 search_move()（拆出的单手法：胜负早返、PVS 空窗、落子/撤销、更新最优）。第一手全窗口，之后零窗口试探，超出再补搜。

超时处理：over_time() 在 negamax 入口每 1024 节点查一次真实时钟，命中后本节点按静态估值返回；被打断的这层不完整，**不写置换表**，避免污染下一轮迭代。

搜索参数封装进 Node 结构体（alpha/beta/tt/list/bigger/pvs/cut），随递归传引用，避免十几个形参来回搬。

### 5.2 迭代加深

```
for (d = 2; d <= MAX_DEPTH; d += 2)
```

只搜偶数深度——奇数层几乎全是「我方落子」节点，收益低代价高。时间到即中断，保留上一轮完整结果。

### 5.3 Zobrist 置换表

| 项 | 实现 |
|---|---|
| 键 | 每个 (色, 格) 一个 64 位随机数，g_key 随落子异或 |
| 结构 | 2 路 bucket：1<<18 条目分成 1<<17 个 bucket × 2 槽 |
| 条目 | TTEntry{ key, score, mx, my, depth(ui8), flag } |
| 查找 | tt_probe 扫 bucket 两槽找同 key |
| 写入 | tt_store 空槽直写、同 key 不覆盖更深的、都满换 depth 较浅的 |

置换表跨手保留（2026-12-17 起不清表），加入窄 QS 后同一步分数更可比。tt_clear 这步在 timer_start 之前，和 eval_board / hash_board / 根节点 gen_moves 都不占搜索预算。清与不清实测各有胜负、差异在噪声内（见历史对局数据）。

### 5.4 候选生成与排序

行掩码圈出「距已有子列差 ≤2 且行差 ≤2」的点：每行先算本行所有子的 ±2 列掩码，再 OR 到上下 5 行。

按落点分数用单趟插入排序维护 top-limit：小 limit 下每次位移只有个位数元素、L1 命中，比选择排序和分治都快（实验数据见 02-optimizations.md）。

当前口径：根节点候选池一次生成到 MAX_DEPTH，每层迭代取 d + i8log2(d) 手；子节点取 depth + i8log2(depth)。

## 6. 分层

```
src/main_game.cpp            唯一编译单元
src/core/    TYPE.hpp  DEF.hpp  GLOBAL.hpp
src/engine/  AI_OPEN.hpp  root.hpp  ai_def.hpp  ai_global.hpp
             point_score.hpp  board_score.hpp  gen_moves.hpp  hash.hpp  tt.hpp
             try_move.hpp  time.hpp  search.hpp  qs.hpp
src/ui/      UI_OPEN.hpp  FONT_EMBED.hpp  gui.hpp  ui.hpp  layout.hpp  art.hpp
             ui_type.hpp  ui_def.hpp  ui_global.hpp  font.hpp  event.hpp
             icon.hpp  icon_data.hpp  font_data.hpp(生成)
tools/       构建工具与图标资源
platform/web/       api.cpp（WASM 入口）+ 模板 + 产物
platform/android/   套壳工程
platform/build/     构建中间目录（忽略）
```

命名空间按「谁用」分四层：

| 命名空间 | 用途 |
|---|---|
| app | 只有主程序用（不能叫 main，会和入口函数重名） |
| ui | 只有界面用 |
| ai | 只有引擎用 |
| core | 主程序 / AI / UI 任意两方共用（TYPE / DEF / GLOBAL） |

AI_OPEN.hpp 和 UI_OPEN.hpp 只放 app 命名空间的转发函数，主程序只调用这些壳，不直接碰 ui:: / ai::。条件编译、字体内嵌、窗口/DPI 初始化全收在 UI_OPEN.hpp，main_game.cpp 里一个条件编译都没有。

include 一律从 src/ 写起（如 engine/search.hpp、ui/gui.hpp），编译时 include 根是 src。

共享状态：棋盘与走子操作放 core/GLOBAL.hpp；g_think_ms 由界面滑条写、引擎读；g_last_depth/score/ms 由引擎写、界面读。这些都放全局，所以 ui/ui.hpp 不 include 任何 engine/ 头。

界面层与引擎层解耦：main_game.cpp 只用位操作棋盘，不碰任何评估缓存。缓存的唯一同步点是 root() 入口的 eval_board() + hash_board()。check_win 特意写成扫描版（不读 empty_val），网页入口也能复用。

界面细节（版面、缩放、DPI、网格线/星位）见 [UI/](UI/README.md)。
