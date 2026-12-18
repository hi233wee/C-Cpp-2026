# tools · 构建、验证与文档工具

按用途分五组，每组一个子目录，一处用途只保留一份。对局/匹配工具不属于本项目，不在此列。

| 子目录 | 用途 |
|---|---|
| [build/](build/README.md) | 构建与发布：WASM、单文件 exe、APK、打包、一键 release |
| [asset/](asset/README.md) | 资源生成：字体子集/字体头、三平台图标 |
| [bench/](bench/README.md) | 搜索性能压测（自包含可复现） |
| [capture/](capture/README.md) | 界面截图：Windows exe 与 Web/WASM |
| [docs/](docs/README.md) | md → HTML 文档生成 |

## 常用一行命令

```bash
python tools/bench/bench.py                                   # 性能压测
python tools/docs/md2html_all.py                              # 重新生成全部 HTML 文档
powershell -ExecutionPolicy Bypass -File tools/capture/capture_ui.ps1 -Exe release/Gomoku.win64.exe -W 930 -H 638 -Out shot.png
node tools/capture/capture_web.mjs --html release/Gomoku.web.html --out shots --size 930,720 --name web
```

构建类命令见 [build/README.md](build/README.md)，资源类见 [asset/README.md](asset/README.md)。
