$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
$vst3Path = Join-Path $repoRoot "build\GritStrip_artefacts\Release\VST3\GritStrip.vst3"
$exePath  = Join-Path $repoRoot "build\GritStrip_artefacts\Release\Standalone\GritStrip.exe"
$distDir  = Join-Path $repoRoot "dist"
$outExe   = Join-Path $distDir "GritStrip-1.0.0-Setup.exe"

if (-not (Test-Path $vst3Path) -or -not (Test-Path $exePath)) {
    Write-Error "Release build artifacts not found. Run .\build.ps1 first."
    exit 1
}

$staging = Join-Path $PSScriptRoot "staging"
if (Test-Path $staging) {
    Remove-Item -Path $staging -Recurse -Force
}
New-Item -ItemType Directory -Force -Path $staging, $distDir | Out-Null

# 1. Package VST3 bundle + Standalone exe into payload zip
$payloadDir = Join-Path $staging "payload"
New-Item -ItemType Directory -Force -Path $payloadDir | Out-Null
Copy-Item -Path $vst3Path -Destination $payloadDir -Recurse -Force
Copy-Item -Path $exePath  -Destination $payloadDir -Force

$payloadZip = Join-Path $staging "GritStrip-payload.zip"
Compress-Archive -Path (Join-Path $payloadDir "*") -DestinationPath $payloadZip -CompressionLevel Optimal -Force

Copy-Item -Path (Join-Path $PSScriptRoot "setup-payload.ps1") -Destination (Join-Path $staging "setup-payload.ps1") -Force
Copy-Item -Path (Join-Path $PSScriptRoot "bootstrapper.cpp")  -Destination (Join-Path $staging "bootstrapper.cpp")  -Force

# 2. Create Win32 resource script embedding payload zip + setup script
$rcPath = Join-Path $staging "bootstrapper.rc"
@"
101 RCDATA "GritStrip-payload.zip"
102 RCDATA "setup-payload.ps1"
"@ | Set-Content -Path $rcPath -Encoding ASCII

# 3. Locate Visual Studio 2022 vcvars64.bat
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) {
    Write-Error "Visual Studio C++ Build Tools not found."
    exit 1
}
$vcvars = Join-Path $vsPath "VC\Auxiliary\Build\vcvars64.bat"

# 4. Compile native x64 GUI installer with UAC requireAdministrator manifest
Write-Host "Compiling native Windows installer: $outExe ..." -ForegroundColor Yellow
$buildCmd = "`"$vcvars`" >nul && cd /d `"$staging`" && rc /nologo bootstrapper.rc && cl /nologo /O2 /EHsc /MT /DUNICODE /D_UNICODE bootstrapper.cpp bootstrapper.res user32.lib shell32.lib /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTUAC:`"level='requireAdministrator' uiAccess='false'`" /OUT:`"$outExe`""
cmd.exe /c $buildCmd
if ($LASTEXITCODE -ne 0 -or -not (Test-Path $outExe)) {
    Write-Error "Failed to compile installer (exit code $LASTEXITCODE)"
    exit 1
}

Remove-Item -Path $staging -Recurse -Force -ErrorAction SilentlyContinue

$sizeMB = [Math]::Round((Get-Item $outExe).Length / 1MB, 2)
Write-Host "Installer created: $outExe ($sizeMB MB)" -ForegroundColor Green
