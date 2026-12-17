# 开发历程与踩坑记录

> 本文由 AI 辅助整理；界面、构建、对局与历史验证数据的来源见 README 的「AI 参与范围」。

## 1. 时间线

| 时间 | 阶段 | 关键变化 |
|---|---|---|
| 11-05 | 纯界面 | `GUI.hpp` / `TEXT.hpp` / `main_game.cpp`，无 AI |
| 11-22 | 辅助工具 | PIL 从截图识别棋盘（`read_board.py`） |
| 11-25 | 数组棋盘 + 逐格候选 | `ui8 board[15][15]`，`near_stone` 扫 5×5，每候选实时 `eval_point` |
| 11-29 | 增量缓存 | `g_levels` / `g_point_val` + `update_point`；`undo_move` 扣分 + 重算 |
| 12-02 | 位棋盘 | `ui64 board[2][15]` + 位掩码候选 |
| 12-04 | QS / VCF 实验 | `lab/`，独立目录，未并入主程序 |
| 12-04 | 撤销快照 | `UndoRec` 引入，`try_move` 528 → 3218 B |
| 12-05 | VCF 再试 | `lab2`，`USE_VCF` 宏；清表对照 `big/clr` vs `big/keep` |
| 12-06 | `gen_moves` 全套 | `gm/vA`～`vX`，12 组候选 / 排序变体 |
| 12-06 | 工程化 | 目录分组、警告清零、多平台发布 |
| 12-07 | 三端统一 | 交互对齐、图标重做、单文件 exe、状态卡 |
| 12-10 | 撤销缓存 bug | `board_val` 漂移查出并修复；QS 重做；全部对局数据重测 |
| 12-15 | 底层重构 | 九格窗口表（运行期建表）、`update_line` 单循环、`gen_cand` 行掩码、TT 2 路 bucket；700 ms 均深 +0.53 层，32 局计分 42.2% |
| 12-15 晚 | 结构整理与回归 | `ai.hpp` → `root.hpp`、`search_move` 拆出；对某网上算法 700 ms 24 局 45.8%（clean 基线 47.9%） |
| 12-17 | 窄 QS 合入主线 | `qs.hpp` 改 `QS_Node`，`depth == 1` 进 QS；`gen_moves` 返回 `MoveMsg`；头文件显式 include；清 TT 改 `false` |
| 12-17 晚 | 新旧 QS 与某网上算法六档对照 | 固定 7 层时新旧 QS 基本打平，短预算差距来自延伸层数；对某网上算法六档合计 45-63-0，执黑 41-15 / 执白 4-48 |

## 2. 评估体系的三个阶段

1. **逐格现算（11-25）**：25 格邻域判断 + 每个候选两次 `eval_point`，选择排序取 top-limit。瓶颈在候选筛选和重复评估。
2. **增量缓存（11-29）**：落子后只重算受影响的 4 条线，`undo_move` 扣分 + 清等级 + 重算。空点值当时还没进缓存，`gen_moves` 仍实时算两次 `eval_point`；后来才有 `empty_val[2][225]`。
3. **撤销快照（12-04）**：`undo_move` 从「重算」改成「弹栈还原」，快照覆盖 `update_point` 会改动的所有位置（±4），且必须和 `update_line` 用同一套 `line_span` 边界。`try_move` 变大但撤销更快。

## 3. 置换表清 vs 不清

对照版只在 `opp.cpp` 差一行（换局时是否 `memset(g_tt, ...)`），`tt_clear()` 移到对局驱动层。

- 12-10 修复 `point_val` 后随机开局 60 局：**清 30 : 29 保留（1 和）**，差异在噪声内；网上算法 2 同预算反而是不清表 9:3 更好。详见 [04-validation.md](04-validation.md) 3。

当时保留清表，理由不是胜率而是**分数可比性**：不清表时同一步内候选分数可能来自不同轮迭代，取最大值不是同一把尺子。2026-12-17 主线改为不清表（`g_clear_tt_each_move = false`），理由是加入窄 QS 后同一步分数更可比。

