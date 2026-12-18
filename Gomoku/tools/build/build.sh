#!/usr/bin/env bash
# 构建 WASM 引擎并打包成单文件 HTML（Git Bash / WSL）
#   EMSDK=<emsdk 根目录> bash tools/build/build.sh
# 本机默认：.workbuddy/tmp/emsdk/emsdk-main

set -e

EMSDK="${EMSDK:-/d/Program Files/workbuddy/2026-10-28-22-21-47/.workbuddy/tmp/emsdk/emsdk-main}"
[ -x "$EMSDK/upstream/emscripten/em++.exe" ] || { echo "[x] emsdk not found: $EMSDK"; exit 1; }

TOOLS="$(cd "$(dirname "$0")" && pwd)"
cd "$(dirname "$(dirname "$TOOLS")")/platform/web"

export EM_CONFIG="$EMSDK/.emscripten"
mkdir -p dist

echo "[1/2] compiling api.cpp -> dist/gomoku_single.js"
"$EMSDK/upstream/emscripten/em++.exe" api.cpp -O3 -std=c++20 -I../../src \
  -sMODULARIZE=1 -sEXPORT_NAME=createGomoku -sSINGLE_FILE=1 -sALLOW_MEMORY_GROWTH=1 \
  -sEXPORTED_FUNCTIONS=_gomoku_set_board,_gomoku_ai,_gomoku_last_x,_gomoku_last_y,_gomoku_last_depth,_gomoku_score_lo,_gomoku_score_hi,_gomoku_win,_gomoku_stone_count,_malloc,_free \
  -sEXPORTED_RUNTIME_METHODS=ccall,cwrap,HEAP32,HEAPU8,HEAPU32 \
  -o dist/gomoku_single.js

echo "[2/2] packing html"
python "$TOOLS/pack.py"

echo "[ok] platform/web/Gomoku-Web.html"
