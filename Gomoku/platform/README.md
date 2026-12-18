# platform · 各平台产物与源码

按平台组织。注意区分**源文件**（需手改、进版本库）与**生成产物**（由 tools/ 脚本现做，不手改）。

| 平台 | 源文件 | 生成产物（不手改） | 构建脚本 |
|---|---|---|---|
| web | web/index.template.html、web/api.cpp | web/dist/gomoku_single.js（WASM 中间产物）、index.html、Gomoku-Web.html、pwa/index.html、pwa/icon-192/512.png（图标脚本生成） | tools/build/build.bat / build.sh / pack.py、tools/asset/make_icons.py |
| android | android/AndroidManifest.xml、android/src/com/example/gomoku/MainActivity.java | android/assets/index.html（从 web 单文件复制）、res/mipmap-*/ic_launcher.png（图标脚本生成）、*.apk | tools/build/build_apk.ps1 / pack_apk.py、tools/asset/make_icon_android.py |
| build/ | — | Windows 原生构建的中间产物（.obj/.res/.exe/.tlog，见下） | tools/build/build_single.ps1、Gomoku.slnx |

## 关系说明

- web/index.template.html 是模板（含占位符），pack.py 把 dist/gomoku_single.js 拼进去生成 index.html（外链调试版）与 Gomoku-Web.html（单文件版）。
- pwa/index.html 是 Gomoku-Web.html 套 PWA 壳（manifest + service worker），同样由 pack.py 生成。
- android/assets/index.html 与 Gomoku-Web.html 内容相同（构建时复制），是 WebView 加载的页面。
- 这些 html 体积相近是因为同源生成，不是冗余副本，请勿删除。
- build/ 是 Windows 原生构建的中间产物目录（不进版本库）：dyn_x64/ 动态链接版，single_x64/ 与 single_x86/ 单文件版，tmp/sf、tmp/sf32 静态 SFML，vs/ 是 VS 工程的 obj 与输出。WASM 的中间产物不在这里，在 web/dist/gomoku_single.js。
- release/ 是最终发布目录（四平台产物 win64 / win32 / web / apk，加五个 zip），不进版本库。

平台图标与字体的生成脚本与源文件在 tools/asset/（见 tools/asset/README.md）。
