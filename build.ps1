# VideoWall 构建脚本（Windows / MSYS2 UCRT64）
#   用法：
#     .\build.ps1                只编译 exe（输出到 .\app\VideoWall.exe）
#     .\build.ps1 -Pack          编译并打安装包（输出到 .\dist）
#     .\build.ps1 -Pack -OutDir D:\Releases\Windows
#
#   参数（都有自动探测，通常不用填）：
#     -Msys2Root  MSYS2 安装目录，自动尝试 D:\Msys2、C:\msys64、%MSYS2_ROOT%
#     -FFmpegDir  FFmpeg 静态库目录（含 include\ 与 lib\），默认 third_party\ffmpeg-build
#     -OutDir     安装包输出目录，默认 <仓库>\dist
param(
    [switch]$Pack,
    [string]$Msys2Root = '',
    [string]$FFmpegDir = '',
    [string]$OutDir = ''
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path

function Find-First($candidates, $what) {
    foreach ($c in $candidates) { if ($c -and (Test-Path $c)) { return $c } }
    throw "找不到 $what，请用参数指定"
}

if (-not $Msys2Root) {
    $Msys2Root = Find-First @($env:MSYS2_ROOT, 'D:\Msys2', 'C:\msys64', "$env:LOCALAPPDATA\Programs\msys64") 'MSYS2 安装目录'
}
$gpp  = Find-First @((Join-Path $Msys2Root 'ucrt64\bin\g++.exe'), (Join-Path $Msys2Root 'mingw64\bin\g++.exe')) 'g++.exe'
$wind = Find-First @((Join-Path $Msys2Root 'ucrt64\bin\windres.exe'), (Join-Path $Msys2Root 'mingw64\bin\windres.exe')) 'windres.exe'
if (-not $FFmpegDir) { $FFmpegDir = Join-Path $root 'third_party\ffmpeg-build' }
if (-not (Test-Path $FFmpegDir)) { throw "找不到 FFmpeg 静态库目录：$FFmpegDir（构建方法见 docs\BUILD.md）" }
if (-not $OutDir) { $OutDir = Join-Path $root 'dist' }

$env:Path = (Split-Path $gpp) + ';' + $env:Path

Write-Host '[1/3] 编译资源'
Set-Location (Join-Path $root 'installer')
& $wind --codepage=65001 -i app.rc -o app_res.o
if ($LASTEXITCODE -ne 0) { throw 'windres failed' }

Write-Host '[2/3] 编译主程序'
Set-Location $root
$ffinc = Join-Path $FFmpegDir 'include'
$fflib = Join-Path $FFmpegDir 'lib'
New-Item -ItemType Directory -Force -Path (Join-Path $root 'app') | Out-Null
& $gpp -std=c++17 -O2 -mwindows -static -Wall `
    -isystem $ffinc `
    -o (Join-Path $root 'app\VideoWall.exe') `
    main.cpp installer\app_res.o `
    -L $fflib -lavformat -lavcodec -lswscale -lswresample -lavutil -lbcrypt -latomic `
    -lcomctl32 -lshell32 -lshlwapi -lole32 -luuid -luser32 -lgdi32 -lwtsapi32 -ladvapi32 `
    -ld3d11 -ldxgi -ld3dcompiler -ldcomp -ldwmapi -lmsimg32 -lwindowscodecs `
    -luxtheme `
    -lmfplat -lmfreadwrite -lmfuuid
if ($LASTEXITCODE -ne 0) { throw 'g++ failed' }

$exe = Join-Path $root 'app\VideoWall.exe'
Write-Host ('      ok  ' + [math]::Round((Get-Item $exe).Length / 1KB) + ' KB  ' + $exe)

if ($Pack)
{
    Write-Host '[3/3] 打安装包'
    $iscc = Find-First @(
        $env:ISCC,
        "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe",
        'C:\Program Files (x86)\Inno Setup 6\ISCC.exe',
        'C:\Program Files\Inno Setup 6\ISCC.exe') 'Inno Setup 6（ISCC.exe）'

    & $iscc (Join-Path $root 'installer\VideoWall.iss') | Out-Host
    if ($LASTEXITCODE -ne 0) { throw 'ISCC failed' }

    $built = Get-ChildItem (Join-Path $root 'dist') -Filter '*.exe' | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
    $target = Join-Path $OutDir $built.Name
    if ((Resolve-Path $built.FullName).Path -ne $target) {
        Copy-Item $built.FullName $target -Force
    }
    Write-Host ('      ok  ' + $target)
}
Write-Host '完成'