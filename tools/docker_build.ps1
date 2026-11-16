param(
    [ValidateSet("zk1756", "bs7535", "rg26c", "all")]
    [string]$Product = "zk1756",
    [ValidateSet("Release", "Debug")]
    [string]$BuildType = "Release",
    [switch]$Clean,
    [switch]$CleanOnly,
    [switch]$FullSync
)

$ErrorActionPreference = "Stop"
$ProjRoot = (Resolve-Path "$PSScriptRoot\..").Path
$RemoteDir = "/home/developer/zk1756-ui-code"
$TmpArchive = Join-Path $env:TEMP "zk1756-sync.tgz"

$TargetMap = @{
    "zk1756" = "zk1756lcUiAarch64V01c01Glibc"
    "bs7535" = "bs7535UiAarch64V01c01Glibc"
    "rg26c"  = "rg26cUiAarch64V01c01Glibc"
}

function Invoke-DockerExec([string]$Cmd) {
    $CleanCmd = $Cmd -replace "`r`n", "`n"
    docker exec -u developer hi3519-build bash -c $CleanCmd
    if ($LASTEXITCODE -ne 0) {
        throw "docker exec failed (exit $LASTEXITCODE)"
    }
}

$Products = if ($Product -eq "all") { @("zk1756", "bs7535", "rg26c") } else { @($Product) }

foreach ($P in $Products) {
    $BuildDir = "$RemoteDir/build-$P-$BuildType"
    $LegacyBuildDir = "$RemoteDir/build-$P"
    $BinName = $TargetMap[$P]
    $LocalBinFile = Join-Path $ProjRoot "bin\$P\$BinName"

    if ($Clean -or $CleanOnly) {
        Write-Host "[Clean] Linux $P ($BuildType) ..." -ForegroundColor Cyan
        Invoke-DockerExec "rm -rf $BuildDir $LegacyBuildDir $RemoteDir/bin/$P /workspace/out/$P"
        if (Test-Path $LocalBinFile) {
            Remove-Item -Force $LocalBinFile
        }
    }
}

if ($CleanOnly) {
    Write-Host "Linux clean finished ($Product, $BuildType)." -ForegroundColor Green
    exit 0
}

$HasLvgl = (docker exec -u developer hi3519-build bash -c "test -f $RemoteDir/lvgl/lvgl.h && echo YES || echo NO")
if ($FullSync -or (("$HasLvgl").Trim() -ne "YES")) {
    Write-Host "[1/3] Full sync (lvgl + freetype + ui) to $RemoteDir ..." -ForegroundColor Cyan
    Invoke-DockerExec "mkdir -p $RemoteDir"
    tar -czf $TmpArchive `
        --exclude="*/fonts" --exclude="*/images" --exclude="*/mock_thumbs" `
        -C $ProjRoot CMakeLists.txt lv_conf.h hi3519-toolchain.cmake freetype lvgl ui
    if ($LASTEXITCODE -ne 0) { throw "tar failed" }
    docker cp $TmpArchive "hi3519-build:/home/developer/zk1756-sync.tgz"
    if ($LASTEXITCODE -ne 0) { throw "docker cp failed" }
    Invoke-DockerExec "tar -xzf /home/developer/zk1756-sync.tgz -C $RemoteDir && rm -f /home/developer/zk1756-sync.tgz"
} else {
    Write-Host "[1/3] Incremental sync (ui + top-level cmake) to $RemoteDir ..." -ForegroundColor Cyan
    tar -czf $TmpArchive `
        --exclude="*/fonts" --exclude="*/images" --exclude="*/mock_thumbs" `
        -C $ProjRoot CMakeLists.txt lv_conf.h hi3519-toolchain.cmake ui
    if ($LASTEXITCODE -ne 0) { throw "tar failed" }
    docker cp $TmpArchive "hi3519-build:/home/developer/zk1756-sync.tgz"
    if ($LASTEXITCODE -ne 0) { throw "docker cp failed" }
    Invoke-DockerExec "tar -xzf /home/developer/zk1756-sync.tgz -C $RemoteDir && rm -f /home/developer/zk1756-sync.tgz"
}
if (Test-Path $TmpArchive) { Remove-Item $TmpArchive -Force }

$UseWorkspaceOut = (docker exec -u developer hi3519-build bash -c "test -d /workspace/out && grep -q '/workspace/out' $RemoteDir/CMakeLists.txt && echo YES || echo NO")

foreach ($P in $Products) {
    $BuildDir = "$RemoteDir/build-$P-$BuildType"
    Write-Host "[2/3] Cross-compiling Linux PRODUCT=$P ($BuildType) inside container ..." -ForegroundColor Cyan
    $BuildCmd = "set -e; cd $RemoteDir; " +
        "if [ ! -f $BuildDir/Makefile ]; then " +
        "/usr/local/bin/cmake -B $BuildDir -S $RemoteDir -DCMAKE_BUILD_TYPE=$BuildType -DCMAKE_TOOLCHAIN_FILE=$RemoteDir/hi3519-toolchain.cmake -DPRODUCT=$P; " +
        "fi; " +
        "/usr/local/bin/cmake --build $BuildDir -j8"
    Invoke-DockerExec $BuildCmd

    Write-Host "[3/3] Exporting Linux binary to Windows bin\$P\ ..." -ForegroundColor Cyan
    $LocalBinDir = Join-Path $ProjRoot "bin\$P"
    mkdir -Force $LocalBinDir | Out-Null
    $RemoteOut = if (("$UseWorkspaceOut").Trim() -eq "YES") { "/workspace/out/$P" } else { "$RemoteDir/bin/$P" }
    docker cp "hi3519-build:${RemoteOut}/." $LocalBinDir
    if ($LASTEXITCODE -ne 0) { throw "docker cp binary failed (from $RemoteOut)" }
    Get-ChildItem $LocalBinDir | Select-Object Name, Length, LastWriteTime
}
