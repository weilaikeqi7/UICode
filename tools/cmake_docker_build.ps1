<#
.SYNOPSIS
    在持久容器里交叉编译 LVGL UI 工程（Hi3519DV500 / aarch64 glibc V01C01）。

.DESCRIPTION
    · 同步与产物回传一律走 "本地 tar <-> docker exec -i" 流管道，既不依赖 docker cp，
      也不依赖 Docker Desktop 的 /workspace 文件共享是否正常（2026-11 曾因盘符大小写
      导致容器挂载失效，当时 docker cp 全线报错）。
    · 容器名、并发数可传参；开跑前自检容器状态、cmake 与交叉工具链。
    · configure 时打开 CMAKE_EXPORT_COMPILE_COMMANDS，并把 compile_commands.json 带回
      本地 cmake-build/arm/产品/构建类型/ ，容器路径自动改写成 Windows 路径，供 IntelliSense 参考。

.EXAMPLE
    .\tools\cmake_docker_build.ps1 -Product bs7535
    .\tools\cmake_docker_build.ps1 -Product all -BuildType Debug
    .\tools\cmake_docker_build.ps1 -Product bs7535 -CleanOnly
#>
param(
    [ValidateSet("zk1756", "bs7535", "rg26c", "all")]
    [string]$Product = "bs7535",

    [ValidateSet("Release", "Debug")]
    [string]$BuildType = "Release",

    [switch]$Clean,
    [switch]$CleanOnly,
    [switch]$FullSync,
    [switch]$ConfigureOnly,

    [string]$Container = "hi3519-build",
    [int]$Jobs = 0
)

$ErrorActionPreference = "Stop"
$NL = [Environment]::NewLine

$ProjRoot   = (Resolve-Path "$PSScriptRoot\..").Path
$RemoteRoot = "/home/developer/uicode"
$TmpTar     = Join-Path $env:TEMP "uicode-sync.tgz"
$TmpOut     = Join-Path $env:TEMP "uicode-out.tgz"

$TargetMap = @{}
foreach ($pmk in (Get-ChildItem (Join-Path $ProjRoot "ui\products\*\product.mk") -ErrorAction SilentlyContinue)) {
    $pname = Split-Path (Split-Path $pmk.FullName -Parent) -Leaf
    foreach ($line in (Get-Content $pmk.FullName)) {
        if ($line -match '^\s*PRODUCT_TARGET\s*=\s*(\S+)') { $TargetMap[$pname] = $Matches[1]; break }
    }
}

# 原生命令封装：PS 5.1 在 ErrorActionPreference=Stop 下，原生程序写 stderr 会被当成
# 终止性错误（NativeCommandError），所以这里临时降级并自行判断返回码。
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

    $flat = $Command -replace "\r\n", "`n"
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

    # 用 cmd 的输入重定向把 tar 包喂给容器，避免 PowerShell 管道按文本处理二进制
    $prev = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    cmd /c "docker exec -i $Container tar -xzf - -C $RemoteRoot < ""$TmpTar"""
    $code = $LASTEXITCODE
    $ErrorActionPreference = $prev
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
    if ($code -ne 0 -or -not (Test-Path $TmpOut)) { throw "从容器回传失败: $RemoteDir" }

    New-Item -ItemType Directory -Force -Path $LocalDir | Out-Null
    & tar -xzf $TmpOut -C $LocalDir
    if ($LASTEXITCODE -ne 0) { throw "本地解包失败: $LocalDir" }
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

$probe = docker exec -u developer $Container bash -c "command -v /usr/local/bin/cmake >/dev/null && command -v aarch64-v01c01-linux-gnu-gcc >/dev/null && echo OK || echo MISSING"
if ("$probe".Trim() -ne "OK") {
    throw "容器 $Container 内缺少 cmake 或 aarch64-v01c01-linux-gnu-gcc，请检查 /opt/toolchain 与 /usr/local/bin/cmake"
}

if ($Jobs -le 0) {
    $nproc = docker exec -u developer $Container nproc 2>$null
    $nproc = if ("$nproc" -match "^\d+$") { [int]$nproc } else { 4 }
    $Jobs = [Math]::Max(1, [Math]::Min(8, $nproc))
}

$Products = if ($Product -eq "all") { @("zk1756", "bs7535", "rg26c") } else { @($Product) }
$LocalBinRoot = Join-Path $ProjRoot "cmake-build\arm"

Write-Host ""
Write-Host "容器 $Container | 产品 $($Products -join ',') | $BuildType | -j$Jobs" -ForegroundColor Cyan

# ---------- 清理 ----------
if ($Clean -or $CleanOnly) {
    foreach ($P in $Products) {
        Write-Host "[Clean] Linux $P ($BuildType) ..." -ForegroundColor Cyan
        Invoke-InContainer "rm -rf $RemoteRoot/build-$P-$BuildType $RemoteRoot/build-$P $RemoteRoot/bin/$P" -AllowFail | Out-Null

        $LocalBinDir = Join-Path $LocalBinRoot "$P\$BuildType\bin"
        if (Test-Path $LocalBinDir) { Remove-Item -Recurse -Force $LocalBinDir }
        $LocalCc = Join-Path $ProjRoot "cmake-build\arm\$P\$BuildType\compile_commands.json"
        if (Test-Path $LocalCc) { Remove-Item -Force $LocalCc }
    }
}

