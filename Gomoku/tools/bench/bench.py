#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""搜索性能压测（自包含，可复现）。

流程：复制项目 src/ 到临时目录 -> 给引擎打上纯计数探针补丁 ->
编译 header-only 的 perf_cli.cpp -> 每个局面单独起进程测（隔离 TT/缓存），
分别跑 700ms / 定深 12 / 定深 14，QS 开与关各一套。

探针只加计数器（dbg_nodes / dbg_gen_nodes / dbg_qs_nodes / g_perf_max_depth），
不改任何搜索逻辑；QS 关版仅把 depth==1 的叶节点从 qs_score 换成静态评估。
这些改动只作用于临时副本，绝不碰项目 src/。

用法：
    python tools/bench/bench.py                 # 全套
    python tools/bench/bench.py --compiler g++  # 指定编译器（默认自动探测）
    python tools/bench/bench.py --keep          # 保留临时目录供 inspection
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
SRC = os.path.join(ROOT, 'src')
PERF_DIR = os.path.join(HERE, 'perf')
POSITIONS = os.path.join(PERF_DIR, 'data', 'positions.txt')
PERF_CLI = os.path.join(PERF_DIR, 'perf_cli.cpp')

# 探针补丁：(相对 src 的文件, 原文, 替换后)。原必须唯一出现。
PROBES = [
    # 定深上限开关
    ('engine/ai_def.hpp',
     '\tinline constexpr ui8  MAX_DEPTH   = 77;\t\t// 迭代加深上限',
     '\tinline constexpr ui8  MAX_DEPTH   = 77;\t\t// 迭代加深上限\n'
     '\tinline ui8 g_perf_max_depth = MAX_DEPTH;\t// perf: 定深上限'),
    # gen_moves 调用计数：声明 + 函数体内自增
    ('engine/gen_moves.hpp',
     'inline MoveMsg gen_moves(ui8 me, cui16 limit, Move (&out)[SIZE * SIZE])',
     'inline unsigned long long dbg_gen_nodes = 0;\t// perf: gen_moves 调用次数\n\n'
     'inline MoveMsg gen_moves(ui8 me, cui16 limit, Move (&out)[SIZE * SIZE])'),
    # over_time 调用计数（dbg_nodes 在 time.hpp）
    ('engine/time.hpp',
     '\tinline bool over_time()',
     '\tinline unsigned long long dbg_nodes = 0;\t// perf: over_time 调用次数\n\n'
     '\tinline bool over_time()'),
    # qs 调用计数
    ('engine/qs.hpp',
     'inline i64 qs_score(QS_Node& nd)',
     'inline unsigned long long dbg_qs_nodes = 0;\t// perf: QS 调用次数\n\n'
     'inline i64 qs_score(QS_Node& nd)'),
    # 迭代加深用可控上限
    ('engine/root.hpp',
     'for (ui8 d = 2; d <= MAX_DEPTH; d += 2)',
     'for (ui8 d = 2; d <= g_perf_max_depth; d += 2)'),
]
# 计数自增：在指定函数调用体的第一个 { 后插入（精确锚点）
INCREMENTS = [
    ('engine/gen_moves.hpp', 'inline MoveMsg gen_moves(ui8 me, cui16 limit, Move (&out)[SIZE * SIZE])', '\t++dbg_gen_nodes;'),
    ('engine/qs.hpp', 'inline i64 qs_score(QS_Node& nd)', '\t++dbg_qs_nodes;'),
    ('engine/time.hpp', '\tinline bool over_time()', '\t\t++dbg_nodes;'),
]
# QS 关：把 depth==1 分支换成静态评估
QS_OFF = (
    'if (nd.depth == 1)',
    'if (nd.depth == 1) { return board_val[nd.me] - board_val[nd.me ^ 1]; }',
)


def apply_patch(text, old, new, path):
    n = text.count(old)
    if n != 1:
        raise RuntimeError(f'{path}: 锚点出现 {n} 次（应为 1）: {old[:60]!r}')
    return text.replace(old, new, 1)


def insert_after_brace(text, signature, line, path):
    pos = text.find(signature)
    if pos < 0:
        raise RuntimeError(f'{path}: 找不到函数 {signature[:50]!r}')
    brace = text.find('{', pos)
    if brace < 0:
        raise RuntimeError(f'{path}: 找不到函数体 {{')
    return text[:brace + 1] + '\n' + line + text[brace + 1:]


