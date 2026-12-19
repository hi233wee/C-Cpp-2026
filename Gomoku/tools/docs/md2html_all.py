# -*- coding: utf-8 -*-
"""把 Gomoku 的 md 文档转成深绿主题 HTML：全文版 + 分文件版。

用法：python tools/md2html_all.py
- 全文版：docs/html/full.html（全部 md 合并，图片内联为相对 pages/images 路径）
- 分文件版：docs/html/pages/ 下，一篇 md 对应一个 html，目录结构与 docs 同构，
  每个 html 带侧栏导航（指向其它文档）+ 本页锚点导航。
样式复用旧的 docs/html/*.html（若存在），否则用内置样式。
"""
import os, re, html as htmlmod

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # Gomoku/
DOCS = os.path.join(ROOT, 'docs')
HTMLDIR = os.path.join(DOCS, 'html')
PAGES = os.path.join(HTMLDIR, 'pages')

# 文档清单：(md 相对 docs 路径, 导航标签, 标题)
DOCLIST = [
    ('README.md',                  '总索引',        'docs 文档索引'),
    ('01-architecture.md',         '01 架构',       '架构与实现'),
    ('02-optimizations.md',        '02 优化',       '优化历程与实验记录'),
    ('03-performance.md',          '03 性能',       '性能实测'),
    ('04-open-issues.md',          '04 未决问题',   '已知问题与后续方向'),
    ('05-build-release.md',        '05 构建发布',   '构建与发布'),
    ('UI/README.md',               'UI 索引',       'UI 文档索引'),
    ('UI/01-layout-scaling.md',    'UI 布局缩放',   '布局与缩放'),
    ('UI/02-dpi.md',               'UI DPI',        '运行时系统 DPI 变化'),
    ('UI/03-grid-star.md',         'UI 网格星位',   '网格线与星位的像素对齐'),
    ('UI/04-screenshots.md',       'UI 截图',       'UI 截图集'),
    ('history/README.md',          '历史索引',      '历史数据索引'),
    ('history/01-timeline.md',     '历史 时间线',   '开发时间线'),
    ('history/02-fixes.md',        '历史 修复',     '更新与修复记录'),
    ('history/03-match-data.md',   '历史 对局数据', '对局数据'),
    ('history/04-build-release.md','历史 构建发布', '构建与发布历史记录'),
    ('history/UI/README.md',       '历史UI 索引',   '历史 UI 索引'),
    ('history/UI/01-ui-evolution.md','历史UI 演进', '界面演进记录'),
]

def get_style():
    # 优先读固化样式片段（docs/html/style_snippet.html）
    p = os.path.join(HTMLDIR, 'style_snippet.html')
    if os.path.exists(p):
        return open(p, encoding='utf-8').read()
    # 回退：复用旧 html 的 <style>
    for name in ['01-architecture.html', 'README.html']:
        p = os.path.join(HTMLDIR, name)
        if os.path.exists(p):
            t = open(p, encoding='utf-8').read()
            if '<style>' in t and '</style>' in t:
                return t[t.index('<style>'):]
    return '<style>body{font-family:"Segoe UI","Microsoft YaHei",sans-serif;background:#0b1610;color:#d3ead9;padding:2em}img{max-width:100%}</style>'

STYLE = get_style()

# 全文版：md 相对路径 → 文档锚点，供正文内链改写为内部跳转
FULL_IDS = None

def esc(s):
    return s.replace('&', '&amp;').replace('<', '&lt;').replace('>', '&gt;')

def slug(s):
    s = s.lower()
    out = []
    for ch in s:
        if ch.isalnum() or '\u4e00' <= ch <= '\u9fff':
            out.append(ch)
        elif ch in ' -_':
            out.append('-')
        else:
            out.append('-')
    return re.sub(r'-+', '-', ''.join(out)).strip('-')

def inline(text, full_ids=None):
    codes = []
    def stash(m):
        codes.append(m.group(1)); return '\x00%d\x00' % (len(codes)-1)
    t = re.sub(r'`([^`]+)`', stash, text)
    t = esc(t)
    t = re.sub(r'\*\*(.+?)\*\*', r'<strong>\1</strong>', t)
    def href_of(target):
        if full_ids is not None and target in full_ids:
            return '#' + full_ids[target]
        if target.endswith('.md'):
            return target[:-3] + '.html'
        return target
    t = re.sub(r'\[([^\]]+)\]\(([^)]+)\)', lambda m: '<a href="%s">%s</a>' % (
        href_of(m.group(2)), m.group(1)), t)
    # 图片（路径用占位符处理，避免 esc 影响）
    t = re.sub(r'!\[([^\]]*)\]\(([^)]+)\)', lambda m: '<img src="%s" alt="%s" loading="lazy">' % (m.group(2), m.group(1)), t)
    t = re.sub(r'\x00(\d+)\x00', lambda m: '<code>%s</code>' % esc(codes[int(m.group(1))]), t)
    return t

