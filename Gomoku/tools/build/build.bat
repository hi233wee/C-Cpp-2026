@echo off
setlocal
rem ---------------------------------------------------------------
rem  构建 WASM 引擎并打包成单文件 HTML
rem  用法：
rem     set EMSDK=D:\path\to\emsdk
rem     tools\build\build.bat
rem  emsdk 下载： https://github.com/emscripten-core/emsdk
rem ---------------------------------------------------------------

if "%EMSDK%"=="" set EMSDK=D:\Program Files\workbuddy\2026-10-28-22-21-47\.workbuddy\tmp\emsdk\emsdk-main

if not exist "%EMSDK%\upstream\emscripten\em++.exe" (
    echo [x] emsdk not found at "%EMSDK%"
    echo     set EMSDK=D:\path\to\emsdk   then retry
    exit /b 1
)

set TOOLS=%~dp0
pushd "%TOOLS%..\..\platform\web"

set EM_CONFIG=%EMSDK%\.emscripten
if not exist dist mkdir dist

echo [1/2] compiling api.cpp -^> dist\gomoku_single.js
"%EMSDK%\upstream\emscripten\em++.exe" api.cpp -O3 -std=c++20 -I..\..\src ^
  -sMODULARIZE=1 -sEXPORT_NAME=createGomoku -sSINGLE_FILE=1 -sALLOW_MEMORY_GROWTH=1 ^
  -sEXPORTED_FUNCTIONS=_gomoku_set_board,_gomoku_ai,_gomoku_last_x,_gomoku_last_y,_gomoku_last_depth,_gomoku_score_lo,_gomoku_score_hi,_gomoku_win,_gomoku_stone_count,_malloc,_free ^
  -sEXPORTED_RUNTIME_METHODS=ccall,cwrap,HEAP32,HEAPU8,HEAPU32 ^
  -o dist\gomoku_single.js
if errorlevel 1 (
    echo [x] compile failed
    popd
    exit /b 1
)

echo [2/2] packing html
python "%TOOLS%pack.py"
if errorlevel 1 (
    echo [x] pack failed
    popd
    exit /b 1
)

popd
echo [ok] platform\web\Gomoku-Web.html
