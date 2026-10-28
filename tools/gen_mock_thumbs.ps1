# 生成 mock 缩略图（10~12），风格与 mock_thumbs 里已有的 01~09 一致：
# 2x2 分块 + 细白分隔线 + 角落白色方块（用来一眼看出卡片序号）。
# 用法: & .\tools\gen_mock_thumbs.ps1
Add-Type -AssemblyName System.Drawing

$targets = @(
    @{ Dir = 'ui\product\zk1756\mock_thumbs'; W = 160; H = 120 },
    @{ Dir = 'ui\product\bs7535\mock_thumbs'; W = 200; H = 150 }
)

# 10~12 各一个色调；08 绿的、09 灰的都已经有了，这里避开。
$colors = @(
    @{ Index = 10; Base = @(192, 96, 24); Marker = 'TopLeft' },
    @{ Index = 11; Base = @(46, 110, 142); Marker = 'TopRight' },
    @{ Index = 12; Base = @(122, 82, 48); Marker = 'BottomLeft' }
)

$enc = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() |
       Where-Object { $_.MimeType -eq 'image/jpeg' }
$encParams = New-Object System.Drawing.Imaging.EncoderParameters 1
$encParams.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter(
    [System.Drawing.Imaging.Encoder]::Quality, [int64]92)

foreach ($t in $targets) {
    foreach ($c in $colors) {
        $w = $t.W; $h = $t.H
        $bmp = New-Object System.Drawing.Bitmap $w, $h
        $g = [System.Drawing.Graphics]::FromImage($bmp)
        $g.SmoothingMode = 'None'

        $base = [System.Drawing.Color]::FromArgb($c.Base[0], $c.Base[1], $c.Base[2])
        $g.Clear($base)

        # 四个分块：左上/右下略亮，右上/左下略暗，模拟原图的深浅四宫格。
        $half = [int]($w / 2)
        $halfH = [int]($h / 2)
        $light = [System.Drawing.Color]::FromArgb(255,
            [Math]::Min(255, $c.Base[0] + 34),
            [Math]::Min(255, $c.Base[1] + 34),
            [Math]::Min(255, $c.Base[2] + 34))
        $dark = [System.Drawing.Color]::FromArgb(255,
            [Math]::Max(0, $c.Base[0] - 40),
            [Math]::Max(0, $c.Base[1] - 40),
            [Math]::Max(0, $c.Base[2] - 40))

        $brushLight = New-Object System.Drawing.SolidBrush $light
        $brushDark = New-Object System.Drawing.SolidBrush $dark
        $g.FillRectangle($brushLight, 0, 0, $half, $halfH)
        $g.FillRectangle($brushDark, $half, $halfH, $w - $half, $h - $halfH)

        # 中缝白线
        $penLine = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(235, 245, 245, 245)), 2
        $g.DrawLine($penLine, $half, 0, $half, $h)
        $g.DrawLine($penLine, 0, $halfH, $w, $halfH)

        # 角落标记块（不同位置 = 不同序号，便于核对网格换行顺序）
        $m = [int]($w * 0.15)
        switch ($c.Marker) {
            'TopLeft' { $mx = 0; $my = 0 }
            'TopRight' { $mx = $w - $m; $my = 0 }
            'BottomLeft' { $mx = 0; $my = $h - $m }
            default { $mx = $w - $m; $my = $h - $m }
        }
        $brushWhite = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::White)
        $g.FillRectangle($brushWhite, $mx, $my, $m, $m)

        $g.Dispose()

        $path = Join-Path $t.Dir ('mock_{0:D2}.jpg' -f $c.Index)
        $bmp.Save((Join-Path (Get-Location) $path), $enc, $encParams)
        $bmp.Dispose()

        $brushLight.Dispose(); $brushDark.Dispose(); $brushWhite.Dispose(); $penLine.Dispose()
        Write-Output ("wrote {0} ({1}x{2})" -f $path, $w, $h)
    }
}
$encParams.Dispose()
