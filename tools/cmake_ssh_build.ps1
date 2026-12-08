<#
.SYNOPSIS
    通过 SSH + SCP 在远端 Ubuntu 虚拟机里交叉编译 LVGL UI 工程（Hi3519DV500 / aarch64 glibc V01C01）。

.DESCRIPTION
    · 使用免密 ssh / scp（默认主机别名 my-ubuntu），本地 tar 打包 + scp 同步源码，
      远端 CMake 交叉编译，再通过 scp 拷回可执行产物、构建期生成头文件与 compile_commands.json。
    · 自动探测远端系统环境变量中的交叉编译器（兼容 /etc/environment、/etc/profile、
      ~/.profile 以及写在 ~/.bashrc 中的 PATH）。
    · 首次自动同步远端工具链 sysroot + gcc include-fixed 头文件到本地
      cmake-build\arm\sdk-headers\，并自动改写 compile_commands.json 路径供 Windows clangd 识别。

.EXAMPLE
    .\tools\cmake_ssh_build.ps1 -Product bs7535
    .\tools\cmake_ssh_build.ps1 -Product all -BuildType Debug
    .\tools\cmake_ssh_build.ps1 -Product bs7535 -ClangdMode arm
    .\tools\cmake_ssh_build.ps1 -SyncSysrootOnly
    .\tools\cmake_ssh_build.ps1 -Product bs7535 -CleanOnly
#>
param(
    [ValidateSet("zk1756", "bs7535", "rg26c", "all")]
    [string]$Product = "bs7535",

    [ValidateSet("Release", "Debug")]
    [string]$BuildType = "Release",

    [string]$SshHost = "my-ubuntu",
    [string]$RemoteRoot = "",
    [string]$CrossPrefix = "aarch64-v01c01-linux-gnu-",

    [switch]$Clean,
    [switch]$CleanOnly,
    [switch]$FullSync,
    [switch]$ConfigureOnly,
    [switch]$SyncSysroot,
    [switch]$SyncSysrootOnly,
    [switch]$SkipSysroot,

    [ValidateSet("auto", "arm", "sim", "keep")]
    [string]$ClangdMode = "auto",

    [switch]$LegacyScp,
    [int]$Jobs = 0
)

$ErrorActionPreference = "Stop"
$NL = [Environment]::NewLine

$ProjRoot   = (Resolve-Path "$PSScriptRoot\..").Path
$LocalFwd   = $ProjRoot -replace "\\", "/"
$TmpSyncTar = Join-Path $env:TEMP ("uicode-ssh-sync-{0}.tgz" -f $PID)
$TmpSdkTar  = Join-Path $env:TEMP ("uicode-ssh-sdk-{0}.tgz" -f $PID)

$TargetMap = @{}
foreach ($pmk in (Get-ChildItem (Join-Path $ProjRoot "ui\products\*\product.mk") -ErrorAction SilentlyContinue)) {
    $pname = Split-Path (Split-Path $pmk.FullName -Parent) -Leaf
    foreach ($line in (Get-Content $pmk.FullName)) {
        if ($line -match '^\s*PRODUCT_TARGET\s*=\s*(\S+)') { $TargetMap[$pname] = $Matches[1]; break }
    }
}

$script:RemoteToolchainBin = ""

function Quote-Sh {
    param([string]$Value)
    return "'" + $Value.Replace("'", "'\''") + "'"
}

# PS 5.1 在 ErrorActionPreference=Stop 下会把原生命令 stderr 当成终止错误，这里统一降级后按退出码处理
function Invoke-Native {
    param(
        [string]$Exe,
        [string[]]$ArgList,
        [switch]$Capture
    )

    $prev = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    $captured = $null
    if ($Capture) {
        $captured = & $Exe @ArgList 2>&1
    } else {
        & $Exe @ArgList 2>&1 | ForEach-Object { Write-Host $_ }
    }
    $code = $LASTEXITCODE
    $ErrorActionPreference = $prev

    $outText = ""
    if ($Capture -and $null -ne $captured) {
        $outText = (($captured | ForEach-Object { $_.ToString() }) -join "`n").Trim()
    }
    return @{ Code = $code; Output = $outText }
}

