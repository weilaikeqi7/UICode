param(
    [ValidateSet("zk1756", "bs7535", "rg26c", "all")]
    [string]$Product = "zk1756",
    [ValidateSet("Debug", "Release")]
    [string]$BuildType = "Debug",
    [switch]$Clean,
    [switch]$CleanOnly,
    [switch]$Run,
    [string]$SimArgs = ""
)

$ErrorActionPreference = "Stop"
$ProjRoot = (Resolve-Path "$PSScriptRoot\..").Path
$SdlPrefix = "D:\libs\SDL2\x86_64-w64-mingw32"

$TargetMap = @{
    "zk1756" = "zk1756lcUiAarch64V01c01Glibc.exe"
    "bs7535" = "bs7535UiAarch64V01c01Glibc.exe"
    "rg26c"  = "rg26cUiAarch64V01c01Glibc.exe"
}

$Products = if ($Product -eq "all") { @("zk1756", "bs7535", "rg26c") } else { @($Product) }

if ($Clean -or $CleanOnly) {
    foreach ($P in $Products) {
        $BuildDir = Join-Path $ProjRoot "cmake-build-win-$P-$BuildType"
        $LegacyBuildDir = Join-Path $ProjRoot "cmake-build-win-$P"
        $BinDir = Join-Path $ProjRoot "bin\$P"
        $ExePath = Join-Path $BinDir $TargetMap[$P]
        $DllPath = Join-Path $BinDir "SDL2.dll"

        Write-Host "[Clean] Windows simulator $P ($BuildType) ..." -ForegroundColor Cyan
        foreach ($d in @($BuildDir, $LegacyBuildDir)) {
            if (Test-Path $d) { Remove-Item -Recurse -Force $d }
        }
        foreach ($f in @($ExePath, $DllPath)) {
            if (Test-Path $f) { Remove-Item -Force $f }
        }
    }
    if ($CleanOnly) {
        Write-Host "Windows simulator clean finished ($Product, $BuildType)." -ForegroundColor Green
        exit 0
    }
}

if (-not (Test-Path "$SdlPrefix\lib\cmake\SDL2\sdl2-config.cmake")) {
    throw "SDL2 not found at $SdlPrefix"
}

$ClionDir = Get-ChildItem "C:\Program Files\JetBrains\CLion*" -Directory -ErrorAction SilentlyContinue |
    Sort-Object Name -Descending | Select-Object -First 1
if (-not $ClionDir) {
    throw "CLion bundled toolchain not found under C:\Program Files\JetBrains"
}

$ClionBin = Join-Path $ClionDir.FullName "bin"
$CmakeExe = Join-Path $ClionBin "cmake\win\x64\bin\cmake.exe"
$NinjaExe = Join-Path $ClionBin "ninja\win\x64\ninja.exe"
$GccExe   = (Join-Path $ClionBin "mingw\bin\gcc.exe") -replace "\\", "/"
$GxxExe   = (Join-Path $ClionBin "mingw\bin\g++.exe") -replace "\\", "/"
$NinjaFwd = $NinjaExe -replace "\\", "/"
$SdlFwd   = $SdlPrefix -replace "\\", "/"

$env:Path = "$ClionBin\mingw\bin;$ClionBin\cmake\win\x64\bin;$ClionBin\ninja\win\x64;$SdlPrefix\bin;$env:Path"

foreach ($P in $Products) {
    $BuildDir = Join-Path $ProjRoot "cmake-build-win-$P-$BuildType"

    if (-not (Test-Path (Join-Path $BuildDir "build.ninja"))) {
        Write-Host "[1/3] Configuring Windows simulator ($P, $BuildType) ..." -ForegroundColor Cyan
        & $CmakeExe -G Ninja -S $ProjRoot -B $BuildDir `
            "-DCMAKE_BUILD_TYPE=$BuildType" `
            "-DCMAKE_C_COMPILER=$GccExe" `
            "-DCMAKE_CXX_COMPILER=$GxxExe" `
            "-DCMAKE_MAKE_PROGRAM=$NinjaFwd" `
            "-DCMAKE_PREFIX_PATH=$SdlFwd" `
            "-DCMAKE_C_FLAGS=-isystem $SdlFwd/include" `
            "-DCMAKE_CXX_FLAGS=-isystem $SdlFwd/include" `
            "-DPRODUCT=$P"
        if ($LASTEXITCODE -ne 0) { throw "CMake configure failed ($P)" }
    }

    Write-Host "[2/3] Building Windows simulator ($P, $BuildType) ..." -ForegroundColor Cyan
    & $CmakeExe --build $BuildDir -j8
    if ($LASTEXITCODE -ne 0) { throw "CMake build failed ($P)" }

    $BinDir = Join-Path $ProjRoot "bin\$P"
    mkdir -Force $BinDir | Out-Null
    $ExePath = Join-Path $BinDir $TargetMap[$P]
    Copy-Item -Force "$SdlPrefix\bin\SDL2.dll" (Join-Path $BinDir "SDL2.dll")
    Write-Host "[3/3] Ready: $ExePath" -ForegroundColor Green
}

if ($Run -and $Product -ne "all") {
    $ExePath = Join-Path $ProjRoot "bin\$Product\$($TargetMap[$Product])"
    Write-Host "Launching $Product simulator ($BuildType) ..." -ForegroundColor Cyan
    if ($SimArgs) {
        Start-Process -FilePath $ExePath -ArgumentList $SimArgs -WorkingDirectory $ProjRoot -Wait
    } else {
        Start-Process -FilePath $ExePath -WorkingDirectory $ProjRoot -Wait
    }
}