## 4. QS / VCF 实验（12-04～12-05，未合并）

老实验在独立目录，用 `USE_QS` / `USE_VCF` 宏开关。结果作废——老 `gen_level_moves` 漏了虚拟落子，测的「QS」不是 QS；修好后的重做见第 9 节，VCF 另有三个致命 bug 且没合并。

老实验三个 bug：

1. **吃子**：`ui64 bits = cand[y];` 没滤已占格，`bit_del` 把两色都清掉（黑 3 白 2 → 黑 3 白 0）。
2. **VCF 假必胜**：缺「对手已有成五点」前置检查。
3. **段错误**：`constexpr i16 QTT_SIZE = 1 << 16;` 溢出成 0，越界写入。

## 5. 其他的坑

- **TT 表手不能硬插候选**：候选来自 5 格掩码，TT 里的过期表手可能在掩码范围外，破坏排序假设。当时每步开头 `tt_clear()`，表手必定来自本步，才改成硬插 `nd.list[0] = nd.tt;`；12-17 不清表后要留意这条假设，现有 `put_first` 只在表手仍为空点时才插。
- **时间型搜索让对局不可比**：777 ms 下迭代层数受机器抖动影响，同一局面两次落子不同。优化前后必须同一预算。
- **微基准会骗人**：`gen_moves` 单局面重复 5 万次测出「快 10%」，放进真实搜索慢 45%/节点。必须在完整引擎跑固定树。
- **代理环境变量**：`http_proxy` / `https_proxy` 大小写并存时 MSBuild 报 MSB6001，跑 cmake / msbuild 前清掉。

## 6. 当前状态

- 评估缓存：撤销快照版，等级走 64 KB 九格窗口表（运行期建表）；置换表：跨手保留（12-17 起不清表），2 路 bucket；`gen_moves`：行掩码 + 单趟插排。
- QS / VCF：12-17 窄 QS 已合入主线（`engine/qs.hpp`，`depth == 1` 进），收益未证实；VCF 仍未合并。
- 对网上算法（12-10 修复后 12 局/对手随机）：11:1 / 7:4:1（算法 2 清表，777 ms 同预算）/ 9:3（不清表）/ 9:3 / 12:0。

## 7. 2026-12-07：三端交互与图标

网页 / APK 去掉落子后和重开 / 换边后的自动应手，三端统一为「点棋盘落子 → 点『让 AI 走』触发引擎」；滑条保留。图标从单张 xxxhdpi 改成 `android/make_icon.py` 生成 mdpi～xxxhdpi 五档，造型取程序内真实棋盘，APK 37 → 70 KB。

## 8. 2026-12-07 下午：单文件 exe 与界面统一

- 静态链接 SFML + 字体 RCDATA 进 exe，x64 / x86 双击即玩，约 16 MB（字体占大头）。
- 桌面配色改成网页深绿 `#1e3d2a` / 格线 `#55946b` / 侧栏 `#101d16` / 强调 `#4fd08a`。
- 底部滑条 100～7000 ms（默认 700），`root()` 读运行时 `g_think_ms`；12-10 上限改到 77000。
- 三端状态卡统一显示深度 / 局面分 / 用时 / 手数；网页新增 `gomoku_score_lo/hi` 把 i64 拆两个 32 位传 JS。
- 字体从楷体换黑体；中文统一走 `U8()` 包装（SFML 3 的 `sf::String(const char*)` 按 ANSI 解释）。
- 终局提示改成棋盘中央卡片；网页交互与桌面对齐；图标去掉外圈黑框。

## 9. 2026-12-10：撤销缓存 bug 与 QS 重做

