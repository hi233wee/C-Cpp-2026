# 一键发布: 构建四平台 -> 打五个 zip -> 可选上传 GitHub Release
#
#   产物不进版本库, 都由这个脚本现做.
#   用法:
#     tools\build\release.ps1                 只构建 + 打 zip
#     tools\build\release.ps1 -Tag v1.0       再上传到 GitHub Release (需要 gh 已登录)
param([string]$Tag = "")

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)

# Git Bash 不一定在 PowerShell 的 PATH 里
$bash = "C:\Program Files\Git\bin\bash.exe"
if (-not (Test-Path $bash)) { $bash = "D:\Program Files\Git\bin\bash.exe" }
if (-not (Test-Path $bash)) { $bash = "bash" }

Push-Location $root
try
{
    Write-Host "[1/5] Windows 单文件 x64"
    & powershell -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot "build_single.ps1")
    if ($LASTEXITCODE -ne 0) { throw "x64 构建失败" }

    Write-Host "[2/5] Windows 单文件 x86"
    & powershell -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot "build_single.ps1") -Arch x86
    if ($LASTEXITCODE -ne 0) { throw "x86 构建失败" }

    Write-Host "[3/5] Web (wasm + 单文件 HTML)"
    & $bash (Join-Path $PSScriptRoot "build.sh")
    if ($LASTEXITCODE -ne 0) { throw "web 构建失败" }

    Write-Host "[4/5] 同步 HTML 并构建 APK"
    Copy-Item (Join-Path $root "platform\web\Gomoku-Web.html") `
              (Join-Path $root "release\Gomoku.web.html") -Force
    Copy-Item (Join-Path $root "platform\web\Gomoku-Web.html") `
              (Join-Path $root "platform\android\assets\index.html") -Force
    & powershell -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot "build_apk.ps1")
    if ($LASTEXITCODE -ne 0) { throw "APK 构建失败" }

    Write-Host "[5/5] 打 zip"
    & python (Join-Path $PSScriptRoot "make_zips.py")
    if ($LASTEXITCODE -ne 0) { throw "打 zip 失败" }

    if ($Tag -ne "")
    {
        Write-Host "[+] 上传到 Release $Tag"
        $assets = @()
        foreach ($n in @("Gomoku.zip", "Gomoku.win64.zip", "Gomoku.win32.zip",
                         "Gomoku.web.zip", "gomoku.apk.zip"))
        {
            $assets += (Join-Path $root "release\$n")
        }

        & gh release view $Tag *> $null
        if ($LASTEXITCODE -ne 0)
        {
            & gh release create $Tag --title $Tag --notes "Gomoku 四平台产物"
        }
        & gh release upload $Tag @assets --clobber
        if ($LASTEXITCODE -ne 0) { throw "上传失败" }
    }

    Write-Host "[ok] release\ 下 10 个产物已就绪"
    Get-ChildItem (Join-Path $root "release") | Select-Object Name, Length
}
finally
{
    Pop-Location
}
