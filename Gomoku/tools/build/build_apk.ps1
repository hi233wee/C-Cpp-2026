# 手动构建 Gomoku APK：不依赖 Gradle / AndroidX，只用 SDK build-tools + JDK。
$ErrorActionPreference = 'Stop'

$root    = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$android = Join-Path $root 'platform\android'
$sdk  = 'D:\Program Files\workbuddy\2026-10-28-22-21-47\.workbuddy\tools\android-sdk'
$bt   = Join-Path $sdk 'build-tools\35.0.0'
$jar  = Join-Path $sdk 'platforms\android-35\android.jar'
$jdk  = 'C:\Program Files\Android\openjdk\jdk-21.0.13.1\bin'
$env:JAVA_HOME = 'C:\Program Files\Android\openjdk\jdk-21.0.13.1'

$work = Join-Path $android 'build'
Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path $work | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $work 'gen')    | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $work 'classes')| Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $work 'dex')    | Out-Null

Write-Host '[1/8] aapt2 compile'
& (Join-Path $bt 'aapt2.exe') compile --dir (Join-Path $android 'res') -o (Join-Path $work 'res.flata')

Write-Host '[2/8] aapt2 link'
& (Join-Path $bt 'aapt2.exe') link `
    -o (Join-Path $work 'unsigned.apk') `
    -I $jar `
    --manifest (Join-Path $android 'AndroidManifest.xml') `
    --java (Join-Path $work 'gen') `
    --min-sdk-version 24 --target-sdk-version 35 `
    (Join-Path $work 'res.flata')

Write-Host '[3/8] javac'
$genR = Join-Path $work 'gen\com\example\gomoku\R.java'
$main = Join-Path $android 'src\com\example\gomoku\MainActivity.java'
& (Join-Path $jdk 'javac.exe') -source 11 -target 11 -encoding UTF-8 `
    -cp $jar -d (Join-Path $work 'classes') $genR $main

Write-Host '[4/8] d8 -> classes.dex'
$classes = Get-ChildItem -Recurse (Join-Path $work 'classes') -Filter *.class | ForEach-Object { $_.FullName }
& (Join-Path $bt 'd8.bat') --lib $jar --min-api 24 --output (Join-Path $work 'dex') $classes

Write-Host '[5/8] 追加 dex / assets'
& 'C:\Users\ASUS\.workbuddy\binaries\python\versions\3.13.12\python.exe' (Join-Path $PSScriptRoot 'pack_apk.py') `
    (Join-Path $work 'unsigned.apk') `
    (Join-Path $work 'dex\classes.dex') `
    (Join-Path $android 'assets\index.html')

Write-Host '[6/8] zipalign'
& (Join-Path $bt 'zipalign.exe') -f -p 4 `
    (Join-Path $work 'unsigned.apk') (Join-Path $work 'aligned.apk')

Write-Host '[7/8] keytool + apksigner'
$ks = Join-Path $work 'debug.jks'
if (-not (Test-Path $ks)) {
    & (Join-Path $jdk 'keytool.exe') -genkeypair -v -keystore $ks `
        -storepass android -keypass android -alias androiddebugkey `
        -dname 'CN=Android Debug,O=Android,C=US' -validity 10000 -keyalg RSA
}
$outDir = Join-Path $root 'release'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$apk = Join-Path $outDir 'gomoku.apk'
Remove-Item -Force $apk -ErrorAction SilentlyContinue
& (Join-Path $bt 'apksigner.bat') sign `
    --ks $ks --ks-pass pass:android --key-pass pass:android `
    --out $apk (Join-Path $work 'aligned.apk')

Write-Host '[8/8] verify'
& (Join-Path $bt 'apksigner.bat') verify --verbose --print-certs $apk
Get-Item $apk | Select-Object FullName, Length