**bug**：空点分本身没问题（42 局面 × 最多 450 组合，四项检查全 0 差异），但 `eval_board()` 只重算有子的点。界面 `undo()` / `reset()` 只动棋盘，空点留旧 `point_val`；下次 `do_move` 落回时 `board_val[me] -= point_val[place]` 减的是残留值，`undo_move` 不还账，整局单向漂移。同一局面白方 1000 ms：无残留 4,495,019，有残留 **-3,264,981**，正好解释「白搜出必输、黑没搜出必赢，几手过后又都没有」。修法：`eval_board()` 同时清 `point_val[p] = 0`。

**重测**：三方 limit / 70% 筛选的开关在重构里删掉了，按 HEAD 原始实现恢复到临时副本 `.workbuddy/tmp/limit_lab/`（带修复、保留单趟插排），写独立测试程序重测，**没有改工程文件**。结果：三方 limit 模式3=27 / 模式1=26 / 模式2=19（满分 48）；70% 筛选 46:1（1 和）；TT 清 30:29（1 和）；先手 46:13；网上算法 11:1 / 7:4:1 / 9:3 / 9:3 / 12:0。详见 [04-validation.md](04-validation.md) 3。

**QS 重做**：新实现读 `empty_val` / `empty_levels` 缓存，统一 `INF - ply`，补上活四 / 双眠四直接判赢，候选滤掉已占格，`ply >= 12` 才进、`ply < MAX_DEPTH` 兜栈。正确性 600 组全同、6 个杀棋判定全对。700 ms A/B 为 11:12（1 和），3 秒为 9:15（0 和），高预算下更差，不合入。

**QS 加速实验**（用户提出 hash 去重 / 成 4-5 点递推）：QS 专用 TT 快 48% 且不碰主搜索；空点强制手位图快 42% 但主搜索慢 14%；改成「进 QS 全盘扫初始化」后，因每个叶节点都是一次进入，反而慢 32%。正确性全过（位图 122,700 点 0 不符，`quiet` 分数逐行一致），但改不了 3 秒 9:15 的结论，未合入。详见 [02-optimizations.md](02-optimizations.md) 7。

**其他**：`gen_moves` 恢复单趟插排（去掉 `all_score` / `pts` 两趟数组），`g_score_keep_pct` 一并移除。重构中一度把 4 个文件的 `using namespace ai;` 误写成 `using namespace ai` + `{`，正确是 `namespace ai {`。`THINK_MAX = 77000` 塞进 `ui16` 溢出成 11464，已把 `THINK_MAX` / `g_think_ms` / `timer_start` / 滑条 `v` / 网页端 cast 一起改成 `ui32`。

## 10. 2026-12-15：九格窗口表、行掩码、2 路 TT

用户提的方向：「`update_line` 里每个点的方向 level 就是覆盖它的 6 格窗口的最大 level，那能不能存一张九格窗口表，一次查表直接返回最大值？」顺着把评估底层的几处一起改了。

**进源码的改动**

- `point_score.hpp`：`g_enlevel` 从 4096 项（6 格，带 `k` 偏移）改成 **65536 项（64 KB）九格窗口表**：中心不占位，其余 8 格各 2 bit，表值 = 4 个 6 格窗口 `enlevel_calc` 的最大值。`enlevel(const ui8* window)` 只剩一个参数。`enlevel_calc` 的判型规则没动。
- `board_score.hpp`：`update_line` 删掉「内点重置 LV_NONE + 12 个 6 格窗口取 max」两段，改成单循环 `enlevel(windows0/1 + p + 4)`（窗口 `p-4..p+4`），两色同时更新。
- `gen_moves.hpp`：`gen_cand` 改成按行算掩码（`occ | occ<<1 | occ<<2 | occ>>1 | occ>>2` 再 `& LOW15`）后 OR 到上下 5 行；`g_mask5` 删除。
- `tt.hpp`：单槽 → **2 路 bucket**（`TTB_WAYS = 2`、`TTB_SIZE = TTE_SIZE / TTB_WAYS`、`tt_bucket = &g_tt[(key >> 1) & (TTB_SIZE - 1)]`）；`TTEntry` 重排为 `key, score, mx, my, depth(ui8), flag`；`tt_store` 空槽直写 / 同 key 不覆盖更深 / 满了换浅的。`root.hpp`、`search.hpp` 的聚合初始化顺序跟着改。
- **表改运行期初始化**：`inline EnlevelTable g_enlevel;`，构造函数里 65536×4 次 `enlevel_calc`（实测 0.2 ms），`enlevel()` 去掉 `constexpr` 留 `inline`。原因：`constexpr` 版要 2~3 百万步，MSVC 19.52 与 clang/em++ 默认步数上限都是 1,048,576（g++ 33.5M 能过）；MSVC 报 `C2131` + note「超过 1048576 (/constexpr:steps<NUMBER>) 的步骤限制」，em++ 报 `constexpr evaluation hit maximum step limit`。用 `/constexpr:steps3000000` 或 `-fconstexpr-steps=4000000` 也能过，但要改 vcxproj / CMake / build.bat / build.sh 四处，不如改运行期。

