# 构建与发布历史记录

按时间保留的 release 重建记录。当前构建流程与产物口径见 [../05-build-release.md](../05-build-release.md)。

## 2026-12-17 窄 QS 合入后的 release 重建

本轮 src/engine/ 与 platform/web/api.cpp 都变了，按当前文档 §6 的完整顺序重跑（不上传）：x64/x86 单文件 exe → WASM 单文件 HTML → 同步 APK assets 重建 → 重打五个 zip。构建成功。

| 产物 | 字节 | SHA-256 |
|---|---:|---|
| Gomoku.win64.exe | 8 089 088 | eb586f8239faba1e363288120c57e040733fdf74feef62cba09790bf7e94136b |
| Gomoku.win32.exe | 7 203 328 | 229180fa44b7c337f99c6c0f60199ec9a14c4c4d2d015168529c6a67ca2ce435 |
| Gomoku.web.html | 158 463 | 3558491fdf90b89812fe008b8a6325f3d62d656e95a15a04be98055aecd24e9a |
| gomoku.apk | 70 504 | 36f0e1d800ef46f57ff0c6fd34a5b2a369cdfc62a57d6b1f9a65f722155a586c |
| Gomoku.zip | 6 232 536 | aaab52116df1616560d4e7bedcbe61405107daf04279a0fe20644855d4f3cc1f |

复验：两个 exe 的 PE machine 为 0x8664 / 0x014c；APK 内 assets/index.html 与单文件 HTML 逐字节相同；apksigner 报 v2/v3 签名有效。本轮没改 UI 版面代码，未重跑版面与 DPI 回归。

## 2026-12-18 源码更新后的 release 重建

src/engine/qs.hpp 与 src/engine/root.hpp 有更新，VS 工程路径和 ps1 编码也一并修好。按当前文档 §6 的完整顺序重跑（不上传），构建成功；em++ 的 binaryen 版本提示（134/133）与 javac 的 -source 11 模块路径警告未影响产物。

| 产物 | 字节 | SHA-256 |
|---|---:|---|
| Gomoku.win64.exe | 8 089 088 | 96a1aa439a52c5c09477deeadb57e7ed06c50f8628c6b088cd0f1f082eb6245e |
| Gomoku.win32.exe | 7 203 328 | 21e1ac8a2ac3ea81036e91f43298fe05984f952a05261b31dfc2b276c26a68ef |
| Gomoku.web.html | 158 497 | ceebcff517da223b225f73f0ddfff4ac9906c4256d9b3d1e5b6b322a8430cdd1 |
| gomoku.apk | 70 504 | e2657cbf988a456a49f5a71b4497d41f04742767957644f45d88dbb49a4c7d44 |
| Gomoku.zip | 6 232 536 | 630486ffdbe76f850446bf15b541c0107ce307c66d6d61d0f9db83a602515ff4 |

复验：两个 exe 的 PE machine 为 0x8664 / 0x014c；APK 内 assets/index.html 与单文件 HTML 逐字节相同；apksigner 报 v2/v3 签名有效；VS 工程 XML 可解析，所有实际文件引用均存在。本轮没改 UI 版面代码，未重跑版面与 DPI 回归。
