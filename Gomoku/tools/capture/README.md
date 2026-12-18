# tools/capture · 界面截图

| 脚本 | 用途 |
|---|---|
| capture_ui.ps1 | Windows exe（SFML）截图：CopyFromScreen 截客户区，窗口放 (0,0) 并按工作区钳制高度，无鼠标交互 |
| capture_web.mjs | Web/WASM 截图：Node CDP，空盘多档 + 落子造残局（Node 22+，无需 npm） |

## 用法

```bash
powershell -ExecutionPolicy Bypass -File tools/capture/capture_ui.ps1 -Exe release/Gomoku.win64.exe -W 930 -H 638 -Out shot.png
node tools/capture/capture_web.mjs --html release/Gomoku.web.html --out shots --size 930,720 --name web
node tools/capture/capture_web.mjs --html release/Gomoku.web.html --out shots --size 1000,700 --name mid --moves "6,7 6,6 5,6 5,5"
```

两个脚本都是参数化的（不依赖脚本所在目录），输出路径由 -Out / --out 指定。截图结果见 docs/UI/images/。
