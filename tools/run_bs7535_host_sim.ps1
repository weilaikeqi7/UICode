<#
.SYNOPSIS
    一键启动 BS7535 独立可视化主控模拟器 (host_gui.py) 与 BS7535 UI 模拟器。
.DESCRIPTION
    打开 BS7535 UI 模拟器（1280x1024）与 9341 主控模拟器测试台，
    当前终端实时输出全部双向 IPC 报文、解码字段与主控处理动作。
#>
param(
    [switch]$NoAutoStart,
    [string]$Exe = "",
    [int]$Port = 29342
)

$ErrorActionPreference = "Stop"
$ProjRoot = (Resolve-Path "$PSScriptRoot\..").Path
$GuiScript = Join-Path $ProjRoot "tools\tests\bs7535_host\host_gui.py"
$DefaultExe = Join-Path $ProjRoot "cmake-build\sim\bs7535\Release\bin\bs7535UiAarch64V01c01Glibc.exe"
$SimExe = if ($Exe) { $Exe } else { $DefaultExe }

if (-not (Test-Path $SimExe)) {
    throw "未找到 BS7535 模拟器可执行文件: $SimExe"
}

$mingwBin = "D:\msys64\ucrt64\bin"
if ((Test-Path $mingwBin) -and ($env:PATH -notlike "*$mingwBin*")) {
    $env:PATH = "$mingwBin;$env:PATH"
}

$argsList = @($GuiScript, "--exe", $SimExe, "--port", "$Port")
if (-not $NoAutoStart) {
    $argsList += "--auto-start"
}

Write-Host "启动 BS7535 9341 主控模拟器 (后台日志将实时输出于此控制台)..." -ForegroundColor Cyan
& python @argsList
