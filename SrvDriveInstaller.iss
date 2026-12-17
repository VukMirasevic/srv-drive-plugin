[Setup]
AppName=SRV Drive
AppVersion=0.1.0
DefaultDirName={commonpf}\Common Files\VST3\SRV Drive.vst3
DisableDirPage=yes
DefaultGroupName=SRV Drive
OutputDir=installer-out
OutputBaseFilename=SRV-Drive-Windows-Setup
Compression=lzma
SolidCompression=yes
ArchitecturesAllowed=x64compatible arm64
ArchitecturesInstallIn64BitMode=x64compatible arm64

[Files]
Source: "build\SrvDrive_artefacts\Release\VST3\SRV Drive.vst3\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