function Invoke-Scp {
    param(
        [string[]]$ScpArgs,
        [switch]$AllowFail
    )

    $base = @("-o", "BatchMode=yes", "-o", "ConnectTimeout=10")
    if ($LegacyScp) { $base = @("-O") + $base }
    $res = Invoke-Native -Exe "scp" -ArgList ($base + $ScpArgs)
    if ($res.Code -ne 0 -and -not $AllowFail) {
        throw ("scp 传输失败 (exit {0}): scp {1}" -f $res.Code, ($ScpArgs -join " "))
    }
    return $res.Code
}

function Invoke-Remote {
    param(
        [string]$Script,
        [switch]$Capture,
        [switch]$AllowFail,
        [switch]$NoPathPrepend
    )

    $body = $Script -replace "\r\n", "\n"
    if (-not $NoPathPrepend -and -not [string]::IsNullOrWhiteSpace($script:RemoteToolchainBin)) {
        $body = ("export PATH={0}:`"`$PATH`"`n" -f (Quote-Sh $script:RemoteToolchainBin)) + $body
    }
    $b64 = [Convert]::ToBase64String([System.Text.Encoding]::UTF8.GetBytes($body))
    $remoteCmd = "printf %s $b64 | base64 -d | bash -l -s"

    $res = Invoke-Native -Exe "ssh" -ArgList @("-o", "BatchMode=yes", "-o", "ConnectTimeout=10", $SshHost, $remoteCmd) -Capture:$Capture
    if ($res.Code -ne 0 -and -not $AllowFail) {
        $detail = if ($res.Output) { $NL + $res.Output } else { "" }
        throw ("远端 SSH 命令失败 (exit {0}):{1}{2}{3}" -f $res.Code, $NL, $body, $detail)
    }
    return $res
}

function Rewrite-CompileCommandsJson {
    param(
        [string]$RawText,
        [string]$RemoteBuildDir,
        [string]$RemoteSourceDir,
        [string]$LocalBuildDirFwd,
        [string]$LocalSourceDirFwd
    )

    # 先替换更长的远端构建目录，再替换远端源码根目录，最后统一 directory 为本地存在的仓库根路径
    $text = $RawText.Replace($RemoteBuildDir, $LocalBuildDirFwd)
    $text = $text.Replace($RemoteSourceDir, $LocalSourceDirFwd)
    $text = [regex]::Replace($text, '("directory"\s*:\s*")[^"]*(")', ('$1' + $LocalSourceDirFwd + '$2'))
    return $text
}

