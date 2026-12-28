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
UninstallDisplayName=ChordLens Plugin
VersionInfoVersion={#CLVer}
CloseApplications=yes
UsePreviousTasks=yes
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

[InstallDelete]
; an update replaces the old plug-in completely (no leftover files)
Type: filesandordirs; Name: "{commoncf64}\VST3\ChordLens.vst3"
Type: files; Name: "{app}\ChordLens.exe"

[Files]
Source: "{#CLSrc}\ChordLens.vst3\*"; DestDir: "{commoncf64}\VST3\ChordLens.vst3"; Components: vst3; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "{#CLSrc}\ChordLens.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\ChordLens"; Filename: "{app}\ChordLens.exe"; Components: app
Name: "{autodesktop}\ChordLens"; Filename: "{app}\ChordLens.exe"; Tasks: desktopicon
Name: "{autoprograms}\Uninstall ChordLens"; Filename: "{uninstallexe}"

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\ChordLens.vst3"
Type: filesandordirs; Name: "{app}"

[Run]
Filename: "{app}\ChordLens.exe"; Description: "Open the ChordLens app now"; Components: app; Flags: nowait postinstall skipifsilent unchecked

[Code]
// When uninstalling, offer to remove the user's ChordLens settings and saved layouts too
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var dir: String;
begin
  if CurUninstallStep = usPostUninstall then
  begin
    dir := ExpandConstant('{userappdata}\ChordLens');
    if DirExists(dir) and (not UninstallSilent) then
      if MsgBox('Also remove your ChordLens settings and saved layouts?' + #13#10 + '(Chords saved inside your DAW projects are not affected.)', mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES then
        DelTree(dir, True, True, True);
  end;
end;