def make_variant(dst, qs_on):
    """复制 src 到 dst 并打探针补丁。"""
    if os.path.exists(dst):
        shutil.rmtree(dst)
    shutil.copytree(SRC, dst)
    for rel, old, new in PROBES:
        p = os.path.join(dst, rel)
        t = open(p, encoding='utf-8-sig').read()
        t = apply_patch(t, old, new, rel)
        open(p, 'w', encoding='utf-8', newline='').write(t)
    for rel, sig, line in INCREMENTS:
        p = os.path.join(dst, rel)
        t = open(p, encoding='utf-8').read()
        # 只在打了补丁后的函数签名后插入（dbg_ 声明已在其上方）
        t = insert_after_brace(t, sig, line, rel)
        open(p, 'w', encoding='utf-8', newline='').write(t)
    if not qs_on:
        p = os.path.join(dst, 'engine/search.hpp')
        t = open(p, encoding='utf-8').read()
        # depth==1 分支是多行块，替换为单行静态评估
        start = t.find('if (nd.depth == 1)')
        if start < 0:
            raise RuntimeError('search.hpp: 找不到 depth==1 分支')
        brace = t.find('{', start)
        depth = 0
        end = None
        for i in range(brace, len(t)):
            if t[i] == '{':
                depth += 1
            elif t[i] == '}':
                depth -= 1
                if depth == 0:
                    end = i + 1
                    break
        if end is None:
            raise RuntimeError('search.hpp: depth==1 分支括号不匹配')
        t = t[:start] + QS_OFF[1] + t[end:]
        open(p, 'w', encoding='utf-8', newline='').write(t)
    shutil.copy(PERF_CLI, os.path.join(dst, 'perf_cli.cpp'))


def find_compiler(prefer):
    if prefer:
        return prefer
    for c in ('g++', 'clang++'):
        if shutil.which(c):
            return c
    raise RuntimeError('找不到 g++ / clang++，请用 --compiler 指定')


def compile_variant(dst, compiler):
    exe = os.path.join(dst, 'perf_cli.exe' if sys.platform == 'win32' else 'perf_cli')
    cmd = [compiler, '-O2', '-std=c++20', '-I' + dst,
           os.path.join(dst, 'perf_cli.cpp'), '-o', exe]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(f'编译失败 ({dst}):\n{r.stderr[:1500]}')
    return exe


def run_case(exe, mode, budget, positions):
    """每个局面单独起进程，彻底隔离。返回逐行结果 dict 列表。"""
    rows = []
    for line in open(positions, encoding='utf-8'):
        line = line.strip()
        if not line or line.startswith('Q'):
            continue
        args = [exe, str(mode) if mode else '', str(budget)]
        args = [a for a in args if a]
        r = subprocess.run(args, input=line + '\n', capture_output=True, text=True,
                           timeout=120)
        parts = r.stdout.strip().split()
        if len(parts) >= 8:
            rows.append({
                'x': int(parts[0]), 'y': int(parts[1]), 'depth': int(parts[2]),
                'score': int(parts[3]), 'ms': int(parts[4]),
                'nodes': int(parts[5]), 'gen': int(parts[6]), 'qs': int(parts[7]),
            })
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--compiler', default=None)
    ap.add_argument('--keep', action='store_true')
    args = ap.parse_args()

    compiler = find_compiler(args.compiler)
    print(f'compiler = {compiler}')

    work = tempfile.mkdtemp(prefix='gomoku_bench_')
    print(f'work dir = {work}')
    variants = {}
    try:
        for tag, qs_on in (('qs_on', True), ('qs_off', False)):
            dst = os.path.join(work, tag)
            print(f'[{tag}] 打探针补丁 + 编译 ...')
            make_variant(dst, qs_on)
            variants[tag] = compile_variant(dst, compiler)

        results = {
            'p700': run_case(variants['qs_on'], None, 700, POSITIONS),
            'd12_on': run_case(variants['qs_on'], 12, 700, POSITIONS),
            'd14_on': run_case(variants['qs_on'], 14, 700, POSITIONS),
            'd12_off': run_case(variants['qs_off'], 12, 700, POSITIONS),
            'd14_off': run_case(variants['qs_off'], 14, 700, POSITIONS),
        }
        out = os.path.join(PERF_DIR, 'data', 'bench_results.json')
        with open(out, 'w', encoding='utf-8') as f:
            json.dump(results, f, ensure_ascii=False, indent=2)
        print(f'\n结果已写入 {out}')
        valid = [r for r in results['p700'] if r['ms'] > 0]
        if valid:
            import statistics
            print(f"700ms: {len(valid)} 局面, 平均深度 "
                  f"{statistics.mean(r['depth'] for r in valid):.2f}")
    finally:
        if args.keep:
            print(f'保留临时目录: {work}')
        else:
            shutil.rmtree(work, ignore_errors=True)


if __name__ == '__main__':
    main()