function Sync-SdkHeaders {
    param(
        [string]$RemoteBaseDir,
        [string]$LocalSdkDir
    )

    Write-Host "[Sysroot] 从 $SshHost 同步交叉工具链头文件 -> cmake-build\arm\sdk-headers\ ..." -ForegroundColor Cyan
    $remotePkg = "$RemoteBaseDir/.sdk-headers.tgz"
    $qCc  = Quote-Sh ($CrossPrefix + "gcc")
    $qDir = Quote-Sh $RemoteBaseDir
    $qPkg = Quote-Sh $remotePkg

    $packScript = @"
set -e
mkdir -p $qDir
CC_BIN=$qCc
SYSROOT="`$(`$CC_BIN -print-sysroot 2>/dev/null || true)"
SYS_INC=""
if [ -n "`$SYSROOT" ] && [ -d "`$SYSROOT/usr/include" ]; then
    SYS_INC="`$SYSROOT/usr/include"
elif [ -n "`$SYSROOT" ] && [ -d "`$SYSROOT/include" ]; then
    SYS_INC="`$SYSROOT/include"
else
    SYS_INC="`$(echo | `$CC_BIN -E -x c - -v 2>&1 | awk '/#include <\.\.\.> search starts here:/{f=1;next} /End of search list/{f=0} f{gsub(/^[ \t]+/, ""); print}' | grep -v 'include-fixed' | tail -n 1)"
fi
if [ -z "`$SYS_INC" ] || [ ! -d "`$SYS_INC" ]; then
    echo "ERROR: cannot locate sysroot include directory for `$CC_BIN (sysroot='`$SYSROOT')" >&2
    exit 1
fi
INC_FIXED="`$(`$CC_BIN -print-file-name=include-fixed 2>/dev/null || true)"
if [ -z "`$INC_FIXED" ] || [ ! -d "`$INC_FIXED" ]; then
    INC_FIXED="`$(`$CC_BIN -print-file-name=include 2>/dev/null || true)"
fi

STAGE="`$(mktemp -d)"
trap 'rm -rf "`$STAGE"' EXIT
mkdir -p "`$STAGE/sysroot/include" "`$STAGE/gcc/include-fixed"

(tar -chf - -C "`$SYS_INC" . 2>/dev/null || tar -cf - -C "`$SYS_INC" .) | tar -xf - -C "`$STAGE/sysroot/include"
if [ -n "`$INC_FIXED" ] && [ -d "`$INC_FIXED" ]; then
    (tar -chf - -C "`$INC_FIXED" . 2>/dev/null || tar -cf - -C "`$INC_FIXED" .) | tar -xf - -C "`$STAGE/gcc/include-fixed"
fi
tar -czf $qPkg -C "`$STAGE" sysroot gcc
echo "SYS_INC=`$SYS_INC"
echo "INC_FIXED=`$INC_FIXED"
"@

    $r = Invoke-Remote $packScript -Capture
    if ($r.Output) {
        $r.Output -split "`n" | ForEach-Object { Write-Host ("    " + $_) -ForegroundColor DarkGray }
    }

    if (Test-Path $TmpSdkTar) { Remove-Item $TmpSdkTar -Force }
    try {
        Invoke-Scp @("${SshHost}:${remotePkg}", $TmpSdkTar) | Out-Null
        Invoke-Remote ("rm -f " + $qPkg) -AllowFail | Out-Null

        if (Test-Path $LocalSdkDir) { Remove-Item -Recurse -Force $LocalSdkDir }
        New-Item -ItemType Directory -Force -Path $LocalSdkDir | Out-Null
        $tarRes = Invoke-Native -Exe "tar" -ArgList @("-xzf", $TmpSdkTar, "-C", $LocalSdkDir)
        if ($tarRes.Code -ne 0) { throw "本地解包 sysroot 头文件失败: $LocalSdkDir" }
    }
    finally {
        if (Test-Path $TmpSdkTar) { Remove-Item $TmpSdkTar -Force }
    }

    $stdioCheck = Join-Path $LocalSdkDir "sysroot\include\stdio.h"
    if (Test-Path $stdioCheck) {
        Write-Host "    OK sysroot 头文件已就绪 -> $LocalSdkDir" -ForegroundColor Green
    } else {
        Write-Warning "sysroot 已解包到 $LocalSdkDir，但未检测到 sysroot\include\stdio.h，请检查远端工具链目录结构"
    }
}

