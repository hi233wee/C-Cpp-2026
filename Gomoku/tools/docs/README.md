# tools/docs · 文档生成

| 脚本 | 用途 |
|---|---|
| md2html_all.py | 把 docs/ 下全部 md 转成深绿主题 HTML：全文版（内部锚点跳转）+ 分文件版（与 md 同构，含手机适配） |

## 用法

```bash
python tools/docs/md2html_all.py
```

样式固化的 docs/html/style_snippet.html，生成器读它。改动 md 后重跑一次即可同步全文版与分文件版。脚本用三级 dirname 定位项目根，移动前请留意。
