param(
    [switch]$Silent
)

$ErrorActionPreference = "Stop"

Add-Type -AssemblyName System.Windows.Forms

$appName = "GritStrip"
$appVersion = "1.0.0"
$publisher = "GritAudio"
$vst3Root = "C:\Program Files\Common Files\VST3"
$vst3Dest = Join-Path $vst3Root "GritStrip.vst3"
$appDest = "C:\Program Files\GritAudio\GritStrip"
$startMenuShortcut = "C:\ProgramData\Microsoft\Windows\Start Menu\Programs\GritStrip.lnk"
$payloadZip = Join-Path $PSScriptRoot "GritStrip-payload.zip"

if (-not (Test-Path $payloadZip)) {
    [System.Windows.Forms.MessageBox]::Show(
        "Installer payload not found: $payloadZip",
        "$appName Setup",
        [System.Windows.Forms.MessageBoxButtons]::OK,
        [System.Windows.Forms.MessageBoxIcon]::Error
    ) | Out-Null
    exit 1
}

if (-not $Silent) {
    $prompt = "Install $appName $appVersion ($publisher)?`n`n" +
              "This will install:`n" +
              "  - VST3 Plugin:  $vst3Dest`n" +
              "  - Standalone:   $appDest\GritStrip.exe`n" +
              "  - Start Menu shortcut & Windows Uninstaller"
    $res = [System.Windows.Forms.MessageBox]::Show(
        $prompt,
        "$appName $appVersion Setup",
        [System.Windows.Forms.MessageBoxButtons]::YesNo,
        [System.Windows.Forms.MessageBoxIcon]::Question
    )
    if ($res -ne [System.Windows.Forms.DialogResult]::Yes) {
        exit 0
    }
}

# Elevate if not running as Administrator
$isAdmin = ([Security.Principal.WindowsPrincipal] [Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole(
    [Security.Principal.WindowsBuiltInRole]::Administrator
)
if (-not $isAdmin) {
    $argsList = @("-ExecutionPolicy", "Bypass", "-WindowStyle", "Hidden", "-File", "`"$PSCommandPath`"", "-Silent")
    $proc = Start-Process powershell.exe -Verb RunAs -Wait -PassThru -ArgumentList $argsList
    if ($proc.ExitCode -eq 0 -and -not $Silent) {
        [System.Windows.Forms.MessageBox]::Show(
            "$appName $appVersion was installed successfully!`n`n" +
            "VST3: $vst3Dest`n" +
            "Standalone: $appDest\GritStrip.exe`n`n" +
            "Open your DAW and rescan VST3 plugins to use GritStrip.",
            "$appName Setup Complete",
            [System.Windows.Forms.MessageBoxButtons]::OK,
            [System.Windows.Forms.MessageBoxIcon]::Information
        ) | Out-Null
    }
    exit $proc.ExitCode
}

# Extract payload to a temporary folder
$tempExtract = Join-Path $env:TEMP ("GritStripInstall_" + [Guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Force -Path $tempExtract | Out-Null

try {
    Expand-Archive -Path $payloadZip -DestinationPath $tempExtract -Force

    # 1. Install VST3 bundle
    New-Item -ItemType Directory -Force -Path $vst3Root | Out-Null
    if (Test-Path $vst3Dest) {
        Remove-Item -Path $vst3Dest -Recurse -Force
    }
    Copy-Item -Path (Join-Path $tempExtract "GritStrip.vst3") -Destination $vst3Root -Recurse -Force

    # 2. Install Standalone app
    New-Item -ItemType Directory -Force -Path $appDest | Out-Null
    Copy-Item -Path (Join-Path $tempExtract "GritStrip.exe") -Destination (Join-Path $appDest "GritStrip.exe") -Force

    # 3. Create uninstaller script
    $uninstallScript = Join-Path $appDest "uninstall.ps1"
    @"
`$ErrorActionPreference = "SilentlyContinue"
Add-Type -AssemblyName System.Windows.Forms
`$ans = [System.Windows.Forms.MessageBox]::Show("Uninstall $appName $appVersion?", "$appName Uninstall", "YesNo", "Question")
if (`$ans -ne "Yes") { exit 0 }
Remove-Item -Path "$vst3Dest" -Recurse -Force
Remove-Item -Path "$startMenuShortcut" -Force
Remove-Item -Path "HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\$appName" -Recurse -Force
Remove-Item -Path "$appDest" -Recurse -Force
[System.Windows.Forms.MessageBox]::Show("$appName has been uninstalled.", "$appName Uninstall", "OK", "Information") | Out-Null
"@ | Set-Content -Path $uninstallScript -Encoding UTF8

    # 4. Create Start Menu shortcut
    $wsh = New-Object -ComObject WScript.Shell
    $sc = $wsh.CreateShortcut($startMenuShortcut)
    $sc.TargetPath = Join-Path $appDest "GritStrip.exe"
    $sc.WorkingDirectory = $appDest
    $sc.Description = "GritStrip Analog Channel Strip"
    $sc.Save()

    # 5. Register in Windows Installed Apps (Add/Remove Programs)
    $regPath = "HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\$appName"
    New-Item -Path $regPath -Force | Out-Null
    Set-ItemProperty -Path $regPath -Name "DisplayName" -Value "$appName (VST3 + Standalone)"
    Set-ItemProperty -Path $regPath -Name "DisplayVersion" -Value $appVersion
    Set-ItemProperty -Path $regPath -Name "Publisher" -Value $publisher
    Set-ItemProperty -Path $regPath -Name "InstallLocation" -Value $appDest
    Set-ItemProperty -Path $regPath -Name "UninstallString" -Value "powershell.exe -ExecutionPolicy Bypass -WindowStyle Hidden -File `"$uninstallScript`""
    Set-ItemProperty -Path $regPath -Name "NoModify" -Value 1 -Type DWord
    Set-ItemProperty -Path $regPath -Name "NoRepair" -Value 1 -Type DWord

    if (-not $Silent) {
        [System.Windows.Forms.MessageBox]::Show(
            "$appName $appVersion was installed successfully!`n`n" +
            "VST3: $vst3Dest`n" +
            "Standalone: $appDest\GritStrip.exe`n`n" +
            "Open your DAW and rescan VST3 plugins to use GritStrip.",
            "$appName Setup Complete",
            [System.Windows.Forms.MessageBoxButtons]::OK,
            [System.Windows.Forms.MessageBoxIcon]::Information
        ) | Out-Null
    }
}
finally {
    if (Test-Path $tempExtract) {
        Remove-Item -Path $tempExtract -Recurse -Force -ErrorAction SilentlyContinue
    }
}
