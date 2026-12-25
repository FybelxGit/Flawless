; Inno Setup script for Flawless (Windows, 64-bit).  iscc /DAppVersion=0.1.0 /DDist=<abs path to dist> installer\windows\flawless.iss
[Setup]
AppId={{3F8C52D7-1B6E-4E0A-9A37-C2E4710D85BF}
AppName=Flawless
AppVersion={#AppVersion}
AppPublisher=Fybel Audio
DefaultDirName={commonpf64}\Fybel Audio\Flawless
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputBaseFilename=Flawless-{#AppVersion}-Windows-Setup
OutputDir={#Dist}\..\installer-out
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
SetupIconFile=flawless.ico
WizardImageFile=welcome.bmp
WizardSmallImageFile=header.bmp
CloseApplications=yes
[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "de"; MessagesFile: "compiler:Languages\German.isl"
[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom
[Components]
Name: "vst3"; Description: "VST3 (FL Studio, Ableton Live, Cubase ...)"; Types: full custom
Name: "clap"; Description: "CLAP (Bitwig, Reaper, FL Studio 2024+ ...)"; Types: full
[Files]
Source: "{#Dist}\VST3\Flawless.vst3\*"; DestDir: "{commoncf64}\VST3\Flawless.vst3"; Components: vst3; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "{#Dist}\CLAP\Flawless.clap"; DestDir: "{commoncf64}\CLAP"; Components: clap; Flags: ignoreversion
