<#
.SYNOPSIS
    在持久容器里用独立 GNU Make 交叉编译 LVGL UI 工程（Hi3519DV500 / aarch64 glibc V01C01）。

.DESCRIPTION
    · 不依赖 CMake 或 Ninja，同步源码后在容器内执行 make PLATFORM=arm。
    · 与 tools\cmake_docker_build.ps1 共用容器源码根目录 /home/developer/uicode，
      但容器内编译目录在 make-build\arm\<产品>\<BuildType>\，本地产物回传到
      make-build\arm\<产品>\<BuildType>\bin\，与 CMake（bin\、build\<产品>\）完全隔离。

.EXAMPLE
    .\tools\make_docker_build.ps1 -Product bs7535
    .\tools\make_docker_build.ps1 -Product all -BuildType Debug
    .\tools\make_docker_build.ps1 -Product bs7535 -CleanOnly
#>
param(
    [ValidateSet("zk1756", "bs7535", "rg26c", "all")]
    [string]$Product = "bs7535",

    [ValidateSet("Release", "Debug")]
    [string]$BuildType = "Release",

    [switch]$Clean,
    [switch]$CleanOnly,
    [switch]$FullSync,

    [string]$Container = "hi3519-build",
    [string]$CrossCompile = "",
    [int]$Jobs = 0
)

$ErrorActionPreference = "Stop"
$NL = [Environment]::NewLine

$ProjRoot   = (Resolve-Path "$PSScriptRoot\..").Path
$RemoteRoot = "/home/developer/uicode"
$TmpTar     = Join-Path $env:TEMP "uicode-make-sync.tgz"
$TmpOut     = Join-Path $env:TEMP "uicode-make-out.tgz"

$TargetMap = @{}
foreach ($pmk in (Get-ChildItem (Join-Path $ProjRoot "ui\products\*\product.mk") -ErrorAction SilentlyContinue)) {
    $pname = Split-Path (Split-Path $pmk.FullName -Parent) -Leaf
    foreach ($line in (Get-Content $pmk.FullName)) {
        if ($line -match '^\s*PRODUCT_TARGET\s*=\s*(\S+)') { $TargetMap[$pname] = $Matches[1]; break }
    }
}

function Quote-Sh {
    param([string]$Value)
    return "'" + $Value.Replace("'", "'\''") + "'"
}

function Invoke-Docker {
    param([string[]]$DockerArgs)

    $prev = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    & docker @DockerArgs 2>&1 | ForEach-Object { Write-Host $_ }
    $code = $LASTEXITCODE
    $ErrorActionPreference = $prev
    return $code
}

function Invoke-InContainer {
    param([string]$Command, [switch]$AllowFail)

    $flat = $Command -replace "\r\n", "\n"
    $code = Invoke-Docker @("exec", "-u", "developer", $Container, "bash", "-c", $flat)
    if ($code -ne 0 -and -not $AllowFail) {
        throw ("容器内命令失败 (exit {0}):{1}{2}" -f $code, $NL, $flat)
    }
    return $code
}

function Send-Tree {
    param([string[]]$Entries)

    if (Test-Path $TmpTar) { Remove-Item $TmpTar -Force }
    $tarArgs = @("-czf", $TmpTar, "--exclude=*/fonts", "--exclude=*/images", "--exclude=*/mock_thumbs", "-C", $ProjRoot) + $Entries
    & tar @tarArgs
    if ($LASTEXITCODE -ne 0) { throw "本地打包失败" }

    $sizeMb = [math]::Round((Get-Item $TmpTar).Length / 1MB, 1)
    Invoke-InContainer "mkdir -p $RemoteRoot" | Out-Null

    $prev = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    cmd /c "docker exec -i $Container tar -xzf - -C $RemoteRoot < ""$TmpTar"""
    $code = $LASTEXITCODE
    $ErrorActionPreference = $prev
    if (Test-Path $TmpTar) { Remove-Item $TmpTar -Force }
    if ($code -ne 0) { throw "同步解包失败 (exit $code)" }

    Write-Host ("    OK 已同步 {0}  ({1} MB)" -f ($Entries -join " + "), $sizeMb) -ForegroundColor Green
}

function Receive-Tree {
    param([string]$RemoteDir, [string]$LocalDir)

    if (Test-Path $TmpOut) { Remove-Item $TmpOut -Force }
    $prev = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    cmd /c "docker exec $Container tar -czf - -C $RemoteDir . > ""$TmpOut"""
    $code = $LASTEXITCODE
    $ErrorActionPreference = $prev
    if ($code -ne 0 -or -not (Test-Path $TmpOut)) {
        if (Test-Path $TmpOut) { Remove-Item $TmpOut -Force }
        throw "从容器回传失败: $RemoteDir"
    }

    New-Item -ItemType Directory -Force -Path $LocalDir | Out-Null
    & tar -xzf $TmpOut -C $LocalDir
    $tarCode = $LASTEXITCODE
    if (Test-Path $TmpOut) { Remove-Item $TmpOut -Force }
    if ($tarCode -ne 0) { throw "本地解包失败: $LocalDir" }
}

