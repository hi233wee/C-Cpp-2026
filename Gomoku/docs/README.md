# docs · 文档索引

本目录记录程序现状。按"结构/表现/构建"分文件，界面内容单独放 UI/，历史数据放 history/，HTML 版放 html/。

## 现状文档

| 文件 | 讲什么 | 关键内容 |
|---|---|---|
| [01-architecture.md](01-architecture.md) | 结构 | 位棋盘、五组缓存、九格窗口表、搜索、命名空间分层 |
| [02-optimizations.md](02-optimizations.md) | 表现 | 候选生成与排序、负收益清单、九格表/行掩码/2 路 TT |
| [03-performance.md](03-performance.md) | 表现 | 搜索速度、热点、QS 时间税（2026-12-18 重测） |
| [04-open-issues.md](04-open-issues.md) | 表现 | 棋力短板、性能瓶颈、工程遗留 |
| [05-build-release.md](05-build-release.md) | 构建 | 四平台构建、发布流程、环境坑 |

## 子目录

| 目录 | 内容 | 索引 |
|---|---|---|
| [UI/](UI/README.md) | 当前界面记录：版面缩放、DPI、网格线/星位对齐、截图 | UI/README.md |
| [history/](history/README.md) | 历史数据、更新修复记录、对局数据 | history/README.md |
| html/ | 全文版 HTML + 分文件版 HTML（结构与本目录同构） | html/full.html |

## 读到某类内容时去哪

- 想看界面怎么排版、怎么缩放、截图长什么样 → UI/
- 想看某个 bug 怎么修的、某次改动的前因后果、历史对局数据 → history/
- 想看网页版文档 → html/

每个子目录都有自己的 README.md 作索引。
