; Windows installer for Guy Fights 1.0.0 (Inno Setup 6, free: https://jrsoftware.org/isinfo.php).
; Packs the unzipped Windows release ("Guy Fights 1.0.0" folder of GuyFights-1.0.0-Windows-x64.zip):
;   ISCC /DSource="<that folder>" /DOutput="<folder for the setup>" tools\release\GuyFights.iss
; Installs for the current user only (no administrator rights), into %LOCALAPPDATA%\Programs\Guy Fights.

#ifndef Source
  #error Pass /DSource=<the unzipped "Guy Fights 1.0.0" folder>
#endif
#ifndef Output
  #define Output "."
#endif

[Setup]
AppId={{6E3C2B1A-9F4D-4C1E-8B7A-1D0F00AF1000}
AppName=Guy Fights
AppVersion=1.0.0
AppVerName=Guy Fights 1.0.0
AppPublisher=Guy Fights contributors
AppPublisherURL=https://github.com/GuyFights/guy-fights
AppSupportURL=https://github.com/GuyFights/guy-fights
DefaultDirName={autopf}\Guy Fights
DefaultGroupName=Guy Fights
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir={#Output}
OutputBaseFilename=GuyFights-1.0.0-Windows-x64-Setup
SetupIconFile={#SourcePath}\..\..\icon.ico
UninstallDisplayIcon={app}\GuyFights.exe
LicenseFile={#Source}\LICENSE.txt
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#Source}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{autoprograms}\Guy Fights"; Filename: "{app}\GuyFights.exe"
Name: "{autodesktop}\Guy Fights"; Filename: "{app}\GuyFights.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\GuyFights.exe"; Description: "{cm:LaunchProgram,Guy Fights}"; Flags: nowait postinstall skipifsilent

; Saves live in %APPDATA%\Godot\app_userdata\Guy Fights and are never removed by the uninstaller.
; A Mods folder added next to GuyFights.exe is left in place too.
