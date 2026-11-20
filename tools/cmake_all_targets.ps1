param(
    [ValidateSet("build", "clean")]
    [string]$Action = "build",
    [ValidateSet("Release", "Debug")]
    [string]$BuildType = "Release"
)

$ErrorActionPreference = "Stop"
$NL = [Environment]::NewLine

# 子脚本出错会直接抛异常（ErrorActionPreference=Stop），所以这里不需要再判 $LASTEXITCODE
try {
    if ($Action -eq "clean") {
        Write-Host "=== [1/2] 清理全部 3 个 CMake Linux 真机目标 ($BuildType) ===" -ForegroundColor Cyan
        & "$PSScriptRoot\cmake_docker_build.ps1" -Product all -BuildType $BuildType -CleanOnly

        Write-Host ($NL + "=== [2/2] 清理全部 3 个 CMake Windows 模拟器目标 ($BuildType) ===") -ForegroundColor Cyan
        & "$PSScriptRoot\cmake_win_sim.ps1" -Product all -BuildType $BuildType -CleanOnly

        Write-Host ($NL + "=== CMake 全部 6 个目标清理完成 ($BuildType) ===") -ForegroundColor Green
    }
    else {
        Write-Host "=== [1/2] 编译全部 3 个 CMake Linux 真机目标 ($BuildType) ===" -ForegroundColor Cyan
        & "$PSScriptRoot\cmake_docker_build.ps1" -Product all -BuildType $BuildType

        Write-Host ($NL + "=== [2/2] 编译全部 3 个 CMake Windows 模拟器目标 ($BuildType) ===") -ForegroundColor Cyan
        & "$PSScriptRoot\cmake_win_sim.ps1" -Product all -BuildType $BuildType

        Write-Host ($NL + "=== CMake 全部 6 个目标编译完成 ($BuildType) ===") -ForegroundColor Green
    }
}
catch {
    Write-Host ""
    Write-Host ("构建失败: " + $_.Exception.Message) -ForegroundColor Red
    exit 1
}
