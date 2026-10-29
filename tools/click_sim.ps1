# Start the RG26C simulator, click the on-screen key panel with a real mouse, then screenshot.
#
# shot_sim.ps1 only injects --keys, which goes through lv_port_indev_simulate_key().
# The on-screen panel goes through simulator_key_clicked() instead, and the two can
# behave differently, so this script clicks for real.
#
# Panel geometry (simulator.c:create_simulator_key_buttons):
#   lv_obj_align(panel, LV_ALIGN_BOTTOM_LEFT, 4, -8), height 58, pad 6, column gap 6,
#   button height 42: UP 72 wide, ENTER 92 wide, DOWN 72 wide.
#   Client coords for a 768px tall canvas: UP(46,729) ENTER(134,729) DOWN(222,729)
#
# Usage:
#   & .\tools\click_sim.ps1 -Exe (Resolve-Path 'bin\rg26c\rg26cUiAarch64V01c01Glibc.exe') `
#     -SimArgs '-l 0 --mock' -Clicks '222,729;134,729' -Out '.dsh-tmp\x.png'
param(
    [Parameter(Mandatory = $true)][string]$Exe,
    [string]$SimArgs = '-l 0 --mock',
    [Parameter(Mandatory = $true)][string]$Clicks,
    [string]$Out = '',
    [int]$WaitSec = 6,
    [int]$ClickDelayMs = 600,
    [string]$Log = ''
)

Add-Type -AssemblyName System.Drawing
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class SimClick {
    [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] public static extern void mouse_event(uint f, uint dx, uint dy, uint d, UIntPtr extra);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left; public int Top; public int Right; public int Bottom; }
    [StructLayout(LayoutKind.Sequential)] public struct POINT { public int X; public int Y; }
}
'@

[void][SimClick]::SetProcessDPIAware()

if ($Log) {
    $logFull = Join-Path (Get-Location) $Log
    $logDir = Split-Path -Parent $logFull
    if ($logDir -and -not (Test-Path $logDir)) { New-Item -ItemType Directory -Path $logDir -Force | Out-Null }
    $proc = Start-Process -FilePath $Exe -ArgumentList $SimArgs -PassThru `
        -RedirectStandardOutput $logFull -RedirectStandardError "$logFull.err"
} else {
    $proc = Start-Process -FilePath $Exe -ArgumentList $SimArgs -PassThru
}

try {
    $hwnd = [IntPtr]::Zero
    for ($i = 0; $i -lt 40; $i++) {
        $proc.Refresh()
        if ($proc.HasExited) { throw "simulator exited early (code $($proc.ExitCode))" }
        if ($proc.MainWindowHandle -ne [IntPtr]::Zero) { $hwnd = $proc.MainWindowHandle; break }
        Start-Sleep -Milliseconds 300
    }
    if ($hwnd -eq [IntPtr]::Zero) { throw 'no main window' }

    [void][SimClick]::SetForegroundWindow($hwnd)
    Start-Sleep -Seconds $WaitSec

    foreach ($pair in $Clicks.Split(';')) {
        if ([string]::IsNullOrWhiteSpace($pair)) { continue }
        $xy = $pair.Split(',')
        $pt = New-Object SimClick+POINT
        $pt.X = [int]$xy[0]; $pt.Y = [int]$xy[1]
        [void][SimClick]::ClientToScreen($hwnd, [ref]$pt)
        [void][SimClick]::SetCursorPos($pt.X, $pt.Y)
        Start-Sleep -Milliseconds 120
        [SimClick]::mouse_event(0x0002, 0, 0, 0, [UIntPtr]::Zero)   # LEFTDOWN
        Start-Sleep -Milliseconds 60
        [SimClick]::mouse_event(0x0004, 0, 0, 0, [UIntPtr]::Zero)   # LEFTUP
        Write-Output ("clicked client({0},{1}) -> screen({2},{3})" -f $xy[0], $xy[1], $pt.X, $pt.Y)
        Start-Sleep -Milliseconds $ClickDelayMs
    }

    Start-Sleep -Milliseconds 900

    if ($Out) {
        $rect = New-Object SimClick+RECT
        [void][SimClick]::GetClientRect($hwnd, [ref]$rect)
        $origin = New-Object SimClick+POINT
        $origin.X = 0; $origin.Y = 0
        [void][SimClick]::ClientToScreen($hwnd, [ref]$origin)
        $w = $rect.Right - $rect.Left
        $h = $rect.Bottom - $rect.Top
        $bmp = New-Object System.Drawing.Bitmap $w, $h
        $g = [System.Drawing.Graphics]::FromImage($bmp)
        $g.CopyFromScreen($origin.X, $origin.Y, 0, 0, (New-Object System.Drawing.Size $w, $h))
        $dir = Split-Path -Parent $Out
        if ($dir -and -not (Test-Path $dir)) { New-Item -ItemType Directory -Path $dir -Force | Out-Null }
        $full = Join-Path (Get-Location) $Out
        $bmp.Save($full, [System.Drawing.Imaging.ImageFormat]::Png)
        $g.Dispose(); $bmp.Dispose()
        Write-Output "saved: $full ($w x $h)"
    }
}
finally {
    if (-not $proc.HasExited) { $proc.Kill(); [void]$proc.WaitForExit(3000) }
}