# ---------- 开跑前自检 ----------
$prev = $ErrorActionPreference
$ErrorActionPreference = "Continue"
$state = (docker inspect -f "{{.State.Status}}" $Container 2>$null)
$stateErr = $LASTEXITCODE
$ErrorActionPreference = $prev

if ($stateErr -ne 0 -or "$state".Trim() -ne "running") {
    throw ("容器 {0} 不存在或未运行。先创建/启动它（镜像 hi3519dv500-dev:cached 已含 SDK 与交叉工具链）：{1}    E:\hi3519-dv500\docker\host\run.ps1 -Tag cached" -f $Container, $NL)
}

$ccPrefix = if ([string]::IsNullOrWhiteSpace($CrossCompile)) {
    "/opt/toolchain/bin/aarch64-v01c01-linux-gnu-"
} else {
    $CrossCompile
}
$probeCmd = "command -v make >/dev/null && command -v " + (Quote-Sh ($ccPrefix + "gcc")) + " >/dev/null && echo OK || echo MISSING"
$probe = docker exec -u developer $Container bash -c $probeCmd
if ("$probe".Trim() -ne "OK") {
    throw ("容器 {0} 内缺少 make 或 {1}gcc，请检查交叉工具链配置" -f $Container, $ccPrefix)
}

if ($Jobs -le 0) {
    $nproc = docker exec -u developer $Container nproc 2>$null
    $nproc = if ("$nproc" -match "^\d+$") { [int]$nproc } else { 4 }
    $Jobs = [Math]::Max(1, [Math]::Min(8, $nproc))
}

$Products = if ($Product -eq "all") { @("zk1756", "bs7535", "rg26c") } else { @($Product) }

Write-Host ""
Write-Host "容器 $Container (Make) | 产品 $($Products -join ',') | $BuildType | -j$Jobs" -ForegroundColor Cyan

# ---------- 清理 ----------
if ($Clean -or $CleanOnly) {
    foreach ($P in $Products) {
        Write-Host "[Clean] Make Linux $P ($BuildType) ..." -ForegroundColor Cyan
        Invoke-InContainer "rm -rf $RemoteRoot/make-build/arm/$P/$BuildType" -AllowFail | Out-Null

        $LocalBuildDir = Join-Path $ProjRoot "make-build\arm\$P\$BuildType"
        if (Test-Path $LocalBuildDir) { Remove-Item -Recurse -Force $LocalBuildDir }
    }
}

if ($CleanOnly) {
    Write-Host "Make Linux 清理完成 ($Product, $BuildType)." -ForegroundColor Green
    return
}

# ---------- 同步源码 ----------
Invoke-InContainer "rm -rf $RemoteRoot/ui" -AllowFail | Out-Null
$HasTree = docker exec -u developer $Container bash -c "test -f $RemoteRoot/lvgl/lvgl.h && test -d $RemoteRoot/freetype/src && echo YES || echo NO"
if ($FullSync -or ("$HasTree".Trim() -ne "YES")) {
    Write-Host "[1/3] 全量同步 Makefile + mk + lvgl + freetype + ui ..." -ForegroundColor Cyan
    Send-Tree @("Makefile", "mk", "lv_conf.h", "freetype", "lvgl", "ui")
} else {
    Write-Host "[1/3] 增量同步 Makefile + mk + ui ..." -ForegroundColor Cyan
    Send-Tree @("Makefile", "mk", "lv_conf.h", "ui")
}

# ---------- 逐产品编译 ----------
foreach ($P in $Products) {
    $BinName = $TargetMap[$P]
    $makeCmd = "set -e; cd $RemoteRoot; make -j$Jobs PLATFORM=arm PRODUCT=$P BUILD_TYPE=$BuildType"
    if (-not [string]::IsNullOrWhiteSpace($CrossCompile)) {
        $makeCmd += " CROSS_COMPILE=" + (Quote-Sh $CrossCompile)
    }

    Write-Host "[2/3] Make 交叉编译 PRODUCT=$P ($BuildType) ..." -ForegroundColor Cyan
    Invoke-InContainer $makeCmd | Out-Null

    # ---------- 回传产物 ----------
    Write-Host "[3/3] 回传产物 -> make-build\arm\$P\$BuildType\bin\ ..." -ForegroundColor Cyan
    $RemoteOut   = "$RemoteRoot/make-build/arm/$P/$BuildType/bin"
    $LocalBinDir = Join-Path $ProjRoot "make-build\arm\$P\$BuildType\bin"
    Receive-Tree -RemoteDir $RemoteOut -LocalDir $LocalBinDir

    $exe = Join-Path $LocalBinDir $BinName
    if (Test-Path $exe) {
        $mb = [math]::Round((Get-Item $exe).Length / 1MB, 2)
        Write-Host ("    OK {0}  ({1} MB)" -f $exe, $mb) -ForegroundColor Green
    } else {
        Write-Warning "没找到产物 $exe"
    }
}

Write-Host ""
Write-Host "Make Linux 交叉编译完成：$($Products -join ', ') / $BuildType" -ForegroundColor Green
