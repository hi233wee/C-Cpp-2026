#!/usr/bin/env python3
"""把 index.template.html 和 dist/gomoku_single.js 拼成两个产物：
   Gomoku-Web.html  单文件，wasm 以原始字节串内嵌（-sSINGLE_FILE=1，非 base64），双击即玩（file:// 也能跑）
   index.html       外链版，方便调试
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
WEB = os.path.join(ROOT, 'platform', 'web')
MARK = '<!--ENGINE_JS-->'


def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read()


def write(path, text):
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)
    print('  %-20s %8d bytes' % (os.path.basename(path), os.path.getsize(path)))


def main():
    os.chdir(WEB)

    tpl = read('index.template.html')
    if MARK not in tpl:
        sys.exit('[x] index.template.html 缺少 %s 占位符' % MARK)

    js_path = os.path.join('dist', 'gomoku_single.js')
    if not os.path.exists(js_path):
        sys.exit('[x] 找不到 %s，先跑 build.bat / build.sh' % js_path)

    js = read(js_path)
    # 内联时要防止 JS 里出现 </script> 提前截断标签
    js = js.replace('</script>', r'<\/script>')

    single = tpl.replace(MARK, '<script>\n' + js + '\n</script>')
    write('Gomoku-Web.html', single)
    write('index.html', tpl.replace(MARK, '<script src="dist/gomoku_single.js"></script>'))

    # --- PWA 版：加 manifest / 主题色 / service worker ---
    pwa_head = (
        '  <link rel="manifest" href="manifest.webmanifest">\n'
        '  <meta name="theme-color" content="#1e3d2a">\n'
        '  <meta name="apple-mobile-web-app-capable" content="yes">\n'
        '  <meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">\n'
        '  <link rel="apple-touch-icon" href="icon-192.png">\n'
    )
    pwa_tail = (
        '<script>\n'
        "if ('serviceWorker' in navigator) {\n"
        "  window.addEventListener('load', function () {\n"
        "    navigator.serviceWorker.register('sw.js').catch(function () {});\n"
        '  });\n'
        '}\n'
        '</script>\n'
    )

    pwa = single.replace('</head>', pwa_head + '</head>').replace('</body>', pwa_tail + '</body>')
    os.makedirs(os.path.join(WEB, 'pwa'), exist_ok=True)
    write(os.path.join('pwa', 'index.html'), pwa)


if __name__ == '__main__':
    main()
