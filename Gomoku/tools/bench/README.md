# bench · 搜索性能压测

自包含、可复现的搜索性能压测工具。`bench.py` 一条命令完成全部流程：

1. 复制项目 src/ 到临时目录
2. 给引擎打**纯计数探针**补丁（不碰搜索逻辑）
3. 编译 header-only 的 perf_cli.cpp（g++ / clang++，无需 SFML）
4. 每个局面单独起进程（彻底隔离置换表与缓存），分别跑 700 ms / 定深 12 / 定深 14，QS 开与关各一套
5. 结果写入 perf/data/bench_results.json，自动清理临时目录

## 探针补丁说明

只加计数器，不改任何搜索行为：

| 文件 | 改动 |
|---|---|
| engine/ai_def.hpp | 加 g_perf_max_depth（定深上限开关，默认 MAX_DEPTH） |
| engine/gen_moves.hpp | 加 dbg_gen_nodes，gen_moves 入口自增 |
| engine/qs.hpp | 加 dbg_qs_nodes，qs_score 入口自增 |
| engine/time.hpp | 加 dbg_nodes，over_time 入口自增 |
| engine/root.hpp | 迭代加深上限 MAX_DEPTH → g_perf_max_depth |
| engine/search.hpp（仅 QS 关版） | depth==1 叶节点从 qs_score 改为静态评估 |

补丁只作用于临时副本，绝不修改项目 src/。

## 文件

- bench.py — 主程序（补丁 + 编译 + 运行 + 汇总）
- perf/perf_cli.cpp — 压测 CLI（stdin 读局面，输出 选点/深度/分数/耗时/节点数）
- perf/data/positions.txt — 20 个测试局面（每行 "n x1 y1 ..."）
- perf/data/bench_results.json — 最近一次结果

## 用法

```bash
python tools/bench/bench.py                      # 自动探测编译器
python tools/bench/bench.py --compiler g++       # 指定编译器
python tools/bench/bench.py --keep               # 保留临时目录供检查
```

注：节点数/深度与编译器无关（纯整数运算），稳定可复现；绝对耗时受编译器优化与机器负载影响，仅供相对比较。
