# 开发历程与踩坑记录

按时间倒推，记录评估缓存的三次演进、置换表清不清的对照实验、QS/VCF 实验，以及一路上踩过的坑。

## 1. 时间线

| 时间 | 阶段 | 关键变化 |
|---|---|---|
| 11-05 | 纯界面 | 只有 `GUI.hpp` / `TEXT.hpp` / `main_game.cpp`，没有 AI |
| 11-22 | 辅助工具 | 用 PIL 从截图识别棋盘（`read_board.py`），读对手棋谱 |
| **11-25** | **数组棋盘 + 逐格候选** | `ui8 board[15][15]`，`near_stone` 扫 5×5，每候选实时 `eval_point`，`try_move.hpp` 为空 |
| **11-29 16:45** | **增量缓存** | `g_levels` / `g_point_val` 缓存 + `update_point`；`undo_move` 扣分 + 清等级 + 重算 |
| 11-29 21:55 | 修正版 | `bak_fixed`，`board_score` 3020 → 2983 B |
| 12-02 21:25 | 版本对比 | `three`（v1/v2/v3）、`a4`（v3/v4）、`six2` 对局比对 |
| **12-02 21:26** | **位棋盘** | `three/v3` 换成 `ui64 board[2][15]` + 位掩码候选 |
| **12-04 17:00～19:00** | **QS / VCF 实验** | `lab/`，独立实验，**没有并入主程序** |
| 12-04 21:00 | 估值校验 | `chkval` |
| **12-04 23:57** | **撤销快照** | `chk2`，`UndoRec` 引入，`try_move` 528 → 3218 B |
| 12-05 10:28 | VCF 再试 | `lab2`，`USE_VCF` 宏 + 根节点 1/10 时间预算 |
| 12-05 | 多版本对照 | `chk3` / `chk4` / `labA`～`labO` |
| **12-05 17:58** | **清表对照** | `big/clr` vs `big/keep`，差异只在 `opp.cpp` 一行 |
| 12-05 18:31 | 对网上算法 | `versus/`，4 个网上算法各跑 4 局 |
| 12-06 | `gen_moves` 全套 | `gm/vA`～`vX`，12 组候选/排序变体 |
| 12-06 22:17 | 重构前快照 | `gomoku-backup-20261206` |
| 12-06 晚 | 工程化 | 目录分组、`EVENT.hpp`、警告清零、多平台发布 |
| 12-07 | 文档 | 本套 docs |

## 2. 评估体系的三个阶段

这是整个项目最核心的一次架构变化，从「每个候选现算」走到「增量缓存 + 撤销快照」。

### 2.1 数组棋盘 + 逐格筛候选（11-25 及更早）

最早那一版还没有位棋盘，棋盘是二维数组 `ui8 board[15][15]`，候选点靠逐格检查周围有没有子：

```cpp
template <cui16 SIZE>
inline bool near_stone(ui8 (&board)[SIZE][SIZE], i16 x, i16 y, i16 r = 2)
{
    for (i16 dy = -r; dy <= r; ++dy)
        for (i16 dx = -r; dx <= r; ++dx)
        {
            i16 nx = x + dx, ny = y + dy;
            if (nx >= 0 && nx < SIZE && ny >= 0 && ny < SIZE && board[ny][nx]) return true;
        }
    return false;
}
```

每个候选点还要实时算两次 `eval_point`（我方一次、对方一次），没有 level / val 缓存：

```cpp
i64 mine = eval_point<SIZE>(board, x, y, me);
i64 opp  = eval_point<SIZE>(board, x, y, me == 1 ? 2 : 1);
```

筛完用选择排序取前 limit。`try_move.hpp` 是空文件——落子和撤销都不更新任何缓存。

**那句注释的来历**：`eval_board` 里留着一句「家人们不好了, 这里出问题了, 后加的点不会更新前面的点分」。那是试增量方案时发现的问题标记——先落子再扫，先前算过的点不会因为新落子而重算。当时只标了注释、代码没改，后来才真正把 `update_point` 放进去。

