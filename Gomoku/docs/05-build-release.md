# 构建与发布

本项目的跨平台构建流程（CMake / VS 工程、单文件 exe 打包、WASM 打包脚本、APK 手动打包链、`release.ps1` 发布脚本）均由 **AI 辅助**搭建与调试。

## 1. 目录约定

源码、构建脚本与发布成品分开：

```
Gomoku/
├── src/main_game.cpp       唯一编译单元
├── src/core/ src/engine/ src/ui/   源码（header-only，include 根就是 src/）
├── tools/                  全部构建工具（cpp / py / ps1 / sh / bat）与图标资源
├── platform/web/           网页版（引擎 C 接口 api.cpp + 模板 + 产物）
├── platform/android/       安卓套壳工程
├── platform/build/         构建中间目录（VS obj、单文件 exe 的 obj，全部忽略）
├── release/                发布成品（本地生成，不进版本库）
├── docs/                   本套文档
└── CMakeLists.txt  Gomoku.vcxproj
```

`release/` 里的成品**不进版本库**（2026-12-13 起）：二进制只走 GitHub Release。规则：

- 全局忽略 `*.exe` / `*.dll` / `*.obj` / `*.tlog` / `*.pdb` 等
- `/Gomoku/release/` 整目录忽略，不再反忽略
- 另屏蔽 `platform/build/`、`platform/web/dist`、`platform/web/*.html`、`platform/android/build`、`platform/android/assets/index.html`

字体与脚本的入库口径（2026-12-11 确认）：

- `tools/msyh.ttf`（2.96 MB）是**构建依赖**，必须入库：`build_single.ps1` / `make_font_header.cpp` / VS 与 CMake 的生成后事件都读它。
- 根 `.gitignore` 与 `Gomoku/.gitignore` 里**没有任何 `*.ttf` / `*.ttc` / `*.otf` 规则**，所以入库后不会被误伤；唯一相邻的 `*.exe` 规则命中的是 `build_single.ps1` 写进 `platform/build/` 的 `make_font_header.exe`，而该目录整目录已忽略，不会漏进来。
- `tools/make_font_subset.py` 依赖 fonttools、不是构建必需，已在根 `.gitignore` 里单独忽略（要改子集时用 `git add -f` 或临时放开这条规则）。
- `src/ui/font_data.hpp`（单文件版的字体数组，由构建生成）在 `Gomoku/.gitignore` 里，每次单文件构建覆盖重写，不影响入库。

## 2. 桌面版

### 2.1 Visual Studio

打开 `Gomoku.slnx`，选 `Release | x64`（或 `Release | Win32`），`Ctrl+Shift+B`。

工程里只有一个普通编译单元 `src/main_game.cpp`（引擎 + 界面）；DPI / 字体内嵌都在头文件里。`tools/icon.rc` 只负责 exe 文件图标；`tools/make_font_header.cpp` 是构建工具，不参与主程序链接。`Debug` / `Release` 四套配置都带生成后事件，把 `tools\msyh.ttf` 拷到 `$(OutDir)`——VS 的调试工作目录就是 `$(OutDir)`，这几套配置从那儿按相对路径读字体。

