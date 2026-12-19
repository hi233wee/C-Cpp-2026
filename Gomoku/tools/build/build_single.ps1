# 单文件版构建：静态链接 SFML + 字体打进资源，产出双击即玩的 exe
#   x64: powershell -ExecutionPolicy Bypass -File tools\build\build_single.ps1
#   x86: powershell -ExecutionPolicy Bypass -File tools\build\build_single.ps1 -Arch x86
#
# 不跑 vcvars：它内部会调 reg.exe，受限环境（沙箱 / 安全策略）里会被拦，
# 环境变量按已知目录自己拼。字体头用 x64 的编译器生成（数据与架构无关），
# 再用目标架构的 cl 编主程序，所以 x86 也不需要能跑 32 位程序。
param([ValidateSet("x64", "x86")][string]$Arch = "x64")

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)

# ---------------------------------------------------------------- 找 MSVC / SDK
$vcRoot = "D:\Program Files\Microsoft Visual Studio\18\Community\VC"
if (-not (Test-Path $vcRoot)) {
    $vcRoot = (Get-ChildItem "C:\Program Files*\Microsoft Visual Studio\*\*\VC" -Directory -ErrorAction SilentlyContinue |
               Select-Object -First 1).FullName
}
if (-not $vcRoot) { throw "找不到 VC 目录" }

$msvc = (Get-ChildItem (Join-Path $vcRoot "Tools\MSVC") -Directory |
         Sort-Object Name -Descending | Select-Object -First 1).FullName

$sdkRoot = "C:\Program Files (x86)\Windows Kits\10"
$sdkVer = (Get-ChildItem (Join-Path $sdkRoot "Include") -Directory |
           Sort-Object Name -Descending | Select-Object -First 1).Name

if ($Arch -eq "x64") {
    $targetHost = "Hostx64\x64"
    $libs       = "x64"
    $sfml       = "D:\Program Files\SFML-3.1.0"
    $outExe     = "release\Gomoku.win64.exe"
} else {
    $targetHost = "Hostx64\x86"
    if (-not (Test-Path (Join-Path $msvc "bin\$targetHost\cl.exe"))) { $targetHost = "Hostx86\x86" }
    $libs       = "x86"
    $sfml       = "D:\Program Files\workbuddy\2026-10-28-22-21-47\.workbuddy\tools\sfml-3.1.0-x86"
    $outExe     = "release\Gomoku.win32.exe"
}

if (-not (Test-Path $sfml)) { throw "SFML not found: $sfml" }

$vcInc  = "$msvc\include"
$sdkInc = @("ucrt", "shared", "um", "winrt") | ForEach-Object { Join-Path $sdkRoot "Include\$sdkVer\$_" }

New-Item -ItemType Directory -Force -Path (Join-Path $root (Split-Path $outExe)) | Out-Null
$work = Join-Path $root "platform\build\single_$Arch"
New-Item -ItemType Directory -Force -Path $work | Out-Null

# ---------------------------------------------------------------- 工具链环境
function Use-Toolchain([string]$hostDir, [string]$libDir) {
    $env:INCLUDE = (@($vcInc) + $sdkInc) -join ";"
    $env:LIB     = @(
        (Join-Path $msvc "lib\$libDir")
        (Join-Path $sdkRoot "Lib\$sdkVer\ucrt\$libDir")
        (Join-Path $sdkRoot "Lib\$sdkVer\um\$libDir")
    ) -join ";"
    $env:PATH    = @(
        (Join-Path $msvc "bin\$hostDir")
        (Join-Path $sdkRoot "bin\$sdkVer\x64")
        "$sfml\bin"
        $env:PATH
    ) -join ";"
}

Push-Location $root

Write-Host "[1/3] 生成字体头 (x64 工具, 数据与架构无关)"
Use-Toolchain "Hostx64\x64" "x64"
& cl /nologo /utf-8 /std:c++20 /EHsc /O2 /Fo"$work\" /Fe"$work\make_font_header.exe" tools\asset\make_font_header.cpp
if ($LASTEXITCODE -ne 0) { throw "编译 make_font_header 失败" }
& "$work\make_font_header.exe" "tools\asset\msyh.ttf" "src\ui\font_data.hpp"
if ($LASTEXITCODE -ne 0) { throw "生成 font_data.hpp 失败" }

Write-Host "[2/3] 编图标资源"
& rc /nologo /fo "$work\icon.res" tools\asset\icon.rc
if ($LASTEXITCODE -ne 0) { throw "rc 失败" }

Write-Host "[3/3] 编译主程序 ($Arch)"
Use-Toolchain $targetHost $libs
& cl /nologo /utf-8 /permissive- /EHsc /O2 /Oi /GL /std:c++20 /MD /DNDEBUG `
    /Fo"$work\" /DSFML_STATIC /FI"ui\FONT_EMBED.hpp" /I"src" /I"$sfml\include" `
    src\main_game.cpp "$work\icon.res" `
    /link /LTCG /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup /LIBPATH:"$sfml\lib" `
    sfml-graphics-s.lib sfml-window-s.lib sfml-system-s.lib freetype.lib harfbuzz.lib `
    opengl32.lib gdi32.lib user32.lib advapi32.lib winmm.lib /OUT:"$root\$outExe"
if ($LASTEXITCODE -ne 0) { throw "编译主程序失败" }

Pop-Location
Get-Item (Join-Path $root $outExe) | Select-Object FullName, Length