**这一版的瓶颈**：候选筛选是 225 格 × 5×5 邻域判断，加上每个候选两次 `eval_point`（每次扫 4 个方向），节点一多就顶不住。

### 2.2 增量缓存 + 落子更新（11-29）

11-29 这一版引入 `g_levels` / `g_point_val` 缓存和 `update_point`，落子后只重算受影响的 4 条线（棋盘这时还是二维数组，位棋盘要到 12-02 才换）：

```cpp
template <cui16 SIZE>
inline void do_move(ui8 (&board)[SIZE][SIZE], i16 x, i16 y, ui8 me)
{
    board[y][x] = me;
    g_key ^= g_z[me - 1][y * SIZE + x];
    update_point<SIZE>(board, x, y);
}

template <cui16 SIZE>
inline void undo_move(ui8(&board)[SIZE][SIZE], i16 x, i16 y, ui8 me)
{
    ui16 place = x + y * SIZE;
    g_board_val[me] -= g_point_val[place];
    g_point_val[place] = 0;
    for (ui8 d = 0; d < 4; ++d) { g_levels[d][place] = LV_NONE; }

    board[y][x] = 0;
    g_key ^= g_z[me - 1][y * SIZE + x];
    update_point<SIZE>(board, x, y);    // 不会更新空的点
}
```

**空点这时候还没进缓存**：`gen_moves` 里对每个候选点仍然实时算一次 `eval_point`（我方、对方各一次），因为 `empty_val` 预计算表还不存在。`undo_move` 重算只能恢复有子点，注释里那句「不会更新空的点」说的就是这件事——空点分数每次用的时候现算，所以不影响正确性，只是每个候选都要付两次 `eval_point` 的开销。

后来才把空点值预先算进 `empty_val[2][225]`，`gen_moves` 直接读缓存、`update_point` 负责维护，也就是现在的形态。

另一个隐患：`undo_move` 里先把 `g_point_val[place]` 清零再重算，如果重算逻辑有遗漏，分数会永久丢失。

### 2.3 撤销快照（12-04 23:57）

12-04 这一版把 `undo_move` 从「重算」改成「弹栈还原」，是性能上的关键一跳：

```cpp
struct UndoRec
{
    ui16 place = 0;
    ui8  d = 0;
    ui8  kind = 0;      // 0 黑子 point_* / 1 白子 point_* / 2,3 空点 empty_*(0/1)
    Level lv = LV_NONE;
    i64  v = 0;
};
constexpr ui16 UNDO_MAX   = AI_DEPTH * 64;
```

`do_move` 在改动缓存**之前**先做快照：

```cpp
undo_base[undo_depth++] = undo_top;     // 记下本层的起点

for (ui8 d = 0; d < 4; ++d)             // 先快照（此时棋盘还是落子前的样子）
{
    i16 lo = -4, hi = 4;
    line_span(lo, hi, x, y, dx, dy);

    for (i16 p = lo; p <= hi; ++p)
    {
        if (p == 0) { continue; }       // 落子点自己不用快照（撤销时直接清）

        switch (bit_at(nx, ny))
        {
        case 0: undo_stack[undo_top++] = { place, d, 0, point_levels[place][d], point_val[place] }; break;
        case 1: undo_stack[undo_top++] = { place, d, 1, point_levels[place][d], point_val[place] }; break;
        default:
            undo_stack[undo_top++] = { place, d, 2, empty_levels[0][place][d], empty_val[0][place] };
            undo_stack[undo_top++] = { place, d, 3, empty_levels[1][place][d], empty_val[1][place] };
            break;
        }
    }
}
```

`undo_move` 只弹栈：

```cpp
ui16 base = undo_base[--undo_depth];    // 弹回本层起点
while (undo_top > base)
{
    --undo_top;
    const UndoRec& r = undo_stack[undo_top];
    switch (r.kind) { /* 按 kind 把 lv / v 写回去 */ }
}
```

