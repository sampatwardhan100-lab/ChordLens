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
DisableWelcomePage=no
InfoAfterFile=README-windows.txt
DisableDirPage=yes
OutputBaseFilename=ChordLens-Installer-{#CLVer}-Windows
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
SetupIconFile=chordlens.ico
UninstallDisplayIcon={app}\ChordLens.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Types]
Name: "full"; Description: "Everything (recommended)"
Name: "custom"; Description: "Choose what to install"; Flags: iscustom

[Components]
Name: "app"; Description: "ChordLens app (Standalone)"; Types: full custom
Name: "vst3"; Description: "VST3 plug-in (Ableton, Cubase, FL Studio, Reaper, Studio One...)"; Types: full custom

[Tasks]
Name: "desktopicon"; Description: "Desktop shortcut for the ChordLens app"; Components: app; Flags: unchecked

[Files]
Source: "{#CLSrc}\ChordLens.vst3\*"; DestDir: "{commoncf64}\VST3\ChordLens.vst3"; Components: vst3; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "{#CLSrc}\ChordLens.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\ChordLens"; Filename: "{app}\ChordLens.exe"; Components: app
Name: "{autodesktop}\ChordLens"; Filename: "{app}\ChordLens.exe"; Tasks: desktopicon

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\ChordLens.vst3"

[Run]
Filename: "{app}\ChordLens.exe"; Description: "Open the ChordLens app now"; Components: app; Flags: nowait postinstall skipifsilent unchecked
