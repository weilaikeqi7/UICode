<#
.SYNOPSIS
    在 Windows 上用 MinGW-w64 构建 LVGL 模拟器（SDL2 窗口），可直接运行调试。

.DESCRIPTION
    · 不再硬编码工具链路径：按 -ToolchainRoot > D:\msys64\ucrt64 > C:\msys64\ucrt64 >
      D:\msys64\mingw64 > CLion 自带 mingw > PATH 的顺序自动探测，找不到时给出安装指引。
    · SDL2 按 -SdlRoot > 工具链根 > D:\libs\SDL2\x86_64-w64-mingw32 探测，要求存在
      lib\cmake\SDL2\SDL2Config.cmake（顶层 CMakeLists 用的是 find_package(SDL2 CONFIG)）。
    · 构建目录 cmake-build\sim\<产品>\<BuildType>，产物在 cmake-build\sim\<产品>\<BuildType>\bin\，SDL2.dll 自动拷到旁边。

.EXAMPLE
    .\tools\cmake_win_sim.ps1 -Product bs7535
    .\tools\cmake_win_sim.ps1 -Product bs7535 -Run
    .\tools\cmake_win_sim.ps1 -Product rg26c -BuildType Debug
#>
param(
    [ValidateSet("zk1756", "bs7535", "rg26c", "all")]
    [string]$Product = "bs7535",

    [ValidateSet("Debug", "Release")]
    [string]$BuildType = "Release",

    [switch]$Clean,
    [switch]$CleanOnly,
    [switch]$ConfigureOnly,
    [switch]$Run,

    [string]$ToolchainRoot = "",
    [string]$SdlRoot = "",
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

function Find-Exe {
    param([string]$Name, [string[]]$Dirs)

    foreach ($d in $Dirs) {
        if ([string]::IsNullOrWhiteSpace($d)) { continue }
        $p = Join-Path $d "$Name.exe"
        if (Test-Path $p) { return $p }
    }
    $cmd = Get-Command $Name -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    return $null
}

# ---------- 1. 找 MinGW-w64 工具链 ----------
$cands = @()
if (-not [string]::IsNullOrWhiteSpace($ToolchainRoot)) { $cands += $ToolchainRoot }
$cands += @(
    "D:\msys64\ucrt64",
    "C:\msys64\ucrt64",
    "D:\msys64\mingw64",
    "C:\msys64\mingw64"
)
foreach ($jetbrains in @("C:\Program Files\JetBrains", "D:\Program Files\JetBrains")) {
    if (Test-Path $jetbrains) {
        $cands += @(Get-ChildItem (Join-Path $jetbrains "CLion*") -Directory -ErrorAction SilentlyContinue |
            ForEach-Object { Join-Path $_.FullName "bin\mingw" })
    }
}

$TC = ""
foreach ($c in $cands) {
    if ($c -and (Test-Path (Join-Path $c "bin\gcc.exe"))) { $TC = $c; break }
}

if ($TC -eq "") {
    throw ("找不到 MinGW-w64 工具链。请任选一种方式装好再重跑：" + $NL +
        "  1) winget install MSYS2.MSYS2" + $NL +
        "     然后 pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-gdb" + $NL +
        "  2) 已有 msys2：用 -ToolchainRoot D:\msys64\ucrt64 显式指定" + $NL +
        "  3) 装 CLion（自带 mingw）" + $NL +
        "已尝试：{0}" -f ($cands -join " | "))
}

$Gcc   = Join-Path $TC "bin\gcc.exe"
$Gxx   = Join-Path $TC "bin\g++.exe"
$Gdb   = Join-Path $TC "bin\gdb.exe"
$TcBin = Join-Path $TC "bin"
$prevPath = $env:PATH
$env:PATH = $TcBin + ";" + $env:PATH

# ---------- 2. 找 cmake / ninja ----------
$cmakeDirs = @($TcBin)
foreach ($msys in @("D:\msys64", "C:\msys64")) {
    $cmakeDirs += @((Join-Path $msys "ucrt64\bin"), (Join-Path $msys "usr\bin"))
}
foreach ($jetbrains in @("C:\Program Files\JetBrains", "D:\Program Files\JetBrains")) {
    if (Test-Path $jetbrains) {
        $cmakeDirs += @(Get-ChildItem (Join-Path $jetbrains "CLion*") -Directory -ErrorAction SilentlyContinue |
            ForEach-Object { Join-Path $_.FullName "bin\cmake\win\x64\bin" })
    }
}
$Cmake = Find-Exe -Name "cmake" -Dirs $cmakeDirs
$Ninja = Find-Exe -Name "ninja" -Dirs $cmakeDirs

if (-not $Cmake) { throw "找不到 cmake.exe。msys2 下执行：pacman -S --needed mingw-w64-ucrt-x86_64-cmake" }
if (-not $Ninja) { throw "找不到 ninja.exe。msys2 下执行：pacman -S --needed mingw-w64-ucrt-x86_64-ninja" }

# ---------- 3. 找 SDL2（必须带 CMake config）----------
$sdlCands = @()
if (-not [string]::IsNullOrWhiteSpace($SdlRoot)) { $sdlCands += $SdlRoot }
$sdlCands += @($TC, "D:\libs\SDL2\x86_64-w64-mingw32")

$SDL = ""
foreach ($c in $sdlCands) {
    if ($c -and (Test-Path (Join-Path $c "lib\cmake\SDL2\SDL2Config.cmake"))) { $SDL = $c; break }
}
if ($SDL -eq "") {
    throw ("找不到带 CMake 配置的 SDL2（需要 <root>\lib\cmake\SDL2\SDL2Config.cmake）。" + $NL +
        "  msys2 下执行：pacman -S --needed mingw-w64-ucrt-x86_64-SDL2" + $NL +
        "  或用 -SdlRoot 指定 SDL2 根目录。已尝试：{0}" -f ($sdlCands -join " | "))
}

if ($Jobs -le 0) { $Jobs = [Math]::Max(1, [Environment]::ProcessorCount) }

Write-Host ""
Write-Host "工具链 : $TC" -ForegroundColor Cyan
Write-Host "SDL2   : $SDL" -ForegroundColor Cyan
Write-Host "cmake  : $Cmake" -ForegroundColor DarkGray
Write-Host "ninja  : $Ninja" -ForegroundColor DarkGray

$Products = if ($Product -eq "all") { @("zk1756", "bs7535", "rg26c") } else { @($Product) }
$sdlDll  = Join-Path $SDL "bin\SDL2.dll"
if (-not (Test-Path $sdlDll)) { $sdlDll = Join-Path $TcBin "SDL2.dll" }

foreach ($P in $Products) {
    $BuildDir = Join-Path $ProjRoot "cmake-build\sim\$P\$BuildType"
    $binDir   = Join-Path $BuildDir "bin"
    $exe      = Join-Path $binDir ($TargetMap[$P] + ".exe")

    if ($Clean -or $CleanOnly) {
        Write-Host "[Clean] Windows 模拟器 $P ($BuildType) ..." -ForegroundColor Cyan
        if (Test-Path $BuildDir) { Remove-Item -Recurse -Force $BuildDir }
        if (Test-Path $exe) { Remove-Item -Force $exe }
    }
    if ($CleanOnly) { continue }

    Write-Host "[1/3] configure $P ($BuildType, Ninja) ..." -ForegroundColor Cyan
    if (-not (Test-Path (Join-Path $BuildDir "build.ninja"))) {
        $cfgArgs = @(
            "-G", "Ninja",
            "-S", $ProjRoot,
            "-B", $BuildDir,
            "-DCMAKE_BUILD_TYPE=$BuildType",
            "-DCMAKE_C_COMPILER=$Gcc",
            "-DCMAKE_CXX_COMPILER=$Gxx",
            "-DCMAKE_MAKE_PROGRAM=$Ninja",
            "-DCMAKE_PREFIX_PATH=$SDL;$TC",
            "-DPRODUCT=$P",
            "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON"
        )
        & $Cmake @cfgArgs
        if ($LASTEXITCODE -ne 0) { throw "cmake 配置失败 ($P)" }
    }

    if (-not $ConfigureOnly) {
        Write-Host "[2/3] build $P ..." -ForegroundColor Cyan
        & $Cmake --build $BuildDir -j $Jobs
        if ($LASTEXITCODE -ne 0) { throw "编译失败 ($P)" }

        Write-Host "[3/3] 收尾：拷贝 SDL2.dll -> sim\$P\$BuildType\bin\ ..." -ForegroundColor Cyan
        New-Item -ItemType Directory -Force -Path $binDir | Out-Null
        if (Test-Path $sdlDll) { Copy-Item $sdlDll $binDir -Force }
        if (Test-Path (Join-Path $TcBin "libwinpthread-1.dll")) { Copy-Item (Join-Path $TcBin "libwinpthread-1.dll") $binDir -Force }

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

Write-Host ""
Write-Host "Windows 模拟器构建完成：$($Products -join ', ') / $BuildType" -ForegroundColor Green
