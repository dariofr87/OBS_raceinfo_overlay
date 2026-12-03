; Inno Setup script for OBS_raceinfo_overlay.
; Built in CI: iscc /DAppVersion=x.y.z /DSourceDir=<release\Config\OBS_raceinfo_overlay> /O<outdir> /F<name> installer.iss
; Installs to C:\ProgramData\obs-studio\plugins\OBS_raceinfo_overlay, which OBS loads automatically.
; OBS 33+ wants the .dll in that folder; OBS 32 and older want it in bin\64bit.

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #error SourceDir must point to the packaged plugin folder
#endif

[Setup]
AppId={{8CCB5442-E79A-4497-957B-804F13B2DF33}
AppName=OBS Race Info Overlay
AppVersion={#AppVersion}
DefaultDirName={commonappdata}\obs-studio\plugins\OBS_raceinfo_overlay
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
UninstallDisplayName=OBS Race Info Overlay (OBS plugin)
OutputBaseFilename=OBS_raceinfo_overlay-setup

[Messages]
WelcomeLabel2=This installs the OBS Race Info Overlay plugin for OBS Studio.%n%nClose OBS before continuing.

[InstallDelete]
; Remove the other layout from a previous install so OBS never loads the plugin twice.
Type: files; Name: "{app}\OBS_raceinfo_overlay.dll"
Type: filesandordirs; Name: "{app}\bin"

[Files]
Source: "{#SourceDir}\bin\64bit\OBS_raceinfo_overlay.dll"; DestDir: "{app}"; Check: UseFlatLayout; Flags: ignoreversion
Source: "{#SourceDir}\bin\64bit\OBS_raceinfo_overlay.dll"; DestDir: "{app}\bin\64bit"; Check: not UseFlatLayout; Flags: ignoreversion
Source: "{#SourceDir}\data\*"; DestDir: "{app}\data"; Flags: ignoreversion recursesubdirs createallsubdirs

[Code]
// True unless an installed OBS older than 33 is found.
function UseFlatLayout: Boolean;
var
  Dir, Version: String;
  Major: Integer;
begin
  Result := True;
  if not RegQueryStringValue(HKLM64, 'SOFTWARE\OBS Studio', '', Dir) then
    Dir := ExpandConstant('{commonpf64}\obs-studio');
  if GetVersionNumbersString(Dir + '\bin\64bit\obs64.exe', Version) then
  begin
    Major := StrToIntDef(Copy(Version, 1, Pos('.', Version) - 1), 33);
    Result := Major >= 33;
  end;
end;