**关键约束**：快照必须覆盖 `update_point` 会改动的**全部**位置。`update_point` 只改 ±4 内的点，所以快照也只扫 ±4；而 `update_line` 必须和 `do_move` 快照时用同一套 `line_span` 边界规则（`do_move` 先执行，它是基准），否则会漏算或者越界。

**收益**：`try_move.hpp` 从 528 B 涨到 3218 B，但 `undo_move` 从「4 条线 × 9 点重算」降到「按栈还原」，`do_move` 多付的快照成本远小于撤销省下的重算。

## 3. 置换表清 vs 不清

### 3.1 对照实验的设置

对照用的两个版本**除 `opp.cpp` 一行外完全相同**：

```cpp
// big/clr/opp.cpp
undo_top = 0; undo_depth = 0;
memset(g_tt, 0, sizeof(g_tt));     // 清表
/* 不清表 */

// big/keep/opp.cpp
undo_top = 0; undo_depth = 0;
/* 不清表 */
```

注意 `AI()` 里的 `tt_clear()` 被移到了对局驱动层，这样同一份引擎能跑两种策略。

### 3.2 对网上一些五子棋算法的结果

对局驱动里 `w` 是我方胜、`l` 是我方负。四个对照引擎都是网上公开的五子棋算法实现，各跑 4 局（我方执黑 2 局、执白 2 局）。

2026-12-05 首测：

| 对手 | 旧表-清 | 旧表-不清 | 新表-清 | 新表-不清 |
|---|---|---|---|---|
| 网上算法 1 | 4:0 | 4:0 | — | — |
| 网上算法 2 | 4:0 | 3:1 | 4:0 | 4:0 |
| 网上算法 3 | 4:0 | 4:0 | 4:0 | 4:0 |
| 网上算法 4 | 3:1 | 2:2 | 2:2 | 2:2 |

2026-12-07 用当前程序重测（每手 777 ms）：

| 对手 | 我胜 | 我负 |
|---|---:|---:|
| 网上算法 1 | 4 | 0 |
| 网上算法 2 | 4 | 0 |
| 网上算法 3 | 4 | 0 |
| 网上算法 4 | 3 | 1 |

**结论：清与不清的胜负几乎完全一致**，当年那点差异（网上算法 2 旧表 3:1）在 4 局样本里属噪声。对前三个算法全胜，对算法 4 现在是 3:1。

### 3.3 自我对弈的结果

2026-12-07 重测，固定 (7,7) 开局、双方各 777 ms、两套独立引擎实例轮流执黑，共 60 局：

| 结果 | 局数 |
|---|---|
| A（清表）胜 | 30 |
| B（保留）胜 | 30 |
| 平 | 0 |

**完全打平**，而且 60 局全部由执黑方获胜（A 执黑 30:0、A 执白 0:30）——先手优势完全盖过了清表与否的差异。

2026-12-05 那轮曾测到 18:10 对 15:12，看起来清表略好；再测就翻了过来。两轮合起来：**各有胜负，差异在噪声内**。

### 3.4 当前选择

保留清表，理由不是胜率，而是**分数可比性**：根节点每个候选手的分数，一部分来自上一步遗留的深层条目、一部分来自本步的新搜索，取最大值时不是同一把尺子。清表后同一步内所有分数都来自同一轮迭代，比较才自洽。

`AI.hpp` 里那句注释「现在是清和不清有时好有时坏, 神了」就是这段历史的残留。

## 4. QS / VCF 实验

实验在独立目录里做，**没有改动 Gomoku 工程里的任何文件**，也**没有合并进当前程序**——现在跑的这版就是没有 QS / VCF 的。

### 4.1 做了什么

| 文件 | 内容 |
|---|---|
| `threat.hpp` | `five_at` / `gen_level_moves` / `threat_search`（静止搜索 + 防守） |
| `vcf.hpp` | `vcf` / `vcf_find`（连续冲四） |
| `gen_moves.hpp` 副本 | 抽出 `gen_cand` 供两者复用 |
| `search.hpp` 副本 | 叶子接 `threat_search`（`USE_QS`） |
| `AI.hpp` 副本 | 根节点先 VCF（`USE_VCF`），`depth <= 2` 试 VCF（`USE_VCF_IN_SEARCH`） |

