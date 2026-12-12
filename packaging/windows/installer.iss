; The Windows installer, made with Inno Setup 6 from the folder `cmake --install` fills (dist/):
;
;   ISCC packaging\windows\installer.iss        -> NotaMed-Setup-<version>.exe
;
; It installs for the current user, without an administrator password. Running a newer one
; updates NotaMed. The patients' data is in %APPDATA%\notamed: nothing here touches it.

#define Version GetStringFileInfo(AddBackslash(SourcePath) + "..\..\dist\bin\notamed.exe", "ProductVersion")

[Setup]
; Identifies NotaMed from one version to the next: never change it.
AppId={{7C1B8E52-3F0A-4D4E-9B67-5A2E8D1C64F3}
AppName=NotaMed
AppVersion={#Version}
AppVerName=NotaMed {#Version}
VersionInfoVersion={#Version}
SourceDir=..\..
OutputDir=.
OutputBaseFilename=NotaMed-Setup-{#Version}
SetupIconFile=resources\icons\app.ico
UninstallDisplayIcon={app}\bin\notamed.exe
DefaultDirName={autopf}\NotaMed
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
; Nothing to choose: one page, « Installer ».
DisableDirPage=yes
DisableProgramGroupPage=yes
; Asks to close NotaMed first (main.cpp holds this mutex), so that it makes its backup.
AppMutex=NotaMedRunning
CloseApplications=no
SolidCompression=yes

[Languages]
Name: "fr"; MessagesFile: "compiler:Languages\French.isl"

[Messages]
fr.ConfirmUninstall=Voulez-vous vraiment désinstaller %1 ?%n%nVos patients, vos ordonnances et vos sauvegardes sont conservés sur cet ordinateur.

[InstallDelete]
; What an earlier version had and this one may not.
Type: filesandordirs; Name: "{app}\bin"
Type: filesandordirs; Name: "{app}\licenses"
Type: filesandordirs; Name: "{app}\plugins"
Type: filesandordirs; Name: "{app}\qml"
Type: filesandordirs; Name: "{app}\translations"

[Files]
Source: "dist\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion

[Icons]
Name: "{autoprograms}\NotaMed"; Filename: "{app}\bin\notamed.exe"
Name: "{autodesktop}\NotaMed"; Filename: "{app}\bin\notamed.exe"

[Run]
Filename: "{app}\bin\notamed.exe"; Description: "{cm:LaunchProgram,NotaMed}"; Flags: nowait postinstall skipifsilent