function Write-ClangdConfig {
    param(
        [string]$Mode,
        [string]$DefaultProduct,
        [string]$CfgBuildType,
        [string]$LocalSdkDir
    )

    if ($Mode -eq "keep") { return }

    $clangdFile = Join-Path $ProjRoot ".clangd"
    $simCc = Join-Path $ProjRoot "cmake-build\sim\$DefaultProduct\$CfgBuildType\compile_commands.json"

    $effectiveMode = $Mode
    if ($Mode -eq "auto") {
        if (Test-Path $simCc) {
            Write-Host "    [clangd] 检测到本地模拟器数据库 ($simCc)，保持当前混合模式 .clangd 不变" -ForegroundColor DarkGray
            return
        }
        $effectiveMode = "arm"
        Write-Host "    [clangd] 未检测到本地模拟器编译数据库，自动写入纯 ARM 模式 .clangd -> cmake-build/arm/$DefaultProduct/$CfgBuildType" -ForegroundColor Cyan
    }

    $sdkFwd = $LocalSdkDir -replace "\\", "/"
    if ($effectiveMode -eq "arm") {
        $content = @"
# 由 tools/cmake_ssh_build.ps1 自动生成（纯 ARM 模式，适合无 Windows 模拟器的内网环境）
# 1) 默认共享模块编译数据库 + ARM 交叉工具链 sysroot 头文件
CompileFlags:
  CompilationDatabase: cmake-build/arm/$DefaultProduct/$CfgBuildType
  Add:
    - --target=aarch64-linux-gnu
    - -nostdlibinc
    - -D__aarch64__
    - -D__linux__
    - -isystem$sdkFwd/gcc/include-fixed
    - -isystem$sdkFwd/sysroot/include
  Remove:
    - -mcpu=cortex-a55
    - -fno-aggressive-loop-optimizations

---
# 2) 按产品目录自动切换 ARM 编译数据库
If:
  PathMatch: ui/products/zk1756/.*
CompileFlags:
  CompilationDatabase: cmake-build/arm/zk1756/$CfgBuildType

---
If:
  PathMatch: ui/products/bs7535/.*
CompileFlags:
  CompilationDatabase: cmake-build/arm/bs7535/$CfgBuildType

---
If:
  PathMatch: ui/products/rg26c/.*
CompileFlags:
  CompilationDatabase: cmake-build/arm/rg26c/$CfgBuildType

---
# 3) X-Macro 清单 request_list.h 单独索引时注入空替身宏，避免编辑器假报错
If:
  PathMatch: ui/ipc/client/request_list\.h
CompileFlags:
  Add: -DUI_IPC_XMACRO_STUB
"@
        [System.IO.File]::WriteAllText($clangdFile, ($content -replace "\r\n", "`n") + "`n", (New-Object System.Text.UTF8Encoding($false)))
        Write-Host "    OK 已更新 .clangd (arm 模式)" -ForegroundColor Green
    }
    elseif ($effectiveMode -eq "sim") {
        $content = @"
# 1) 默认按 $DefaultProduct Windows 模拟器编译数据库（共享模块：ui/base, ui/ipc, ui/kit, ui/app）
CompileFlags:
  CompilationDatabase: cmake-build/sim/$DefaultProduct/$CfgBuildType

---
# 2) 按产品目录自动切换编译数据库
If:
  PathMatch: ui/products/zk1756/.*
CompileFlags:
  CompilationDatabase: cmake-build/sim/zk1756/$CfgBuildType

---
If:
  PathMatch: ui/products/bs7535/.*
CompileFlags:
  CompilationDatabase: cmake-build/sim/bs7535/$CfgBuildType

---
If:
  PathMatch: ui/products/rg26c/.*
CompileFlags:
  CompilationDatabase: cmake-build/sim/rg26c/$CfgBuildType

---
# 3) Linux/ARM 专属文件（linux_main.c, linux_fbdev.c, sysv_transport.c）：补充 aarch64 目标与 SDK sysroot 头文件
If:
  PathMatch:
    - ui/app/linux_.*
    - ui/app/runtime_linux\.c
    - ui/ipc/transport/sysv_transport\.c
CompileFlags:
  CompilationDatabase: cmake-build/arm/$DefaultProduct/$CfgBuildType
  Add:
    - --target=aarch64-linux-gnu
    - -nostdlibinc
    - -D__aarch64__
    - -D__linux__
    - -isystemcmake-build/arm/sdk-headers/gcc/include-fixed
    - -isystemcmake-build/arm/sdk-headers/sysroot/include
    - -isystemE:/Hi3519DV500/sdk-headers/gcc/include-fixed
    - -isystemE:/Hi3519DV500/sdk-headers/sysroot/include
    - -isystemE:/hi3519-dv500/sdk-headers/gcc/include-fixed
    - -isystemE:/hi3519-dv500/sdk-headers/sysroot/include
  Remove:
    - -mcpu=cortex-a55
    - -fno-aggressive-loop-optimizations

---
# 4) X-Macro 清单 request_list.h 不是独立翻译单元：三个展开宏由包含方
#    （client.h / client.c）在 #include 之前定义。clangd 把该头文件当主文件
#    单独解析时宏未定义，会报一堆 Type specifier missing 假错误。这里注入
#    UI_IPC_XMACRO_STUB，让清单里自带的空替身宏生效 —— 只影响编辑器解析，
#    真实构建不定义该宏，所以不会掩盖“包含方忘了定义宏”的真实错误。
If:
  PathMatch: ui/ipc/client/request_list\.h
CompileFlags:
  Add: -DUI_IPC_XMACRO_STUB
"@
        [System.IO.File]::WriteAllText($clangdFile, ($content -replace "\r\n", "`n") + "`n", (New-Object System.Text.UTF8Encoding($false)))
        Write-Host "    OK 已更新 .clangd (sim 混合模式)" -ForegroundColor Green
    }
}