if ($CleanOnly) {
    Write-Host "Linux 清理完成 ($Product, $BuildType)." -ForegroundColor Green
    return
}

# ---------- 同步源码 ----------
# 同步 ui/ 前先清空容器端旧 ui/，防止重构或删文件后残留旧源码造成头文件阴影
Invoke-InContainer "rm -rf $RemoteRoot/ui" -AllowFail | Out-Null
$HasLvgl = docker exec -u developer $Container bash -c "test -f $RemoteRoot/lvgl/lvgl.h && echo YES || echo NO"
if ($FullSync -or ("$HasLvgl").Trim() -ne "YES") {
    Write-Host "[1/3] 全量同步 lvgl + freetype + ui ..." -ForegroundColor Cyan
    Send-Tree @("CMakeLists.txt", "cmake", "lv_conf.h", "hi3519-toolchain.cmake", "freetype", "lvgl", "ui")
} else {
    Write-Host "[1/3] 增量同步 ui + 顶层 cmake ..." -ForegroundColor Cyan
    Send-Tree @("CMakeLists.txt", "cmake", "lv_conf.h", "hi3519-toolchain.cmake", "ui")
}
if (Test-Path $TmpTar) { Remove-Item $TmpTar -Force }


# ---------- 逐产品编译 ----------
foreach ($P in $Products) {
    $BuildDir = "$RemoteRoot/build-$P-$BuildType"
    $BinName  = $TargetMap[$P]

    Write-Host "[2/3] 交叉编译 PRODUCT=$P ($BuildType) ..." -ForegroundColor Cyan
    $cfg = "set -e; cd $RemoteRoot; if [ ! -f $BuildDir/Makefile ]; then " +
           "/usr/local/bin/cmake -S $RemoteRoot -B $BuildDir " +
           "-DCMAKE_BUILD_TYPE=$BuildType " +
           "-DCMAKE_TOOLCHAIN_FILE=$RemoteRoot/hi3519-toolchain.cmake " +
           "-DPRODUCT=$P -DCMAKE_EXPORT_COMPILE_COMMANDS=ON; fi"
    Invoke-InContainer $cfg | Out-Null

    if (-not $ConfigureOnly) {
        Invoke-InContainer "/usr/local/bin/cmake --build $BuildDir -j$Jobs" | Out-Null

        # ---------- 回传产物 ----------
        Write-Host "[3/3] 回传产物 -> cmake-build\arm\$P\$BuildType\bin\ ..." -ForegroundColor Cyan
        $RemoteOut = "$BuildDir/bin"
        $LocalBinDir = Join-Path $LocalBinRoot "$P\$BuildType\bin"
        Receive-Tree -RemoteDir $RemoteOut -LocalDir $LocalBinDir

        $exe = Join-Path $LocalBinDir $BinName
        if (Test-Path $exe) {
            $mb = [math]::Round((Get-Item $exe).Length / 1MB, 2)
            Write-Host ("    OK {0}  ({1} MB)" -f $exe, $mb) -ForegroundColor Green
        } else {
            Write-Warning "没找到产物 $exe"
        }
    }

    # ---------- 回传 compile_commands.json（容器绝对路径改成 Windows 路径）----------
    $remoteCc   = "$BuildDir/compile_commands.json"
    $localCcDir = Join-Path $ProjRoot "cmake-build\arm\$P\$BuildType"
    $localCc    = Join-Path $localCcDir "compile_commands.json"
    $tmpCc      = Join-Path $env:TEMP "uicode-compile_commands.json"

    $prev = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    cmd /c "docker exec $Container cat $remoteCc > ""$tmpCc"""
    $ccErr = $LASTEXITCODE
    $ErrorActionPreference = $prev

    if ($ccErr -eq 0 -and (Test-Path $tmpCc)) {
        New-Item -ItemType Directory -Force -Path $localCcDir | Out-Null
        $text = Get-Content $tmpCc -Raw
        $localFwd = $ProjRoot -replace "\\", "/"
        $text = $text.Replace($RemoteRoot, $localFwd)
        $text = [regex]::Replace($text, '("directory"\s*:\s*")[^"]*(")', ('$1' + $localFwd + '$2'))
        [System.IO.File]::WriteAllText($localCc, $text)
        Write-Host "    OK compile_commands.json -> cmake-build\arm\$P\$BuildType\ (供 IntelliSense 参考)" -ForegroundColor DarkGray
        Remove-Item $tmpCc -Force
    }
}

Write-Host ""
Write-Host "Linux 交叉编译完成：$($Products -join ', ') / $BuildType" -ForegroundColor Green
