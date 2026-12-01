; Optional Inno Setup 6 script for GritStrip (VST3 + Standalone)
; Compile with: iscc installer\GritStrip.iss

#define MyAppName "GritStrip"
#define MyAppVersion "1.0.0"
#define MyAppPublisher "GritAudio"
#define MyAppExeName "GritStrip.exe"

[Setup]
AppId={{8E2D7F4A-5C1B-4F3E-A9D2-7B3A4C8E1001}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\{#MyAppPublisher}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
OutputDir=..\dist
OutputBaseFilename=GritStrip-{#MyAppVersion}-InnoSetup
Compression=lzma2/ultra64
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern

[Types]
Name: "full"; Description: "Full installation (VST3 + Standalone)"
Name: "vst3"; Description: "VST3 Plugin only"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "GritStrip VST3 Plugin (64-bit)"; Types: full vst3 custom
Name: "standalone"; Description: "GritStrip Standalone Application (64-bit)"; Types: full custom

[Files]
Source: "..\build\GritStrip_artefacts\Release\VST3\GritStrip.vst3\*"; DestDir: "{commoncf64}\VST3\GritStrip.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build\GritStrip_artefacts\Release\Standalone\GritStrip.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Components: standalone
