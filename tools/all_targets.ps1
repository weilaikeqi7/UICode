param(
    [ValidateSet("build", "clean")]
    [string]$Action = "build",
    [ValidateSet("Release", "Debug")]
    [string]$BuildType = "Release"
)

$ErrorActionPreference = "Stop"

if ($Action -eq "clean") {
    Write-Host "=== [1/2] 清理全部 3 个 Linux 真机目标 ($BuildType) ===" -ForegroundColor Cyan
    & "$PSScriptRoot\docker_build.ps1" -Product all -BuildType $BuildType -CleanOnly
    if ($LASTEXITCODE -ne 0) { throw "Linux clean failed" }

    Write-Host "`n=== [2/2] 清理全部 3 个 Windows 模拟器目标 ($BuildType) ===" -ForegroundColor Cyan
    & "$PSScriptRoot\win_sim.ps1" -Product all -BuildType $BuildType -CleanOnly
    if ($LASTEXITCODE -ne 0) { throw "Windows simulator clean failed" }

    Write-Host "`n=== 全部 6 个目标清理完成 ($BuildType) ===" -ForegroundColor Green
} else {
    Write-Host "=== [1/2] 编译全部 3 个 Linux 真机目标 ($BuildType) ===" -ForegroundColor Cyan
    & "$PSScriptRoot\docker_build.ps1" -Product all -BuildType $BuildType
    if ($LASTEXITCODE -ne 0) { throw "Linux build failed" }

    Write-Host "`n=== [2/2] 编译全部 3 个 Windows 模拟器目标 ($BuildType) ===" -ForegroundColor Cyan
    & "$PSScriptRoot\win_sim.ps1" -Product all -BuildType $BuildType
    if ($LASTEXITCODE -ne 0) { throw "Windows simulator build failed" }

    Write-Host "`n=== 全部 6 个目标编译完成 ($BuildType) ===" -ForegroundColor Green
}