function Send-Tree {
    param(
        [string]$RemoteBaseDir,
        [string[]]$Entries
    )

    if (Test-Path $TmpSyncTar) { Remove-Item $TmpSyncTar -Force }
    try {
        $tarArgs = @("-czf", $TmpSyncTar, "--exclude=*/fonts", "--exclude=*/images", "--exclude=*/mock_thumbs", "-C", $ProjRoot) + $Entries
        $tarRes = Invoke-Native -Exe "tar" -ArgList $tarArgs
        if ($tarRes.Code -ne 0) { throw "本地 tar 打包失败" }

        $sizeMb = [math]::Round((Get-Item $TmpSyncTar).Length / 1MB, 1)
        $remotePkg = "$RemoteBaseDir/.sync.tgz"
        Invoke-Remote ("mkdir -p " + (Quote-Sh $RemoteBaseDir)) | Out-Null
        Invoke-Scp @($TmpSyncTar, "${SshHost}:${remotePkg}") | Out-Null
        Invoke-Remote ("tar -xzf " + (Quote-Sh $remotePkg) + " -C " + (Quote-Sh $RemoteBaseDir) + " && rm -f " + (Quote-Sh $remotePkg)) | Out-Null

        Write-Host ("    OK scp 已同步 {0}  ({1} MB)" -f ($Entries -join " + "), $sizeMb) -ForegroundColor Green
    }
    finally {
        if (Test-Path $TmpSyncTar) { Remove-Item $TmpSyncTar -Force }
    }
}

# ---------- 开跑前自检：SSH、远端 $HOME、cmake 与交叉编译器 ----------
$homeProbe = Invoke-Remote 'printf "__HOME__=%s__END__\n" "$HOME"' -Capture -NoPathPrepend -AllowFail
if ($homeProbe.Code -ne 0 -or $homeProbe.Output -notmatch '__HOME__=(.+?)__END__') {
    throw ("无法通过免密 SSH 连接到 {0}。请确认 `ssh {0}` 可直接登录且 ~/.ssh/config 与私钥配置正常。{1}{2}" -f $SshHost, $NL, $homeProbe.Output)
}
$RemoteHome = $Matches[1].Trim()

if ([string]::IsNullOrWhiteSpace($RemoteRoot)) {
    $RemoteRoot = "$RemoteHome/uicode"
} elseif ($RemoteRoot.StartsWith("~/")) {
    $RemoteRoot = "$RemoteHome/" + $RemoteRoot.Substring(2)
}
$RemoteRoot = $RemoteRoot.TrimEnd("/")

$ccName = $CrossPrefix + "gcc"
$qCcName = Quote-Sh $ccName
$gccProbeScript = @"
GCC_PATH="`$(command -v $qCcName 2>/dev/null || true)"
if [ -z "`$GCC_PATH" ] && [ -x "/opt/toolchain/bin/$ccName" ]; then
    GCC_PATH="/opt/toolchain/bin/$ccName"
fi
if [ -z "`$GCC_PATH" ]; then
    GCC_PATH="`$(bash -ic "command -v $qCcName 2>/dev/null || true" </dev/null 2>/dev/null | tail -n 1 || true)"
fi
CMAKE_PATH="`$(command -v cmake 2>/dev/null || true)"
if [ -z "`$CMAKE_PATH" ] && [ -x "/usr/local/bin/cmake" ]; then
    CMAKE_PATH="/usr/local/bin/cmake"
fi
NPROC="`$(nproc 2>/dev/null || echo 4)"
printf "__GCC__=%s__END__\n" "`$GCC_PATH"
printf "__CMAKE__=%s__END__\n" "`$CMAKE_PATH"
printf "__NPROC__=%s__END__\n" "`$NPROC"
"@

$toolProbe = Invoke-Remote $gccProbeScript -Capture -NoPathPrepend
$remoteGcc   = if ($toolProbe.Output -match '__GCC__=(.*?)__END__')   { $Matches[1].Trim() } else { "" }
$remoteCmake = if ($toolProbe.Output -match '__CMAKE__=(.*?)__END__') { $Matches[1].Trim() } else { "" }
$remoteNproc = if ($toolProbe.Output -match '__NPROC__=(\d+)__END__') { [int]$Matches[1] }   else { 4 }

if ([string]::IsNullOrWhiteSpace($remoteGcc)) {
    throw ("远端主机 {0} 未找到交叉编译器 {1}。请确认工具链路径已配置在 /etc/environment、/etc/profile.d/*.sh、~/.profile 或 ~/.bashrc 中。" -f $SshHost, $ccName)
}
if ([string]::IsNullOrWhiteSpace($remoteCmake) -and -not $CleanOnly -and -not $SyncSysrootOnly) {
    throw ("远端主机 {0} 未找到 cmake，请在 Ubuntu 上安装 cmake 或将其加入 PATH。" -f $SshHost)
}

