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
Add-Type -AssemblyName System.Windows.Forms
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class SimShot {
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr after, int x, int y, int cx, int cy, uint flags);
    [DllImport("user32.dll")] public static extern int GetSystemMetrics(int index);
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
# 窗口比屏幕高时（例如 1280x1024 的 BS7535 在 1080 高的桌面上），底部会被
# 任务栏/屏幕下缘挡住，CopyFromScreen 只能抓到被遮挡后的像素。把窗口整体上移，
# 让它完整落在屏幕内再抓，否则状态栏这类贴底元素量不准。
# 注意不能用 System.Windows.Forms.Screen.WorkingArea：在这个进程里它返回 0，
# 会把窗口直接移到屏幕外，抓出一张全白的图。
$screenH = [SimShot]::GetSystemMetrics(1)   # SM_CYSCREEN
$taskbar = 48
if ($screenH -gt 0 -and $rect.Bottom -gt ($screenH - $taskbar)) {
    $newTop = $screenH - $taskbar - $h
    if ($newTop -gt ($rect.Top - 1)) { $newTop = $rect.Top }  # 只在确有需要时上移
    [void][SimShot]::SetWindowPos($hwnd, [IntPtr]::Zero, $rect.Left, $newTop, 0, 0, 0x0001 -bor 0x0004)
    Start-Sleep -Milliseconds 400
    [void][SimShot]::GetWindowRect($hwnd, [ref]$rect)
}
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
