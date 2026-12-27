; ChordLens plugin installer for Windows (built by GitHub with Inno Setup)
; ISCC /DCLVer=1.0.0 /DCLSrc=path\to\files windows.iss
[Setup]
AppId={{8C1F3B52-6B0E-4D63-9E0F-3C2B7A9C1D44}
AppName=ChordLens Plugin
AppVersion={#CLVer}
AppPublisher=Sameer Patwardhan
AppPublisherURL=https://sampatwardhan100-lab.github.io/ChordLens/
DefaultDirName={autopf}\ChordLens
DisableProgramGroupPage=yes
DisableDirPage=yes
OutputBaseFilename=ChordLens-Plugin-{#CLVer}-Windows-Setup
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
SetupIconFile=chordlens.ico
UninstallDisplayIcon={app}\ChordLens.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Tasks]
Name: "desktopicon"; Description: "Desktop shortcut for the ChordLens app"; Flags: unchecked

[Files]
Source: "{#CLSrc}\ChordLens.vst3\*"; DestDir: "{commoncf64}\VST3\ChordLens.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "{#CLSrc}\ChordLens.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\ChordLens"; Filename: "{app}\ChordLens.exe"
Name: "{autodesktop}\ChordLens"; Filename: "{app}\ChordLens.exe"; Tasks: desktopicon

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\ChordLens.vst3"

[Run]
Filename: "{app}\ChordLens.exe"; Description: "Open the ChordLens app now"; Flags: nowait postinstall skipifsilent unchecked
