<#
.SYNOPSIS
    在 Windows 上通过 MSYS2 UCRT64 + GNU Make 构建 LVGL 模拟器（SDL2 窗口），可直接运行调试。

.DESCRIPTION
    · 不依赖 CMake 或 Ninja，直接调用仓库根目录 Makefile（PLATFORM=sim）。
    · 自动探测 MSYS2 根目录：-MsysRoot > D:\msys64 > C:\msys64，要求已安装
      make、mingw-w64-ucrt-x86_64-gcc 与 mingw-w64-ucrt-x86_64-SDL2。
    · 编译与产物完全隔离在 make-build\sim\<产品>\<BuildType>\ 下，
      可执行文件及自动拷贝的 SDL2.dll 位于 make-build\sim\<产品>\<BuildType>\bin\，
      与 CMake（cmake-build\）互不冲突。

.EXAMPLE
    .\tools\make_win_sim.ps1 -Product bs7535
    .\tools\make_win_sim.ps1 -Product bs7535 -Run
    .\tools\make_win_sim.ps1 -Product rg26c -BuildType Debug
#>
param(
    [ValidateSet("zk1756", "bs7535", "rg26c", "all")]
    [string]$Product = "bs7535",

    [ValidateSet("Debug", "Release")]
    [string]$BuildType = "Release",

    [switch]$Clean,
    [switch]$CleanOnly,
    [switch]$Run,

    [string]$MsysRoot = "",
    [string]$SdlPrefix = "",
    [int]$Jobs = 0
)

$ErrorActionPreference = "Stop"
$NL = [Environment]::NewLine
$ProjRoot = (Resolve-Path "$PSScriptRoot\..").Path

$TargetMap = @{}
foreach ($pmk in (Get-ChildItem (Join-Path $ProjRoot "ui\products\*\product.mk") -ErrorAction SilentlyContinue)) {
    $pname = Split-Path (Split-Path $pmk.FullName -Parent) -Leaf
    foreach ($line in (Get-Content $pmk.FullName)) {
        if ($line -match '^\s*PRODUCT_TARGET\s*=\s*(\S+)') { $TargetMap[$pname] = $Matches[1]; break }
    }
}

function Invoke-MsysBash {
    param(
        [string]$BashExe,
        [string]$Command
    )

    $prev = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    & $BashExe -lc $Command 2>&1 | ForEach-Object { Write-Host $_ }
    $code = $LASTEXITCODE
    $ErrorActionPreference = $prev
    if ($code -ne 0) {
        throw ("MSYS2 Make 命令失败 (exit {0}): {1}" -f $code, $Command)
    }
}

# ---------- 1. 探测 MSYS2 UCRT64 环境 ----------
$cands = @()
if (-not [string]::IsNullOrWhiteSpace($MsysRoot)) { $cands += $MsysRoot }
$cands += @("D:\msys64", "C:\msys64")

$Msys = ""
foreach ($c in $cands) {
    if ([string]::IsNullOrWhiteSpace($c)) { continue }
    $hasBash = Test-Path (Join-Path $c "usr\bin\bash.exe")
    $hasMake = Test-Path (Join-Path $c "usr\bin\make.exe")
    $hasGcc  = Test-Path (Join-Path $c "ucrt64\bin\gcc.exe")
    if ($hasBash -and $hasMake -and $hasGcc) {
        $Msys = $c
        break
    }
}

if ($Msys -eq "") {
    throw ("找不到可用的 MSYS2 UCRT64 环境（需要 usr\bin\bash.exe、usr\bin\make.exe、ucrt64\bin\gcc.exe）。" + $NL +
        "请在 MSYS2 UCRT64 终端执行：" + $NL +
        "  pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL2" + $NL +
        "或通过 -MsysRoot 指定 MSYS2 根目录。已尝试：{0}" -f ($cands -join " | "))
}

$BashExe = Join-Path $Msys "usr\bin\bash.exe"

# ---------- 2. 检查 SDL2 ----------
if ([string]::IsNullOrWhiteSpace($SdlPrefix)) {
    $sdlHeader = Join-Path $Msys "ucrt64\include\SDL2\SDL.h"
    $sdlDll    = Join-Path $Msys "ucrt64\bin\SDL2.dll"
    if (-not (Test-Path $sdlHeader) -or -not (Test-Path $sdlDll)) {
        throw (("在 {0}\ucrt64 下找不到 SDL2（需要 include\SDL2\SDL.h 与 bin\SDL2.dll）。" -f $Msys) + $NL +
            "请在 MSYS2 UCRT64 终端执行：" + $NL +
            "  pacman -S --needed mingw-w64-ucrt-x86_64-SDL2" + $NL +
            "或通过 -SdlPrefix 指定 SDL2 安装前缀。")
    }
}