def convert(md, img_prefix='images/', full=False, id_prefix=''):
    lines = md.split('\n'); out = []; toc = []; i = 0; n = len(lines)
    while i < n:
        line = lines[i]; s = line.strip()
        if not s:
            i += 1; continue
        if s.startswith('```'):
            i += 1; buf = []
            while i < n and not lines[i].strip().startswith('```'):
                buf.append(lines[i]); i += 1
            i += 1
            out.append('<pre class="code"><code>%s</code></pre>' % esc('\n'.join(buf)))
            continue
        m = re.match(r'^(#{1,4})\s+(.*)$', s)
        if m:
            lvl = len(m.group(1)); txt = m.group(2).strip()
            hid = id_prefix + slug(txt)
            cls = ' class="fullh2"' if (full and lvl == 1) else ''
            out.append('<h%d id="%s"%s>%s</h%d>' % (lvl, hid, cls, inline(txt, full_ids=FULL_IDS), lvl))
            if lvl == 2: toc.append((hid, txt))
            i += 1; continue
        if re.match(r'^-{3,}$', s) or re.match(r'^\*{3,}$', s):
            out.append('<hr>'); i += 1; continue
        # 独立图片行
        im = re.match(r'^!\[([^\]]*)\]\(([^)]+)\)$', s)
        if im:
            src = im.group(2)
            if not src.startswith(('http', '/')):
                # md 里写的是 images/xxx.png（相对 md 所在目录），取文件名后套 img_prefix
                src = img_prefix + os.path.basename(src)
            out.append('<p style="text-align:center"><img src="%s" alt="%s" loading="lazy"></p>' % (src, im.group(1)))
            i += 1; continue
        if s.startswith('|') and s.endswith('|'):
            rows = []
            while i < n and lines[i].strip().startswith('|'):
                rows.append(lines[i].strip()); i += 1
            def cells(r):
                r = r.strip().strip('|').replace('\\|', '\x01')
                return [c.strip().replace('\x01', '|') for c in r.split('|')]
            head = cells(rows[0]); body = []
            for r in rows[1:]:
                cs = cells(r)
                if all(re.match(r'^:?-{1,}:?$', c) for c in cs if c != ''):
                    continue
                body.append(cs)
            h = '<div class="tbl"><table><thead><tr>' + ''.join('<th>%s</th>' % inline(c, full_ids=FULL_IDS) for c in head) + '</tr></thead><tbody>'
            for cs in body:
                h += '<tr>' + ''.join('<td>%s</td>' % inline(c, full_ids=FULL_IDS) for c in cs) + '</tr>'
            h += '</tbody></table></div>'
            out.append(h); continue
        if s.startswith('>'):
            buf = []
            while i < n and lines[i].strip().startswith('>'):
                buf.append(lines[i].strip()[1:].strip()); i += 1
            out.append('<blockquote><p>%s</p></blockquote>' % inline('\n'.join(buf), full_ids=FULL_IDS))
            continue
        m = re.match(r'^(\s*)([-*]|(\d+)\.)\s+(.*)$', line)
        if m:
            ordered = bool(m.group(3)); items = []
            while i < n:
                cur = lines[i]
                mm = re.match(r'^(\s*)([-*]|(\d+)\.)\s+(.*)$', cur)
                if mm and (bool(mm.group(3)) == ordered) and len(mm.group(1)) < 2:
                    items.append(mm.group(4).strip()); i += 1
                elif items and cur.startswith(' ') and cur.strip():
                    items[-1] += ' ' + cur.strip(); i += 1
                else:
                    break
            if ordered:
                start = int(re.match(r'^\s*(\d+)\.', line).group(1))
                out.append('<ol start="%d">' % start + ''.join('<li>%s</li>' % inline(it, full_ids=FULL_IDS) for it in items) + '</ol>')
            else:
                out.append('<ul>' + ''.join('<li>%s</li>' % inline(it, full_ids=FULL_IDS) for it in items) + '</ul>')
            continue
        buf = [s]; i += 1
        while i < n:
            nxt = lines[i].strip()
            if not nxt or nxt.startswith(('#', '|', '>', '```', '- ', '* ', '![')) or re.match(r'^\d+\.\s', nxt):
                break
            if re.match(r'^-{3,}$', nxt): break
            buf.append(nxt); i += 1
        out.append('<p>%s</p>' % inline('\n'.join(buf), full_ids=FULL_IDS))
    return out, toc

def read_md(rel):
    p = os.path.join(DOCS, rel)
    t = open(p, encoding='utf-8').read()
    if t.startswith('\ufeff'): t = t[1:]
    return t

def doc_id(rel):
    """全文版每篇文档的唯一锚点（按清单序号，避免标题 slug 冲突）"""
    for k, item in enumerate(DOCLIST):
        if item[0] == rel:
            return 'd%02d' % k
    return 'doc'

