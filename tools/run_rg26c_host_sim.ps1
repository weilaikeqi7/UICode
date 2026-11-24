<#
.SYNOPSIS
    一键启动 RG26C 独立可视化主控模拟器 (host_gui.py) 与 RG26C UI 模拟器。
.DESCRIPTION
    打开两个并排桌面窗口（RG26C UI 模拟器 + 9341 主控模拟器测试台），
    当前终端实时输出全部双向 IPC 报文、解码字段与主控处理动作。
#>
param(
    [switch]$NoAutoStart,
    [string]$Exe = "",
    [int]$Port = 29341
)

$ErrorActionPreference = "Stop"
$ProjRoot = (Resolve-Path "$PSScriptRoot\..").Path
$GuiScript = Join-Path $ProjRoot "tools\tests\rg26c_host\host_gui.py"
$DefaultExe = Join-Path $ProjRoot "cmake-build\sim\rg26c\Release\bin\rg26cUiAarch64V01c01Glibc.exe"
$SimExe = if ($Exe) { $Exe } else { $DefaultExe }

if (-not (Test-Path $SimExe)) {
    throw "未找到 RG26C 模拟器可执行文件: $SimExe"
}

$mingwBin = "D:\msys64\ucrt64\bin"
if ((Test-Path $mingwBin) -and ($env:PATH -notlike "*$mingwBin*")) {
    $env:PATH = "$mingwBin;$env:PATH"
}

$argsList = @($GuiScript, "--exe", $SimExe, "--port", "$Port")
if (-not $NoAutoStart) {
    $argsList += "--auto-start"
}

Write-Host "启动 RG26C 9341 主控模拟器 (后台日志将实时输出于此控制台)..." -ForegroundColor Cyan
& python @argsList
