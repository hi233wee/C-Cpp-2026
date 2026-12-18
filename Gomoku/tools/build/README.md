# tools/build · 构建与发布

四平台产物的构建脚本。`release.ps1` 一键串起全部。

| 脚本 | 用途 |
|---|---|
| build.bat / build.sh | 构建 WASM 引擎并打包单文件 HTML（Windows cmd / Git Bash 各一份） |
| build_single.ps1 | 单文件 exe：静态链接 SFML + 字体内嵌（-Arch x86 出 32 位） |
| build_apk.ps1 | 手动构建 APK（SDK build-tools + JDK，不依赖 Gradle） |
| pack.py | 从 index.template.html + dist/gomoku_single.js 拼出三份 HTML 产物 |
| pack_apk.py | 把 classes.dex 与 assets/index.html 追加进 APK 骨架 |
| make_zips.py | 把 release/ 成品打成五个平铺 zip |
| release.ps1 | 一键：构建四平台 → 打 zip → 可选上传 GitHub Release |

## 用法

```bash
tools\build\build_single.ps1                    # x64 → release\Gomoku.win64.exe
tools\build\build_single.ps1 -Arch x86           # x86 → release\Gomoku.win32.exe
tools\build\build.bat                            # Web（需 EMSDK）
tools\build\release.ps1                          # 构建 + 打 zip
tools\build\release.ps1 -Tag v1.0                # 再上传 Release
```

字体源文件在 ../asset/msyh.ttf，图标源在 ../asset/。脚本用 `Split-Path -Parent (Split-Path -Parent $PSScriptRoot)` 定位项目根，移动脚本前请留意。