$gccSlash = $remoteGcc.LastIndexOf("/")
if ($gccSlash -gt 0) {
    $script:RemoteToolchainBin = $remoteGcc.Substring(0, $gccSlash)
}

if ($Jobs -le 0) {
    $Jobs = [Math]::Max(1, [Math]::Min(8, $remoteNproc))
}

$Products      = if ($Product -eq "all") { @("zk1756", "bs7535", "rg26c") } else { @($Product) }
$DefaultProd   = if ($Product -eq "all") { "bs7535" } else { $Product }
$LocalBinRoot  = Join-Path $ProjRoot "cmake-build\arm"
$LocalSdkDir   = Join-Path $LocalBinRoot "sdk-headers"

Write-Host ""
Write-Host "SSH 主机 $SshHost ($RemoteRoot) | 产品 $($Products -join ',') | $BuildType | -j$Jobs" -ForegroundColor Cyan
Write-Host "    编译器 : $remoteGcc" -ForegroundColor DarkGray

# ---------- 仅同步 sysroot ----------
if ($SyncSysrootOnly) {
    Sync-SdkHeaders -RemoteBaseDir $RemoteRoot -LocalSdkDir $LocalSdkDir
    Write-ClangdConfig -Mode $ClangdMode -DefaultProduct $DefaultProd -CfgBuildType $BuildType -LocalSdkDir $LocalSdkDir
    Write-Host "Sysroot 头文件同步完成。" -ForegroundColor Green
    return
}

# ---------- 清理 ----------
if ($Clean -or $CleanOnly) {
    foreach ($P in $Products) {
        Write-Host "[Clean] Ubuntu SSH $P ($BuildType) ..." -ForegroundColor Cyan
        Invoke-Remote ("rm -rf " + (Quote-Sh "$RemoteRoot/build-$P-$BuildType")) -AllowFail | Out-Null

        $localProdDir = Join-Path $LocalBinRoot "$P\$BuildType"
        foreach ($rel in @("bin", "gen", "compile_commands.json")) {
            $item = Join-Path $localProdDir $rel
            if (Test-Path $item) { Remove-Item -Recurse -Force $item }
        }
    }
}

if ($CleanOnly) {
    Write-Host "SSH 远端与本地产物清理完成 ($Product, $BuildType)." -ForegroundColor Green
    return
}

# ---------- 首次或显式同步 sysroot 头文件（供 clangd 使用）----------
$needSysroot = $SyncSysroot -or (-not $SkipSysroot -and -not (Test-Path (Join-Path $LocalSdkDir "sysroot\include\stdio.h")))
if ($needSysroot) {
    Sync-SdkHeaders -RemoteBaseDir $RemoteRoot -LocalSdkDir $LocalSdkDir
}

# ---------- 同步源码 ----------
# 同步 ui/ 前先清空远端旧 ui/，防止删改或重构文件后残留旧源码
Invoke-Remote ("rm -rf " + (Quote-Sh "$RemoteRoot/ui")) -AllowFail | Out-Null
$treeProbe = Invoke-Remote ("test -f " + (Quote-Sh "$RemoteRoot/lvgl/lvgl.h") + " && test -f " + (Quote-Sh "$RemoteRoot/freetype/include/ft2build.h") + " && echo YES || echo NO") -Capture
if ($FullSync -or $treeProbe.Output -ne "YES") {
    Write-Host "[1/3] 全量同步 lvgl + freetype + ui ..." -ForegroundColor Cyan
    Send-Tree -RemoteBaseDir $RemoteRoot -Entries @("CMakeLists.txt", "cmake", "lv_conf.h", "hi3519-toolchain.cmake", "freetype", "lvgl", "ui")
} else {
    Write-Host "[1/3] 增量同步 ui + 顶层 cmake ..." -ForegroundColor Cyan
    Send-Tree -RemoteBaseDir $RemoteRoot -Entries @("CMakeLists.txt", "cmake", "lv_conf.h", "hi3519-toolchain.cmake", "ui")
}

# ---------- 逐产品交叉编译 + scp 拷回产物与 compile_commands.json ----------
$qCmake = Quote-Sh $remoteCmake
$qCross = Quote-Sh $CrossPrefix

