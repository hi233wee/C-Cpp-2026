# 构建与发布

跨平台构建流程（CMake / VS 工程、单文件 exe、WASM、APK 手动打包链、release.ps1）由 AI 辅助搭建与调试。

## 1. 目录约定

```
src/main_game.cpp       唯一编译单元
src/core/ engine/ ui/   源码（header-only，include 根就是 src/）
tools/                  构建工具与图标资源
platform/web/           网页版（api.cpp + 模板 + 产物）
platform/android/       安卓套壳工程
platform/build/         构建中间目录（忽略）
release/                发布成品（本地生成，不进版本库）
docs/                   本套文档
```

release/ 成品不进版本库（2026-12-13 起），二进制只走 GitHub Release。全局忽略 exe/dll/obj/tlog/pdb 等，整目录忽略 platform/build/、platform/web/dist、platform/web/*.html、platform/android/build、platform/android/assets/index.html。

字体与脚本口径：tools/asset/msyh.ttf（2.96 MB）是构建依赖必须入库；根 .gitignore 无 ttf/ttc/otf 规则；tools/asset/make_font_subset.py 非构建必需已单独忽略；src/ui/font_data.hpp（单文件版字体数组）构建时现生成、已忽略。

## 2. 桌面版

| 方式 | 命令 / 操作 | 产物 |
|---|---|---|
| Visual Studio | 打开 Gomoku.slnx，Release x64（或 Win32），Ctrl+Shift+B | 按配置输出到 platform/build/vs/ |
| CMake | cmake -S . -B build -G "Visual Studio 18 2026" -A x64，再 cmake --build build --config Release | 自动拷 SFML DLL 与 msyh.ttf 到输出目录 |
| cl.exe | 设 INCLUDE/LIB 后直编 src/main_game.cpp，链 sfml-graphics/window/system.lib | 无 CMake 时用 |

CMake 按指针宽度自动选 SFML：64 位用 D:/Program Files/SFML-3.1.0，32 位用 .workbuddy/tools/sfml-3.1.0-x86。

Gomoku.slnx 把解决方案的 Release x64 映射到工程的 SingleFile 配置，所以下拉选 Release x64 出来的就是单文件版；想切回普通动态版，在 vcxproj 里选 Release，或删掉 .slnx 里那条 BuildType 映射。

### 单文件 exe

两件事分开看：

| | 开关 | 作用 |
|---|---|---|
| 字体内嵌 | src/ui/FONT_EMBED.hpp（宏 GOMOKU_FONT_EMBED） | 把雅黑子集编进 exe，运行时不找同目录 msyh.ttf |
| 真单文件 | SFML_STATIC + sfml-*-s.lib + /SUBSYSTEM:WINDOWS | exe 自带全部依赖 |

字体内嵌不等于单文件 exe：前者只解决字体，后者还要静态链接 SFML。

命令行产出 release/（发布用）：

```
tools\build\build_single.ps1              # x64 → release\Gomoku.win64.exe
tools\build\build_single.ps1 -Arch x86    # x86 → release\Gomoku.win32.exe
```

要点：/DSFML_STATIC + 静态库才能不带 DLL；/MD 与官方预编译库一致（改 /MT 报 LNK2038）；额外依赖 advapi32.lib（SFML 手柄枚举用注册表 API）；/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup 保留 main() 但不弹控制台。exe 约 8 MB（3 MB 雅黑子集 + 静态 SFML）。校验真单文件：exe 里搜不到 sfml-graphics-3.dll 这类字符串。

## 3. 网页版（WASM）

引擎入口 platform/web/api.cpp 只 include 引擎头、不碰 SFML，导出 C 接口：

| 函数 | 作用 |
|---|---|
| gomoku_set_board | 从 225 格重建棋盘并重算缓存 |
| gomoku_ai | 搜索一手，返回主搜索深度 |
| gomoku_last_x/y/depth | 上一步结果 |
| gomoku_score_lo/hi | 根分值高低 32 位分开传（JS 拼回整数） |
| gomoku_win | 落子后判胜（扫描版，不依赖缓存） |
| gomoku_stone_count | 已落子数，判和 |

构建：em++ api.cpp -O3 -std=c++20 -I../../src，加 -sMODULARIZE=1 -sSINGLE_FILE=1 -sALLOW_MEMORY_GROWTH=1 及导出函数，再跑 tools/build/pack.py。pack.py 一次产出三份：platform/web/Gomoku-Web.html（单文件，file:// 双击即玩）、index.html（外链版）、pwa/index.html（加 manifest/service worker/图标）。注意 -sSINGLE_FILE=1 把 wasm 以原始字节串内联，不是 base64。

界面细节见 [UI/](UI/README.md)。

## 4. 安卓版（APK）

WebView 套壳，加载 file:///android_asset/index.html，不用 Gradle / AndroidX。手动链路：aapt2 compile → link → javac → d8 → 追加 dex + assets → zipalign → apksigner。

tools/build/build_apk.ps1 一键完成，需要 Android SDK（.workbuddy/tools/android-sdk，platforms;android-35 + build-tools;35.0.0）与 JDK 21。两个坑：系统默认禁止执行 ps1，先做进程级 Bypass；脚本里 Python 写绝对路径（直接写 python 会被 Microsoft Store 别名劫持）。构建前先把最新 HTML 同步到 platform/android/assets/index.html。

图标由 tools/asset/make_icon_android.py 用标准库手写 PNG，产出 mdpi～xxxhdpi 五档 ic_launcher.png，造型取程序内真实棋盘（深绿底、格线、一黑一白棋子，4× 超采样）。Windows 端 make_icon_win.py 复用同一画法，产出 tools/asset/icon.ico（文件图标）和 src/ui/icon_data.hpp（运行时窗口图标）。改配色或造型后重跑图标脚本再重建即可。

## 5. 环境坑

| 坑 | 解法 |
|---|---|
| http_proxy / https_proxy 大小写并存让 MSBuild 崩（MSB6001） | 跑 cmake / msbuild 前清代理变量 |
| 源码 UTF-8 无 BOM，中文注释被本地代码页误读 | 编译加 /utf-8 |

## 6. 发布目录

release/ 是本地产物目录，不进版本库。tools\build\release.ps1 -Tag v1.0 一条命令完成构建、打包、上传（只构建不发布就 tools\build\release.ps1）。

```
release/
├── Gomoku.web.html    单文件网页版
├── Gomoku.win64.exe   x64 自包含
├── Gomoku.win32.exe   x86 自包含
├── gomoku.apk
├── Gomoku.zip         四个成品打成一包（平铺）
├── Gomoku.win64.zip / Gomoku.win32.zip / Gomoku.web.zip / gomoku.apk.zip
```

更新发布的完整顺序：改源码跑固定局面回归 → 出两份 exe → 重编 WASM 并打包复制 → 同步 HTML 到 APK assets 并重建 → 验证 APK 内嵌页面与单文件 HTML 逐字节一致 → 重打五个 zip → 跑版面验证与 DPI 回归（见 UI/）。

只改 exe 的轮次（如只动 src/ui/）可只重打 win64/win32/Gomoku.zip 三个包——web 与 APK 用另一条编译链（api.cpp 只依赖 core + engine），重打只会改 zip 时间戳。

## 7. 2026-12-17 窄 QS 合入后的 release 重建

本轮 src/engine/ 与 platform/web/api.cpp 都变了，按 §6 完整顺序重跑（不上传）：x64/x86 单文件 exe → WASM 单文件 HTML → 同步 APK assets 重建 → 重打五个 zip。构建成功。

| 产物 | 字节 | SHA-256 |
|---|---:|---|
| Gomoku.win64.exe | 8 089 088 | eb586f8239faba1e363288120c57e040733fdf74feef62cba09790bf7e94136b |
| Gomoku.win32.exe | 7 203 328 | 229180fa44b7c337f99c6c0f60199ec9a14c4c4d2d015168529c6a67ca2ce435 |
| Gomoku.web.html | 158 463 | 3558491fdf90b89812fe008b8a6325f3d62d656e95a15a04be98055aecd24e9a |
| gomoku.apk | 70 504 | 36f0e1d800ef46f57ff0c6fd34a5b2a369cdfc62a57d6b1f9a65f722155a586c |
| Gomoku.zip | 6 232 536 | aaab52116df1616560d4e7bedcbe61405107daf04279a0fe20644855d4f3cc1f |

复验：两个 exe 的 PE machine 为 0x8664 / 0x014c；APK 内 assets/index.html 与单文件 HTML 逐字节相同；apksigner 报 v2/v3 签名有效。本轮没改 UI 版面代码，未重跑版面与 DPI 回归。