def nav_html(cur_rel, up, full=False):
    """桌面侧栏导航。full=True 时链接为全文版内部锚点 #dNN。"""
    nav = '<nav class="nav"><div class="head">文档</div>'
    for rel, label, title in DOCLIST:
        href = ('#' + doc_id(rel)) if full else (up + rel[:-3] + '.html')
        cls = 'cur' if rel == cur_rel else ''
        nav += '<a class="%s" href="%s">%s</a>' % (cls, href, label)
    nav += '</nav>'
    return nav

def nav_anchors(toc, prefix=''):
    """本页 h2 锚点链接"""
    return ''.join('<a class="sub" href="#%s">%s</a>' % (hid, inline(txt)) for hid, txt in toc)

def mnav_html(items):
    """手机折叠导航：items 为 (label, href, cssclass) 列表"""
    links = ''.join('<a class="%s" href="%s">%s</a>' % (c, h, t) for t, h, c in items)
    return ('<details class="mnav"><summary>目录</summary><div class="mlinks">%s</div></details>' % links)

def page_html(title, body_html, nav, mnav, mhead=None):
    mh = '<div class="mhead">%s</div>' % (mhead or title)
    return ('<!DOCTYPE html>\n<html lang="zh-CN"><head><meta charset="utf-8">\n'
            '<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">\n'
            '<title>%s</title>%s</head>\n<body>%s%s%s<div class="body"><div class="wrap">' % (title, STYLE, mh, mnav, nav)
            + body_html + '</div></div>\n<a class="top" href="#" title="回到顶部">↑</a></body></html>')

# ---------- 分文件版 ----------
os.makedirs(PAGES, exist_ok=True)
for rel, label, title in DOCLIST:
    out_rel = rel[:-3] + '.html'
    out_path = os.path.join(PAGES, out_rel)
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    # 图片前缀：从该 html 所在目录到 docs/html/pages/images/
    depth = rel.count('/')
    img_prefix = ('../' * depth) + 'images/'
    up = ('../' * depth) if depth else ''
    body, toc = convert(read_md(rel), img_prefix=img_prefix)
    nav = nav_html(rel, up)
    if toc:
        nav = nav.replace('</nav>', '<div class="head">本页</div>' + nav_anchors(toc) + '</nav>')
    # 手机导航：文档列表 + 本页锚点
    mitems = [(lbl, up + r[:-3] + '.html', 'cur' if r == rel else '') for r, lbl, _ in DOCLIST]
    if toc:
        mitems.append(('— 本页 —', '#', 'head'))
        mitems += [(txt, '#' + hid, 'sub') for hid, txt in toc]
    mnav = mnav_html(mitems)
    html = page_html('五子棋 AI —— ' + title, '\n'.join(body), nav, mnav, title)
    open(out_path, 'w', encoding='utf-8', newline='').write(html)
    print('page', out_rel, len(html))

# ---------- 全文版（全部内容在一个文件，内部锚点跳转）----------
# md 内链（相对 docs/ 根，如 UI/README.md）→ 文档锚点
DOC_ANCHORS = {}
for k, item in enumerate(DOCLIST):
    DOC_ANCHORS[item[0]] = 'd%02d' % k

full_parts = []
full_toc = []          # (锚点, 文档标签) —— 侧栏/手机导航的文档级目录
for k, (rel, label, title) in enumerate(DOCLIST):
    did = 'd%02d' % k
    prefix = did + '-'
    # 把内链目标改写成「相对当前 md 所在目录」的写法，便于匹配 ../README.md 之类内链
    md_dir = os.path.dirname(rel)
    local_ids = {}
    for target_root, anchor in DOC_ANCHORS.items():
        local_ids[os.path.relpath(target_root, md_dir or '.').replace('\\', '/')] = anchor
    FULL_IDS = local_ids   # convert 内 inline 通过全局 FULL_IDS 解析内链
    body, toc = convert(read_md(rel), img_prefix='pages/images/', full=True, id_prefix=prefix)
    # 每篇包一个 section，锚点 did 落在 section 上；内部标题已带 did- 前缀，不冲突
    full_parts.append('<section id="%s" class="doc">' % did)
    full_parts.extend(body)
    full_parts.append('</section>')
    full_toc.append((did, label, toc))

# 桌面侧栏：文档级锚点 + 当前无"本页"概念，列出所有文档
full_nav = nav_html(None, '', full=True)
# 手机导航：文档列表 + 每篇的 h2（扁平列出，便于跳到具体章节）
full_items = []
for did, label, toc in full_toc:
    full_items.append((label, '#' + did, ''))
    for hid, txt in toc:
        full_items.append((txt, '#' + hid, 'sub'))
full_mnav = mnav_html(full_items)
full_html = page_html('五子棋 AI —— 全文版', '\n'.join(full_parts), full_nav, full_mnav, '全文版（全部文档 · 内部跳转）')
open(os.path.join(HTMLDIR, 'full.html'), 'w', encoding='utf-8', newline='').write(full_html)
print('full.html', len(full_html))
