$ErrorActionPreference = "Stop"

$src = Join-Path $PSScriptRoot "build\GritStrip_artefacts\Release\VST3\GritStrip.vst3"
$dstRoot = "C:\Program Files\Common Files\VST3"
$dst = Join-Path $dstRoot "GritStrip.vst3"

if (-not (Test-Path $src)) {
    Write-Error "Built VST3 not found at '$src'. Run .\build.ps1 first."
    exit 1
}

$isAdmin = ([Security.Principal.WindowsPrincipal] [Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $isAdmin) {
    Write-Host "Requesting Administrator privileges to install GritStrip.vst3 to $dstRoot..." -ForegroundColor Yellow
    Start-Process powershell.exe -Verb RunAs -Wait -ArgumentList "-ExecutionPolicy Bypass -File `"$PSCommandPath`""
    exit 0
}

New-Item -ItemType Directory -Force -Path $dstRoot | Out-Null
if (Test-Path $dst) {
    Remove-Item -Path $dst -Recurse -Force
}
Copy-Item -Path $src -Destination $dstRoot -Recurse -Force

Write-Host "Installed GritStrip.vst3 to $dst" -ForegroundColor Green