### 4.2 结果

70 步封顶、每手 777 ms：

| 对阵 | 局数 | 结果 |
|---|---|---|
| base vs QS（只搜进攻） | 2 | 1:1 |
| base vs QS（加防守） | 2 | 1:1 |
| base vs VCF（修 bug 前） | 2 | **0:2** |
| base vs VCF（修 bug 后） | 2 | 1:1 |
| base vs QS+VCF | 2 | 1:0（平 1） |
| QS vs QS+VCF | 2 | 0:2 |
| base vs QS2TT | 4 | 2:2 |
| **QS2TT vs 网上算法 4** | **12** | **1:8（平 3）** |

**结论：QS / VCF 对同级对手完全中性，对更强的对手也没有帮助。**

### 4.3 为什么 QS 没收益

1. **评估太贵**：`gen_moves` 里评估占 87%（21.6 / 24.7 µs），叶子多干活就少搜一层。
2. **QS 自己也不便宜**：每个 QS 节点要跑 3 次 `gen_level_moves`（每次扫全部候选 × 4 方向）。
3. **样本噪声极大**：同一开局两次能跑出完全不同的局（一次我方执黑 27 手胜，一次对方执白 68 手胜）。原因是时间型搜索——777 ms 内迭代层数受机器抖动影响，同一局面不同落子，整盘分叉。

### 4.4 三个 bug（都在新写的实验代码里）

**一、搜索会吃子（最严重）**

```cpp
ui64 bits = cand[y];                                  // 错
ui64 bits = cand[y] & ~(board[0][y] | board[1][y]);   // 对
```

候选没过滤已有子 → `do_move` 落在已有子的格子上 → `undo_move` 里的 `bit_del` 把**两种颜色都清掉**。实测初始黑 3 白 2，搜索后变成黑 3 白 0。

**二、VCF 假必胜**

缺「对手已经有成五点」的前置检查，算出根本不成立的胜。修法：

```cpp
if (gen_level_moves(me ^ 1, LV_5, of, olf) > 0) { return false; }
```

**三、段错误**

```cpp
constexpr i16 QTT_SIZE = 1 << 16;   // 65536 塞进 i16 → 溢出成 0
```

表长 0 → `k & (0 - 1)` 越界写入 → 一局都跑不完。改成 `int` + 14 位后正常。

## 5. 其他的坑

### 5.1 TT 表手不能硬插进候选

当时留了明确注释：

```cpp
for (i16 i = 0; i < n; ++i)
{
    if (list[i].x == entry->mx && list[i].y == entry->my)
    {
        for (; i > 0; --i) { std::swap(list[i], list[i - 1]); }   // 已在候选里：换到最前
        return;
    }
}
// 不在候选里 (过期的表手): 什么都不做, 绝不能硬插进来
```

原因：候选列表来自 5 格掩码，只包含「离已有子足够近」的点。TT 里的表手可能来自别处，硬插会塞进一个掩码范围外的点，破坏排序假设。

当前代码又改成硬插了，但注释补上了前提：

```cpp
nd.list[0] = nd.tt;     // 硬插要配合清 TT
```

因为每步开头 `tt_clear()`，表手必定来自本步，不会是过期的。

### 5.2 时间型搜索让对局结果不可比

777 ms 预算下，迭代加深的层数受机器抖动影响。同一局面两次跑出完全不同的落子，整盘分叉。所以**优化前后的对局数据必须同一时间预算**，否则不可比。

### 5.3 微基准会骗人

`gen_moves` 这类热函数，单局面重复 5 万次（全热、分支全预测）测出来的「快 10%」，放进真实搜索里可能慢 45%/节点。必须在完整引擎里跑固定树才算数。

### 5.4 代理环境变量会让 MSBuild 崩

`http_proxy` / `https_proxy` 大小写并存时，MSBuild 报 MSB6001「字典关键字 HTTPS_PROXY 已添加」。跑 cmake / msbuild 前必须清掉。

