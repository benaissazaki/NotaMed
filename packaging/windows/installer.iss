; The Windows installer, made with Inno Setup 6 from the folder `cmake --install` fills (dist/):
;
;   ISCC packaging\windows\installer.iss        -> Cabinet-Setup-<version>.exe
;
; It installs for the current user, without an administrator password. Running a newer one
; updates Cabinet. The patients' data is in %APPDATA%\cabinet: nothing here touches it.

#define Version GetStringFileInfo(AddBackslash(SourcePath) + "..\..\dist\bin\cabinet.exe", "ProductVersion")

[Setup]
; Identifies Cabinet from one version to the next: never change it.
AppId={{7C1B8E52-3F0A-4D4E-9B67-5A2E8D1C64F3}
AppName=Cabinet
AppVersion={#Version}
AppVerName=Cabinet {#Version}
VersionInfoVersion={#Version}
SourceDir=..\..
OutputDir=.
OutputBaseFilename=Cabinet-Setup-{#Version}
SetupIconFile=resources\icons\app.ico
UninstallDisplayIcon={app}\bin\cabinet.exe
DefaultDirName={autopf}\Cabinet
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
; Nothing to choose: one page, « Installer ».
DisableDirPage=yes
DisableProgramGroupPage=yes
; Asks to close Cabinet first (main.cpp holds this mutex), so that it makes its backup.
AppMutex=CabinetRunning
CloseApplications=no
SolidCompression=yes

[Languages]
Name: "fr"; MessagesFile: "compiler:Languages\French.isl"

[Messages]
fr.ConfirmUninstall=Voulez-vous vraiment désinstaller %1 ?%n%nVos patients, vos ordonnances et vos sauvegardes sont conservés sur cet ordinateur.

[InstallDelete]
; What an earlier version had and this one may not.
Type: filesandordirs; Name: "{app}\bin"
Type: filesandordirs; Name: "{app}\plugins"
Type: filesandordirs; Name: "{app}\qml"
Type: filesandordirs; Name: "{app}\translations"

[Files]
Source: "dist\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion

[Icons]
Name: "{autoprograms}\Cabinet"; Filename: "{app}\bin\cabinet.exe"
Name: "{autodesktop}\Cabinet"; Filename: "{app}\bin\cabinet.exe"

[Run]
Filename: "{app}\bin\cabinet.exe"; Description: "{cm:LaunchProgram,Cabinet}"; Flags: nowait postinstall skipifsilent
