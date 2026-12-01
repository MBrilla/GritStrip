$ErrorActionPreference = "Stop"

# Ensure CMake is on PATH if freshly installed
$cmakeBin = "C:\Program Files\CMake\bin"
if ((Test-Path $cmakeBin) -and ($env:Path -notlike "*$cmakeBin*")) {
    $env:Path = "$cmakeBin;$env:Path"
}

Write-Host "Configuring GritStrip (JUCE 8)..." -ForegroundColor Yellow
cmake -B build -G "Visual Studio 17 2022" -A x64

Write-Host "Building VST3 and Standalone (Release)..." -ForegroundColor Yellow
cmake --build build --config Release --parallel

Write-Host "`nBuild complete!" -ForegroundColor Green
Write-Host "Standalone: build\GritStrip_artefacts\Release\Standalone\GritStrip.exe"
Write-Host "VST3:       build\GritStrip_artefacts\Release\VST3\GritStrip.vst3"