## 6. 当前状态

- 评估缓存：撤销快照版（12-04 的架构沿用至今）
- 置换表：每步清表
- QS / VCF：实验后放弃，实验代码没有合并进工程
- `gen_moves`：掩码 + 插入排序（12-06 定的）
- 对网上一些五子棋算法：2026-12-09 当前引擎 12 局/对手随机开局重测 —— 11:1 / 6:5:1（算法 2 同预算 777ms）/ 10:2 / 12:0；旧 4 局固定开局数据已作废，见 [04-validation.md](04-validation.md) 3.3

## 7. 2026-12-07：三端交互对齐 + 图标重做

**交互**。网页和 APK 之前是「落子后 60 ms 自动让 AI 应手」，而桌面版必须点右侧栏的「让 AI 走」。三端节奏不一致，观感也像 AI 抢着下。现在网页/APK 去掉了两处自动应手（落子后、重开/换边后），统一成：

1. 点棋盘落子；
2. 点「让 AI 走」触发引擎；
3. 网页/APK 额外的思考预算滑条（100～7000 ms）保留，用来调引擎的搜索时间。

**图标**。原来只有一张 `mipmap-xxxhdpi/ic_launcher.png`，低密度机器会拉伸发虚。新增 `android/make_icon.py`（纯标准库、手写 PNG、4× 超采样），一次生成 mdpi～xxxhdpi 五档；造型直接取程序内部真实棋盘的样子——深绿棋盘底 `#1e3d2a`、格线 `#55946b`、一黑一白两枚带高光棋子，和网页/桌面里看到的棋盘一致。APK 体积从 37 KB 增到 70 KB，主要就是五档图标的开销。

## 8. 2026-12-07 下午：单文件 exe + 三端界面统一

**单文件 exe**。之前发布要带 3 个 SFML DLL 和 11.8 MB 字体文件，现在改成静态链接（`/DSFML_STATIC` + `sfml-*-s.lib` + `/MD`）并把字体用 RCDATA 塞进 exe，x64 / x86 各出一份，双击即玩。代价是 exe 涨到约 16 MB（字体占大头）。

**配色统一**。桌面版原来是木色棋盘，和网页/APK 的深绿完全是两套。现在统一到网页调色板：棋盘 `#1e3d2a`、格线 `#55946b`、侧栏 `#101d16`、强调色 `#4fd08a`。

**时间滑条**。桌面版底部加滑条（100–7000 ms，默认 700），`AI()` 里改成读运行时变量 `g_think_ms`，不再是编译期常量。

**状态卡**。三端都显示 **深度 / 局面分 / 用时 / 手数**（顺序固定，用时是 AI 单步耗时，单位 ms）。桌面版最初放在侧栏底部，后来改成和网页一样的面板版面：棋盘 + 右侧面板（轮到 / 滑条 / 状态四项 / 按钮），滑条和数值不再抢位置。网页侧新增 `gomoku_score_lo/hi` 导出，把 i64 根分值拆成两个 32 位传给 JS。

**字体**。桌面版原来嵌的是楷体（simkai.ttf），和网页的 Segoe UI / 微软雅黑不是一个风格；换成黑体（simhei.ttf），字形更接近网页。顺带修了中文不显示的问题：SFML 3 的 sf::String(const char*) 按 ANSI 解释，中文必须显式 sf::String::fromUtf8，工程里统一走 U8() 包装。

**终局提示**。从左上角小字改成棋盘中央的卡片（压暗遮罩 + 居中大字 + 强调色描边）。

**网页交互与桌面对齐**。去掉「我执黑白」按钮和落子后的自动应手：现在点棋盘就是落子（两色都能点），AI 只在你点「让 AI 走」时出手；按钮布局改成「撤销 / 重开」一行、「让 AI 走」独占一行。

**图标**。去掉外圈黑框，改成满幅棋盘：格线延伸到画布边缘并向外渐隐，五档密度一起重生成。