**中途踩的坑**

- 表构造三处手误：右半格取位写成 `idx >> (i << 1)`（应为 `(i-1)<<1`，w[5..8] 在 bit8..15）；4 窗口循环写成 `enlevel_calc(w)` 少加 `+ i` 且 `v[idx]` 没用 `best`；循环上限 `<= UI16_MAX` 且变量是 `ui16` → 永远成立、死循环（constexpr 步数爆）。修完后 `chk` 表 0/65536 错，静态估值与 clean 300/300 逐位一致。
- `tt_store` 里把 `e->depth` 写成 `e[i].depth`（`e` 是指针，`i=1` 时读的是下一个 bucket 的槽，最后一个 bucket 越出数组）；`mi` 初值取 `MAX_DEPTH + 1` 才保证 `victim` 一定被赋值。

**验证与测数**

- 理论：59049 × 10 中心 + 边界 531441 穷举 0 mismatch；600 局面 7200 条差分状态哈希逐行相同；`audit_self` 400/900/200 0 mismatch；plain alpha-beta 218/218 分一致。
- 速度：`update_line` 占 AI 周期 52.7% → 30.7%（单次 552.6 → 212.9 cycles，2.6×）；`update_point` 691 → 193 ns（3.6×）；`do_move+undo` 1134 → 535 ns（2.1×）；`gen_cand` 96 → 45 ns，`gen_moves` −7.4% cycles；15 局面 700 ms 均深 12.13 → 12.67（+0.53），节点 ×1.56。
- 棋力：A/B（700 ms，seed 20261214，同开局双色）clean vs `w9` 24 局 39.6%、vs `gc` 16 局 50.0%、vs `w9gc` 16 局 34.4%、**vs 当前源码 32 局 17/12/3 = 42.2%（均深 16.20 → 17.42）**。不显著（SE ±8.8pp）。更快更深已证，更强未证。
- 负收益尝试：`depth==1` 加宽（34.4%）、时间预测提前停（50%）、根窄筛 TSS（0%）、①②③④ 组合矩阵（最高 52.1%）、候选宽度手打表 6 张（全部 ≤ 34.4%）——数据见 [02-optimizations.md](02-optimizations.md) 9.5。

**当前整机 vs clean 的结构**：`w9 + gc + 2 路 TT`；A/B 偏负不显著的原因还没有定论，下一步方向回到降节点数（VCF / LMR）。

**QS 在新引擎上重测**（晚间，`vars/v_qs`）：正确性全过（`qs_scan` 840 组 0 不符、`quiet` 9 组 12 断言全 PASS、`audit_self` 0 mismatch），但深度税仍在：700 ms 总节点 1.55×（QS 占 81.6%）、均深 −1.37、24 局 A/B **29.2%**；3000 ms 16 局 37.5%（均深 −2.02）。与 12-10 结论一致，**不合入**。详见 [06-open-issues.md](06-open-issues.md) 1.2。组合分表复核：10^4 组合单调性 0 违例，18 档排序与理论一致（[06-open-issues.md](06-open-issues.md) 1.5）。