if ($Jobs -le 0) { $Jobs = [Math]::Max(1, [Environment]::ProcessorCount) }

Write-Host ""
Write-Host "MSYS2  : $Msys (UCRT64)" -ForegroundColor Cyan
Write-Host ("SDL2   : {0}" -f ($(if ([string]::IsNullOrWhiteSpace($SdlPrefix)) { "/ucrt64" } else { $SdlPrefix }))) -ForegroundColor Cyan
Write-Host "并发数 : -j$Jobs" -ForegroundColor DarkGray

$Products = if ($Product -eq "all") { @("zk1756", "bs7535", "rg26c") } else { @($Product) }

$hasPrevMsystem = Test-Path Env:MSYSTEM
$prevMsystem = $env:MSYSTEM
$hasPrevChere = Test-Path Env:CHERE_INVOKING
$prevChere = $env:CHERE_INVOKING
$hasPrevSdl = Test-Path Env:SDL2_PREFIX
$prevSdl = $env:SDL2_PREFIX

Push-Location $ProjRoot
try {
    $env:MSYSTEM = "UCRT64"
    $env:CHERE_INVOKING = "1"
    if (-not [string]::IsNullOrWhiteSpace($SdlPrefix)) {
        $env:SDL2_PREFIX = ($SdlPrefix -replace "\\", "/")
    } else {
        Remove-Item Env:SDL2_PREFIX -ErrorAction SilentlyContinue
    }

    foreach ($P in $Products) {
        $binDir = Join-Path $ProjRoot "make-build\sim\$P\$BuildType\bin"
        $exe    = Join-Path $binDir ($TargetMap[$P] + ".exe")

        # Makefile 禁止在同一次调用中同时传 clean 与构建目标，需拆成两次执行
        if ($Clean -or $CleanOnly) {
            Write-Host "[Clean] Make Windows 模拟器 $P ($BuildType) ..." -ForegroundColor Cyan
            Invoke-MsysBash -BashExe $BashExe -Command ("make clean PLATFORM=sim PRODUCT=$P BUILD_TYPE=$BuildType")
        }
        if ($CleanOnly) { continue }

        Write-Host "[Build] Make 编译 $P ($BuildType, PLATFORM=sim) ..." -ForegroundColor Cyan
        Invoke-MsysBash -BashExe $BashExe -Command ("make -j$Jobs PLATFORM=sim PRODUCT=$P BUILD_TYPE=$BuildType")

        # MinGW posix 线程运行库：随 exe 就位，双击不弹缺 DLL
        $wpt = Join-Path $Msys "ucrt64\bin\libwinpthread-1.dll"
        if (Test-Path $wpt) { New-Item -ItemType Directory -Force -Path $binDir | Out-Null; Copy-Item $wpt $binDir -Force }

        if (Test-Path $exe) {
            $mb = [math]::Round((Get-Item $exe).Length / 1MB, 2)
            Write-Host ("    OK {0}  ({1} MB)" -f $exe, $mb) -ForegroundColor Green
        } else {
            Write-Warning "没找到产物 $exe"
        }

        if ($Run -and (Test-Path $exe)) {
            Write-Host "启动模拟器 $exe ..." -ForegroundColor Yellow
            Start-Process -FilePath $exe -WorkingDirectory $binDir
        }
    }
}
finally {
    Pop-Location
    if ($hasPrevMsystem) { $env:MSYSTEM = $prevMsystem } else { Remove-Item Env:MSYSTEM -ErrorAction SilentlyContinue }
    if ($hasPrevChere) { $env:CHERE_INVOKING = $prevChere } else { Remove-Item Env:CHERE_INVOKING -ErrorAction SilentlyContinue }
    if ($hasPrevSdl) { $env:SDL2_PREFIX = $prevSdl } else { Remove-Item Env:SDL2_PREFIX -ErrorAction SilentlyContinue }
}

Write-Host ""
if ($CleanOnly) {
    Write-Host "Make Windows 模拟器清理完成：$($Products -join ', ') / $BuildType" -ForegroundColor Green
} else {
    Write-Host "Make Windows 模拟器构建完成：$($Products -join ', ') / $BuildType" -ForegroundColor Green
}