foreach ($P in $Products) {
    $RemoteBuildDir = "$RemoteRoot/build-$P-$BuildType"
    $LocalBuildDir  = Join-Path $LocalBinRoot "$P\$BuildType"
    $LocalBinDir    = Join-Path $LocalBuildDir "bin"
    $LocalGenDir    = Join-Path $LocalBuildDir "gen\ui_build"
    $BinName        = $TargetMap[$P]

    $qRemoteRoot  = Quote-Sh $RemoteRoot
    $qRemoteBuild = Quote-Sh $RemoteBuildDir
    $qToolchain   = Quote-Sh "$RemoteRoot/hi3519-toolchain.cmake"

    Write-Host "[2/3] Ubuntu 交叉编译 PRODUCT=$P ($BuildType) ..." -ForegroundColor Cyan
    $cfgScript = @"
set -e
cd $qRemoteRoot
if [ ! -f $qRemoteBuild/Makefile ]; then
    $qCmake -S $qRemoteRoot -B $qRemoteBuild \
        -DCMAKE_BUILD_TYPE=$BuildType \
        -DCMAKE_TOOLCHAIN_FILE=$qToolchain \
        -DCROSS_COMPILE=$qCross \
        -DPRODUCT=$P \
        -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
fi
"@
    Invoke-Remote $cfgScript | Out-Null

    if (-not $ConfigureOnly) {
        Invoke-Remote ("set -e; $qCmake --build $qRemoteBuild -j$Jobs") | Out-Null

        Write-Host "[3/3] scp 拷回产物 -> cmake-build\arm\$P\$BuildType\bin\ ..." -ForegroundColor Cyan
        New-Item -ItemType Directory -Force -Path $LocalBinDir | Out-Null
        Invoke-Scp @("${SshHost}:${RemoteBuildDir}/bin/${BinName}", "$LocalBinDir\") | Out-Null

        $exe = Join-Path $LocalBinDir $BinName
        if (Test-Path $exe) {
            $mb = [math]::Round((Get-Item $exe).Length / 1MB, 2)
            Write-Host ("    OK {0}  ({1} MB)" -f $exe, $mb) -ForegroundColor Green
        } else {
            Write-Warning "没找到产物 $exe"
        }

        # 顺手拷回构建期生成的 build_time_gen.h，消除 clangd 索引 build_info.c 时的缺失告警
        New-Item -ItemType Directory -Force -Path $LocalGenDir | Out-Null
        Invoke-Scp @("${SshHost}:${RemoteBuildDir}/gen/ui_build/build_time_gen.h", "$LocalGenDir\") -AllowFail | Out-Null
    }

    # 拷回 compile_commands.json 并改写远端路径为本地 Windows 路径
    $localCc = Join-Path $LocalBuildDir "compile_commands.json"
    $tmpCc   = Join-Path $env:TEMP ("uicode-ssh-cc-{0}-{1}.json" -f $P, $PID)
    if (Test-Path $tmpCc) { Remove-Item $tmpCc -Force }

    $ccCode = Invoke-Scp @("${SshHost}:${RemoteBuildDir}/compile_commands.json", $tmpCc) -AllowFail
    if ($ccCode -eq 0 -and (Test-Path $tmpCc)) {
        New-Item -ItemType Directory -Force -Path $LocalBuildDir | Out-Null
        $localBuildFwd = $LocalBuildDir -replace "\\", "/"
        $rawText = Get-Content $tmpCc -Raw
        $rewritten = Rewrite-CompileCommandsJson `
            -RawText $rawText `
            -RemoteBuildDir $RemoteBuildDir `
            -RemoteSourceDir $RemoteRoot `
            -LocalBuildDirFwd $localBuildFwd `
            -LocalSourceDirFwd $LocalFwd
        [System.IO.File]::WriteAllText($localCc, $rewritten, (New-Object System.Text.UTF8Encoding($false)))
        Remove-Item $tmpCc -Force
        Write-Host "    OK compile_commands.json -> cmake-build\arm\$P\$BuildType\ (供 clangd 识别)" -ForegroundColor DarkGray
    } else {
        Write-Warning "未能拷回 compile_commands.json ($RemoteBuildDir/compile_commands.json)"
    }
}

Write-ClangdConfig -Mode $ClangdMode -DefaultProduct $DefaultProd -CfgBuildType $BuildType -LocalSdkDir $LocalSdkDir

Write-Host ""
Write-Host "Ubuntu SSH 交叉编译完成：$($Products -join ', ') / $BuildType" -ForegroundColor Green
