# 单文件版构建：静态链接 SFML + 字体打进资源，产出双击即玩的 exe
#   x64: powershell -ExecutionPolicy Bypass -File win\build_single.ps1
#   x86: powershell -ExecutionPolicy Bypass -File win\build_single.ps1 -Arch x86
param([ValidateSet("x64", "x86")][string]$Arch = "x64")

$ErrorActionPreference = "Stop"

$root  = Split-Path -Parent $PSScriptRoot
$vsDir = "D:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build"

if ($Arch -eq "x64") {
    $vcvars = Join-Path $vsDir "vcvars64.bat"
    $sfml   = "D:\Program Files\SFML-3.1.0"
    $outExe = "release\Gomoku.win64.exe"
} else {
    $vcvars = Join-Path $vsDir "vcvars32.bat"
    $sfml   = "D:\Program Files\workbuddy\2026-10-28-22-21-47\.workbuddy\tools\sfml-3.1.0-x86"
    $outExe = "release\Gomoku.win32.exe"
}

if (-not (Test-Path $vcvars)) { throw "vcvars not found: $vcvars" }
if (-not (Test-Path $sfml))   { throw "SFML not found: $sfml" }

New-Item -ItemType Directory -Force -Path (Join-Path $root (Split-Path $outExe)) | Out-Null

$cmd = @"
call "$vcvars" >nul
cd /d "$root"
if not exist "%TEMP%\gomoku_build" mkdir "%TEMP%\gomoku_build"
rc /nologo /fo "%TEMP%\gomoku_build\icon.res" win\icon.rc || exit /b 1
cl /nologo /utf-8 /std:c++20 /EHsc /O2 /Fe"%TEMP%\gomoku_build\make_font_header.exe" win\make_font_header.cpp || exit /b 1
"%TEMP%\gomoku_build\make_font_header.exe" "C:\Windows\Fonts\simhei.ttf" "ui\font_data.hpp" || exit /b 1
cl /nologo /utf-8 /permissive- /EHsc /O2 /Oi /GL /std:c++20 /MD /DNDEBUG /Fo"%TEMP%\gomoku_build\\" /DSFML_STATIC /FI"ui\SINGLE_FILE.hpp" /I"." /I"$sfml\include" main_game.cpp "%TEMP%\gomoku_build\icon.res" /link /LTCG /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup /LIBPATH:"$sfml\lib" sfml-graphics-s.lib sfml-window-s.lib sfml-system-s.lib freetype.lib harfbuzz.lib opengl32.lib gdi32.lib user32.lib advapi32.lib winmm.lib /OUT:"$root\$outExe" || exit /b 1
"@

$bat = Join-Path $env:TEMP "build_single_$Arch.bat"
Set-Content -Path $bat -Value $cmd -Encoding ascii
& cmd.exe /c "`"$bat`"" 2>&1 | ForEach-Object { $_ }
if ($LASTEXITCODE -ne 0) { throw "build failed ($LASTEXITCODE)" }

Get-Item "$root\$outExe" | Select-Object FullName, Length
