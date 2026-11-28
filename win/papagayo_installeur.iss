; Papagayo - Windows installer (Inno Setup 6, free: https://jrsoftware.org/isdl.php)
;
; Made automatically at the end of a Release build when Inno Setup 6 is installed
; (see Papagayo.pro). It packs the folder Version-finale\Papagayo made by that build.
; By hand: open this file in Inno Setup and click Build > Compile.
;
; The installer: Start menu shortcut, optional desktop icon, .pgo files open with
; Papagayo (double-click), uninstall from Windows Settings. It installs for the
; current user without administrator rights (or for everyone, if chosen).

#ifndef MyAppVersion
  #define MyAppVersion "2.1"
#endif
#define MyAppName "Papagayo"
#define MyAppExe "Papagayo.exe"
#define Source "..\Version-finale\Papagayo"

[Setup]
AppId={{6F1D2C4B-9A3E-4E57-8B1C-2F0A7D5E9C31}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher=Stéphan Lemaire (d'après Papagayo de Mike Clifton, Lost Marble)
AppCopyright=© 2005-2014 Mike Clifton ; version 2.1 © 2026 Stéphan Lemaire
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
LicenseFile={#Source}\LICENSE.txt
OutputDir=..\Version-finale
OutputBaseFilename=Papagayo-{#MyAppVersion}-installation
SetupIconFile=papagayo.ico
UninstallDisplayIcon={app}\{#MyAppExe}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ChangesAssociations=yes
CloseApplications=yes

[Languages]
Name: "french"; MessagesFile: "compiler:Languages\French.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "italian"; MessagesFile: "compiler:Languages\Italian.isl"
Name: "german"; MessagesFile: "compiler:Languages\German.isl"
Name: "ukrainian"; MessagesFile: "compiler:Languages\Ukrainian.isl"
Name: "brazilianportuguese"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "dutch"; MessagesFile: "compiler:Languages\Dutch.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#Source}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExe}"
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExe}"; Tasks: desktopicon

[Registry]
; .pgo projects open with Papagayo (double-click)
Root: HKA; Subkey: "Software\Classes\.pgo"; ValueType: string; ValueName: ""; ValueData: "Papagayo.Project"; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Classes\Papagayo.Project"; ValueType: string; ValueName: ""; ValueData: "Papagayo project"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\Papagayo.Project\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#MyAppExe},0"
Root: HKA; Subkey: "Software\Classes\Papagayo.Project\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExe}"" ""%1"""
Root: HKA; Subkey: "Software\Classes\Applications\{#MyAppExe}\SupportedTypes"; ValueType: string; ValueName: ".pgo"; ValueData: ""

[Run]
Filename: "{app}\{#MyAppExe}"; Description: "{cm:LaunchProgram,{#MyAppName}}"; Flags: nowait postinstall skipifsilent
