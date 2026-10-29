# 启动模拟器 -> 截取它的窗口 -> 关闭进程。用于自动核对版面。
# 用法: & .\tools\shot_sim.ps1 -Exe (Resolve-Path 'bin\zk1756\xxx.exe') -SimArgs '--mock' -Out '.dsh-tmp\sim.png'
param(
    [Parameter(Mandatory = $true)][string]$Exe,
    [string]$SimArgs = '',
    [Parameter(Mandatory = $true)][string]$Out,
    [int]$WaitSec = 6,
    [string]$Log = ''
)

Add-Type -AssemblyName System.Drawing
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class SimShot {
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left; public int Top; public int Right; public int Bottom; }
}
'@

[void][SimShot]::SetProcessDPIAware()

if ($Log) {
    $logFull = Join-Path (Get-Location) $Log
    $logDir = Split-Path -Parent $logFull
    if ($logDir -and -not (Test-Path $logDir)) { New-Item -ItemType Directory -Path $logDir -Force | Out-Null }
    $proc = Start-Process -FilePath $Exe -ArgumentList $SimArgs -PassThru `
        -RedirectStandardOutput $logFull -RedirectStandardError "$logFull.err"
} else {
    $proc = Start-Process -FilePath $Exe -ArgumentList $SimArgs -PassThru
}
Start-Sleep -Seconds $WaitSec

$hwnd = [IntPtr]::Zero
for ($i = 0; $i -lt 40; $i++) {
    $proc.Refresh()
    if ($proc.HasExited) { Write-Error "simulator exited early (code $($proc.ExitCode))"; exit 3 }
    if ($proc.MainWindowHandle -ne [IntPtr]::Zero) { $hwnd = $proc.MainWindowHandle; break }
    Start-Sleep -Milliseconds 300
}
if ($hwnd -eq [IntPtr]::Zero) {
    if (-not $proc.HasExited) { $proc.Kill() }
    Write-Error "no main window for pid=$($proc.Id)"
    exit 2
}

[void][SimShot]::SetForegroundWindow($hwnd)
Start-Sleep -Milliseconds 900

$rect = New-Object SimShot+RECT
[void][SimShot]::GetWindowRect($hwnd, [ref]$rect)
$w = $rect.Right - $rect.Left
$h = $rect.Bottom - $rect.Top
Write-Output ("window '{0}' {1}x{2} at {3},{4}" -f $proc.MainWindowTitle, $w, $h, $rect.Left, $rect.Top)

$bmp = New-Object System.Drawing.Bitmap $w, $h
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen($rect.Left, $rect.Top, 0, 0, (New-Object System.Drawing.Size $w, $h))
$dir = Split-Path -Parent $Out
if ($dir -and -not (Test-Path $dir)) { New-Item -ItemType Directory -Path $dir -Force | Out-Null }
$full = Join-Path (Get-Location) $Out
$bmp.Save($full, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose()
$bmp.Dispose()

if (-not $proc.HasExited) { $proc.Kill(); [void]$proc.WaitForExit(3000) }
Write-Output "saved: $full"
