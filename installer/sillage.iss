; Sillage installer (Inno Setup 6). Run by scripts\windows\package-win.ps1, which defines:
;   /DAppVersion=1.0.0-rc.1  /DAppVersionNum=1.0.0.0  /DStageDir=<folder to install>

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef AppVersionNum
  #define AppVersionNum "0.0.0.0"
#endif
#ifndef StageDir
  #error StageDir must be defined (see package-win.ps1)
#endif

[Setup]
AppId={{C915AB68-5E9D-4AD5-8B43-2C2207E7890D}
AppName=Sillage
AppVersion={#AppVersion}
AppVerName=Sillage {#AppVersion}
AppPublisher=morfredus
AppPublisherURL=https://github.com/morfredus/sillage
AppCopyright=Copyright (C) 2026 morfredus
VersionInfoVersion={#AppVersionNum}
VersionInfoProductName=Sillage
VersionInfoProductVersion={#AppVersionNum}
VersionInfoProductTextVersion={#AppVersion}
DefaultDirName={autopf}\sillage
DefaultGroupName=Sillage
AllowNoIcons=yes
LicenseFile={#StageDir}\license.txt
UninstallDisplayIcon={app}\sillage.exe
OutputBaseFilename=sillage-{#AppVersion}-win64-setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; Per-user installation is possible without administrator rights (the choice is offered at start).
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "french"; MessagesFile: "compiler:Languages\French.isl"

[Files]
Source: "{#StageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Sillage"; Filename: "{app}\sillage.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\Sillage"; Filename: "{app}\sillage.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "shellmenu"; Description: "{cm:ShellMenuTask}"; GroupDescription: "{cm:ShellMenuGroup}"
Name: "updatecheck"; Description: "{cm:UpdateCheckTask}"; GroupDescription: "{cm:UpdateCheckGroup}"
Name: "prereleases"; Description: "{cm:PrereleasesTask}"; GroupDescription: "{cm:UpdateCheckGroup}"; Flags: unchecked

[CustomMessages]
english.ShellMenuGroup=Windows Explorer
english.ShellMenuTask=Add "Add to Sillage" to the right-click menu of folders
english.ShellMenu=Add to Sillage
french.ShellMenuGroup=Explorateur Windows
french.ShellMenuTask=Ajouter « Ajouter à Sillage » au menu du clic droit des dossiers
french.ShellMenu=Ajouter à Sillage
english.UpdateCheckGroup=New-version check
english.UpdateCheckTask=Look for a new version once a day (asks GitHub; nothing else is sent)
english.PrereleasesTask=Also tell me about beta and release candidates (otherwise final versions only)
french.UpdateCheckGroup=Recherche de nouvelle version
french.UpdateCheckTask=Rechercher une nouvelle version une fois par jour (interroge GitHub ; rien d'autre n'est envoyé)
french.PrereleasesTask=Me signaler aussi les versions bêta et candidates (sinon, versions finales seulement)

[Registry]
; The same entries as the box in the program's settings (HKCU\Software\Classes\Directory\shell\sillage): always
; per-user, so the program sees them as its own and can remove them. Windows 11 shows them under "Show more options".
Root: HKCU; Subkey: "Software\Classes\Directory\shell\sillage"; ValueType: string; ValueName: ""; ValueData: "{cm:ShellMenu}"; Flags: uninsdeletekey; Tasks: shellmenu
Root: HKCU; Subkey: "Software\Classes\Directory\shell\sillage"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\sillage.exe"",0"; Tasks: shellmenu
Root: HKCU; Subkey: "Software\Classes\Directory\shell\sillage\command"; ValueType: string; ValueName: ""; ValueData: """{app}\sillage.exe"" --add-folder ""%1"""; Tasks: shellmenu
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\sillage"; ValueType: string; ValueName: ""; ValueData: "{cm:ShellMenu}"; Flags: uninsdeletekey; Tasks: shellmenu
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\sillage"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\sillage.exe"",0"; Tasks: shellmenu
Root: HKCU; Subkey: "Software\Classes\Directory\Background\shell\sillage\command"; ValueType: string; ValueName: ""; ValueData: """{app}\sillage.exe"" --add-folder ""%V"""; Tasks: shellmenu
; The same keys as the settings window (QSettings keeps them in the registry). The new-version check is ticked as the
; program has it by default, and an unticked box writes "false"; the beta option, off by default, writes only when ticked.
Root: HKCU; Subkey: "Software\sillage\sillage\updates"; ValueType: string; ValueName: "check"; ValueData: "true"; Tasks: updatecheck
Root: HKCU; Subkey: "Software\sillage\sillage\updates"; ValueType: string; ValueName: "check"; ValueData: "false"; Tasks: not updatecheck
Root: HKCU; Subkey: "Software\sillage\sillage\updates"; ValueType: string; ValueName: "prereleases"; ValueData: "true"; Tasks: prereleases

[Run]
Filename: "{app}\sillage.exe"; Description: "{cm:LaunchProgram,Sillage}"; Flags: nowait postinstall skipifsilent

; The user's settings (registry) and catalogs are kept on purpose when uninstalling.