## 11. 2026-12-15 晚：搜索结构整理与对某网上算法对局

**结构整理**：`ai.hpp` → `root.hpp`、`AI()` → `root()`；`search_move(nd, x, y)` 从 `negamax()` 主循环拆出（`AI_check_win` 早返 → 子窗口 → PVS 空窗/补搜 → `do_move` / `undo_move` → 更新 `best/alpha/bigger/cut`）；`put_first()` 独立成表手优先函数（深度够时 TT_EXACT 直接返回、LOWER/UPPER 收窄窗口，否则先搜表手并置 `nd.pvs = true`）；`over_time()` 挪到 `negamax()` 入口（`gen_moves` 之前）做静态估值早返；`tt_store()` 改为按槽指针挑最浅槽。整理后 3 个固定局面输出与整理前 `cur6` 逐项一致（见 [04-validation.md](04-validation.md) 3.9）。

**对某网上算法（700 ms，24 局，同开局双色）**：当前源码 10 胜 12 负 2 和 = 45.8%（执黑 7-4-1，执白 3-8-1）；clean 基线 11 胜 12 负 1 和 = 47.9%（执黑 7-5，执白 4-7-1）；两者误差内持平，执白都明显弱于执黑。多预算（每档 10 局）：0.1 s 3 胜 7 负（30.0%，均深 16.65）、3 s 2 胜 8 负（20.0%，均深 20.29）、7 s 1 胜 9 负（10.0%，均深 21.98），三档执白 0 胜（见 [04-validation.md](04-validation.md) 3.9）。

## 12. 2026-12-17：窄 QS 合入与对某网上算法六档对局

前面 12-04 / 12-10 / 12-15 的 QS 实验都没有合入（`06-open-issues.md` 1.2 是当时的历史结论）。12-17 换了实现路线：不再给每个叶子重新扫棋型，而是复用 `empty_val` 与 `gen_cand`，只在 `depth == 1` 进一个很窄的 QS：`QS_Node` 保存 `alpha / beta / me / ply / base / list`，沿成五、对手唯一成五点必挡、以及 `empty_val[me] >= S_S4` 的冲四 / 活四 / 双活三延伸，其余节点用 stand-pat。`root()` 改由 `gen_moves` 的 `MoveMsg.win / lose` 做早返，去掉 `n == 1` 的提前返回；`g_clear_tt_each_move` 改为 `false`。

合入时修了三处实际错误：`qs_score` 里把全局 `me` 当成 `nd.me`；从 `negamax` 进 QS 时窗口取了负且误传 `me ^ 1`；相对 `ply` 丢了主搜索基准，导致 QS 胜局分与主线 `INF - ply` 不同尺度。头文件全部改显式 include，29 个头逐个自包含编译通过，`enlevel` / `qs_depth` 补 `inline`。

新旧 QS A/B（21:28 改公式前）：0.1 s 旧版 58.9%（28 局）、0.7 s 旧版 53.6%（14 局）、7 s 新版 4-2（6 局）。把新版 QS 深度固定 7 层后，0.1 s 旧版 51.8%、0.7 s 50.0%；界断言、固定局面分数对比（187 局仅 ±1 败局分差）、败局分 +1 隔离实验都排除后，短预算差距来自 QS 延伸层数随 `d` 增长（静态取量推迟 2～4 层），不是寻址或结构体引用。21:28 改成 `qs_depth = max(7, d >> 1)` 后没有再对旧版 QS 做 A/B。

当晚按用户要求对某网上算法六档真跑：0.1 / 0.7 / 3 / 7 s 各 24 局，17 / 37 s 各 6 局；合计用户 45-63-0（41.7%），执黑 41-15、执白 4-48。详见 [04-validation.md](04-validation.md) 3.10 / 3.11。