另有两套 **`SingleFile`** 配置（`x64` / `Win32`）产出真单文件 exe，见 [2.5](#25-字体内嵌与单文件版)。`Gomoku.slnx` 现在把解决方案的 `Release|x64` 映射到工程的 `SingleFile`，所以下拉里选 `Release|x64` 出来的就是单文件版；想切回普通动态版，在 `Gomoku.vcxproj` 里直接选 `Release`，或删掉 `.slnx` 里那条 `<BuildType>` 映射。

### 2.2 CMake

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
```

32 位改 `-A Win32`。CMake 会在构建后自动把 SFML 的 DLL 和 `tools/msyh.ttf` 拷到输出目录。字体必须和 exe 同目录（代码里是相对路径 `"msyh.ttf"`）；要重新生成子集先装 `fonttools`，再跑 `python tools/make_font_subset.py`。

`CMakeLists.txt` 会按指针宽度自动选 SFML：

| 架构 | SFML 路径 |
|---|---|
| 64 位 | `D:/Program Files/SFML-3.1.0` |
| 32 位 | `.workbuddy/tools/sfml-3.1.0-x86` |

### 2.3 直接用 cl.exe（没有 CMake 时）

```powershell
# 环境
$env:INCLUDE = "msvc\include;SDK\ucrt;SDK\um;SDK\shared;SFML\include;项目根\src"
$env:LIB     = "msvc\lib\x64;SDK\ucrt\x64;SDK\um\x64;SFML\lib"

cl /nologo /utf-8 /permissive- /EHsc /O2 /Oi /std:c++20 /MD /DNDEBUG /D_CONSOLE `
   src\main_game.cpp /link sfml-graphics.lib sfml-window.lib sfml-system.lib /SUBSYSTEM:CONSOLE
```

x86 用 `bin\Hostx64\x86\cl.exe` 并把 LIB 换成 `lib\x86` / `SDK\...\x86` / 32 位 SFML。

### 2.4 环境坑

- 本机环境的 `http_proxy` / `https_proxy` 大小写并存会让 MSBuild 崩（MSB6001「字典关键字 HTTPS_PROXY 已添加」）。跑 cmake / msbuild 前先清代理变量。
- `/utf-8` 必须加，源码是 UTF-8 无 BOM，否则按本地代码页误读中文注释。

### 2.5 字体内嵌与单文件版

两件事分开看，别混：

| | 开关 | 做了什么 | 单独用不够 |
|---|---|---|---|
| 字体内嵌 | `src/ui/FONT_EMBED.hpp`（宏 `GOMOKU_FONT_EMBED`） | 把雅黑子集编进 exe，运行时不再找同目录 `msyh.ttf` | SFML 仍按工程配置链接，动态库照样要 DLL |
| 真单文件 | `SFML_STATIC` + `sfml-*-s.lib` + `/SUBSYSTEM:WINDOWS` | exe 自带全部依赖，拷到哪都能双击跑 | —— |

`FONT_EMBED.hpp` 只负责第一行；`main_game.cpp` 里 include 它就嵌字体，注释掉就在运行时读 `msyh.ttf`。**它不等于单文件 exe。**

#### VS

配置下拉选 `SingleFile` + 平台 `x64` / `Win32` → `platform\build\vs\<平台>\SingleFile\Gomoku.exe`。

这套配置 = `SFML_STATIC` + `sfml-graphics-s.lib` / `sfml-window-s.lib` / `sfml-system-s.lib` + `freetype` / `harfbuzz` / `opengl32` / `gdi32` / `user32` / `advapi32` / `winmm`，子系统 `Windows` + `ENTRY:mainCRTStartup`，并用 `ForcedIncludeFiles=ui\FONT_EMBED.hpp` 强制嵌字体。刻意关掉 `SDLCheck`：18 MB 的 `font_data.hpp` 交给 `/analyze` 会长时间卡住甚至爆内存。没有开 `/GL`，构建快、体积略大；要压体积就把这两套配置的 `WholeProgramOptimization` 打开。

`Gomoku.slnx` 里把解决方案的 `Release|x64` 映射到了工程的 `SingleFile`，所以"选 Release 构建"出来的也是单文件版；想恢复普通动态版就删掉那条 `<BuildType>` 映射。

#### 命令行（产出 `release/`，发布用）

```powershell
.\tools\build_single.ps1              # x64 -> release\Gomoku.win64.exe
.\tools\build_single.ps1 -Arch x86    # x86 -> release\Gomoku.win32.exe
```

要点：

- `/DSFML_STATIC` + `sfml-*-s.lib`（静态库）才能不带 DLL；`/MD` 与官方预编译静态库的运行库一致，改成 `/MT` 会报 LNK2038。
- 字体由 `tools/make_font_header.cpp` 读 `tools/msyh.ttf`，生成 `src/ui/font_data.hpp`（`ui::font_data::DATA / SIZE`）；脚本用 `/FI"ui\FONT_EMBED.hpp"` 强制包含，不再传宏。生成的头部体积大，已加入 `.gitignore`，构建时现生成。
- 额外依赖 `advapi32.lib`（SFML 的手柄枚举会用到注册表 API）。
- /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup：保留 main() 但不弹控制台窗口。
- exe 体积约 8 MB，主要是 3 MB 雅黑子集 + 静态 SFML。
- 校验产物是不是真单文件：在 exe 里应当**搜不到** `sfml-graphics-3.dll` / `sfml-window-3.dll` / `sfml-system-3.dll` 这类字符串。

## 3. 网页版（WASM）

引擎入口是 `platform/web/api.cpp`，只 include 引擎头文件、不碰 SFML，导出 C 接口：

| 函数 | 作用 |
|---|---|
| `gomoku_set_board(cells, count)` | 从 225 格重建棋盘并重算缓存 |
| `gomoku_ai(me, think_ms)` | 搜索一手，返回主搜索深度 |
| `gomoku_last_x/y/depth()` | 上一步结果 |
| `gomoku_score_lo/hi()` | 上一步根分值，高低 32 位分开传（JS 拼回整数） |
| `gomoku_win(x, y, me)` | 落子后判胜（扫描版，不依赖缓存） |
| `gomoku_stone_count()` | 已落子数，用于判和 |

### 构建

```bash
# tools/build.bat / tools/build.sh，需 Emscripten；脚本先 cd 到 platform/web/ 再编译
em++ api.cpp -O3 -std=c++20 -I../../src ^
  -sMODULARIZE=1 -sEXPORT_NAME=createGomoku -sSINGLE_FILE=1 -sALLOW_MEMORY_GROWTH=1 ^
  -sEXPORTED_FUNCTIONS=_gomoku_set_board,_gomoku_ai,... ^
  -sEXPORTED_RUNTIME_METHODS=ccall,cwrap,HEAP32,HEAPU8,HEAPU32 ^
  -o dist/gomoku_single.js

python tools/pack.py
```

`pack.py` 一次产出三份：

| 产物 | 说明 |
|---|---|
| `platform/web/Gomoku-Web.html` | 单文件，wasm 已内联，`file://` 双击即玩 |
| `platform/web/index.html` | 外链版，便于调试 |
| `platform/web/pwa/index.html` | 加了 manifest / service worker / 图标 |

**注意**：`-sSINGLE_FILE=1` 把 wasm 以 `binaryDecode('\0asm...')` 的**原始字节串**内联，不是 base64，别按 `data:` URI 去找。

### 界面

深绿配色（棋盘 `#1e3d2a`、强调色 `#4fd08a`），思考预算滑条 `min=0 max=139 step=1`，默认刻度 6（700 ms）；刻度换算为 100～7000 每 100 一档、7000～77000 每 1000 一档，三端一致。

桌面版与网页同一套版面：左边棋盘，右边面板从上到下是「轮到 → AI 思考预算滑条 → 深度 / 局面分 / 用时 / 手数 → 撤销·重开 / 让 AI 走」。状态四项顺序固定，`用时` 是 AI 单步耗时（ms），分值过长会自动缩小字号。

交互与桌面版保持一致：**点棋盘落子，点「让 AI 走」才让引擎应手**；落子后不会自动替对方走棋。棋盘上两色都能点，不需要选边。这样三端（exe / 网页 / APK）的操作节奏完全相同，滑条只是三端各自的思考时间调节。

PWA 四件套：`manifest.webmanifest` / `sw.js` / `icon-192.png` / `icon-512.png`。

## 4. 安卓版（APK）

WebView 套壳，加载 `file:///android_asset/index.html`，不用 Gradle / AndroidX，手动链路：

```
aapt2 compile → aapt2 link → javac → d8 → 追加 dex + assets → zipalign → apksigner
```

`tools/build_apk.ps1` 一键完成，需要：

- Android SDK：`.workbuddy/tools/android-sdk`（platforms;android-35 + build-tools;35.0.0）
- JDK 21：`C:/Program Files/Android/openjdk/jdk-21.0.13.1`

运行：

```powershell
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass -Force
& ".\tools\build_apk.ps1"
```

两个坑：

- 系统默认禁止执行 ps1，必须先做进程级 Bypass。
- 脚本里的 Python 必须写绝对路径，直接写 `python` 会被 Microsoft Store 别名劫持。

**构建前要先把最新 HTML 同步到 `platform/android/assets/index.html`**，否则 APK 里是旧页面。

### 图标

`tools/make_icon_android.py` 只用标准库手写 PNG，一次产出 `mipmap-mdpi`～`mipmap-xxxhdpi` 五档 `ic_launcher.png`。图标直接取程序内部真实棋盘的样子：深绿棋盘底 `#1e3d2a`、格线 `#55946b`、一黑一白两枚带高光的棋子，4× 超采样抗锯齿。

```powershell
python tools/make_icon_android.py
```

改了配色或造型后重跑一次、再执行 `build_apk.ps1` 即可；`aapt2` 会按密度自动选择对应图片。

Windows 端复用同一套画法（`tools/make_icon_win.py` 直接 import `make_icon_android`），产出两个东西：

| 产物 | 用在哪 | 怎么进去 |
|---|---|---|
| `tools/icon.ico` | Explorer 里的 exe 文件图标、任务栏固定图标 | `tools/icon.rc` → `ResourceCompile`（VS）/ `rc`（单文件脚本） |
| `src/ui/icon_data.hpp` | 运行时窗口图标（标题栏、Alt-Tab） | 64×64 PNG 内嵌成 C 数组（单独文件），`ui::apply_icon()` 里 `loadFromMemory` + `setIcon` |
| `src/ui/art.hpp` | exe 界面里的棋子渐变 / 描边 / 投影（棋盘底色与木纹是矢量，不在这） | 不用外部图片，按 html 的 canvas/CSS 参数在启动时生成 128px 棋子纹理；界面内部不放任何图标 |

```text
python tools/make_icon_win.py
```

`.ico` 里 16/24/32/48 存 32 位 BMP（兼容老工具），64/128/256 存 PNG（省体积），整包 52 KB；内嵌的 PNG 只有 4 KB，所以窗口图标不依赖任何外部文件，单文件版也自带。

## 5. 发布目录

`release/` 只是本地产物目录，不进版本库。一条命令完成构建、打包、上传：

```text
tools\release.ps1 -Tag v1.0
```

只构建不发布就 `tools\release.ps1`。

```
release/
├── Gomoku.web.html    单文件网页版（wasm 内联）
├── Gomoku.win64.exe   x64 自包含
├── Gomoku.win32.exe   x86 自包含
├── gomoku.apk
├── Gomoku.zip         四个成品打成一包（平铺，无目录）
├── Gomoku.win64.zip   单文件包，下同
├── Gomoku.win32.zip
├── Gomoku.web.zip
└── gomoku.apk.zip
```

更新发布版本的完整顺序：

1. 改源码，跑固定局面回归（选点必须与基线一致）
2. `tools\build_single.ps1` 与 `tools\build_single.ps1 -Arch x86` 各出一份 exe
3. 重编 WASM，`pack.py` 打包，复制 `Gomoku-Web.html` 到 `release/Gomoku.web.html`
4. 同步 HTML 到 `platform/android/assets/index.html`，重建 APK 放 `release/`
5. 验证 APK 内嵌页面与单文件 HTML 逐字节一致
6. 重打五个 zip（每个只放对应产物，`Gomoku.zip` 放全部四个）

   > 只改 exe 的轮次（例如只动 `src/ui/**`）可以只重打 `Gomoku.win64.zip` / `Gomoku.win32.zip` / `Gomoku.zip` 三个包，`Gomoku.web.zip` 与 `gomoku.apk.zip` 保持原样——`platform/web/**` 与 APK 用的是另一条编译链（`api.cpp` 只依赖 `core` + `engine`），重打只会改 zip 里的时间戳，产物内容不会变。
7. 跑一次版面验证（见 `04-validation.md` 第 7 节）：**比例不变性**（5 档同比例窗口 × `Layout` 全部 f32 字段，比值误差 ≤ 1e-4）+ **930×638 与 html 最大化窗口逐字段 diff = 0**（27 项）。改了 `ui_def.hpp` 的面板常量、`layout.hpp` 的缩放公式、或 html 的 `.panel` / `input[type=range]` / `button` / `.toast` 样式后必须重跑
8. 跑一次 DPI 回归（见 `04-validation.md` 第 6 节）：进程内 harness 发 `WM_DPICHANGED` 应得到 `fails = 0`；再对 `release/` 里刚出的 exe 跑一遍跨进程冒烟（注入本身会被 user32 拒，验的是不崩、窗口还在、能正常退出）。改了 `UI_OPEN.hpp` 的 DPI 相关代码、或升级 SFML 后必须重跑

注意 32 位 exe 与 APK 都在同一轮里重出：`build_single.ps1 -Arch x86` 产出 `release/Gomoku.win32.exe`，`tools/build_apk.ps1` 产出 `release/gomoku.apk`（签名用的是构建目录里自签的 debug keystore，换 `platform/android/build` 被清掉就会重新生成，签名指纹会变）。

## 6. 2026-12-17：窄 QS 合入后的 release 重建

本轮 `src/engine/**` 与 `platform/web/api.cpp` 都变了，按第 5 节的完整顺序重跑 `tools/release.ps1`（不上传 GitHub Release）：x64 / x86 单文件 exe → WASM 单文件 HTML → 同步 APK assets 并重建 APK → 重打五个 zip。调用脚本前需放开进程级脚本权限，并把真实 Python 目录放进 PATH（否则 em++ 会调用到 Windows Store 的 `python` 存根）；构建本身成功。

| 产物 | 字节 | SHA-256 |
|---|---:|---|
| `release/Gomoku.win64.exe` | 8 089 088 | `eb586f8239faba1e363288120c57e040733fdf74feef62cba09790bf7e94136b` |
| `release/Gomoku.win32.exe` | 7 203 328 | `229180fa44b7c337f99c6c0f60199ec9a14c4c4d2d015168529c6a67ca2ce435` |
| `release/Gomoku.web.html` | 158 463 | `3558491fdf90b89812fe008b8a6325f3d62d656e95a15a04be98055aecd24e9a` |
| `release/gomoku.apk` | 70 504 | `36f0e1d800ef46f57ff0c6fd34a5b2a369cdfc62a57d6b1f9a65f722155a586c` |
| `release/Gomoku.zip` | 6 232 536 | `aaab52116df1616560d4e7bedcbe61405107daf04279a0fe20644855d4f3cc1f` |

复验：两个 exe 的 PE machine 分别是 `0x8664` / `0x014c`；APK 内 `assets/index.html` 与 `release/Gomoku.web.html` 逐字节相同（两者 SHA-256 同上表）；`apksigner` 报 v2 / v3 签名有效。构建日志里 em++ 报 binaryen 134 vs expected 133 的 warning、javac 报 `-source 11` 未设系统模块路径的 warning，均未影响产物。本轮没有改 UI 版面代码，未重跑第 7 / 8 节的版面与 DPI 回归。

