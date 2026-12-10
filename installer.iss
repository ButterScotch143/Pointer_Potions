
#define MyAppName "Pointer Potions: Alchemy Lab"
#define MyAppVersion "1.0.0"
#define MyAppExeName "Pointer_Potions.exe"

[Setup]
AppId={{8D9C42A1-7B35-4C21-9A65-2F0E7B4D1234}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher=Pointer Potions Development Team
DefaultDirName={localappdata}\Programs\Pointer Potions
DefaultGroupName=Pointer Potions
UninstallDisplayIcon={app}\{#MyAppExeName}
OutputDir=InstallerOutput
OutputBaseFilename=Pointer_Potions_Setup
Compression=lzma
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=lowest

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional shortcuts:"; Flags: unchecked

[Files]
Source: "Pointer_Potions.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "libraylib.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "glfw3.dll"; DestDir: "{app}"; Flags: ignoreversion

Source: "resources\*"; DestDir: "{app}\resources"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "DrawnAssets\*"; DestDir: "{app}\DrawnAssets"; Flags: ignoreversion recursesubdirs createallsubdirs
[Icons]
Name: "{group}\Pointer Potions"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"
Name: "{autodesktop}\Pointer Potions"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"; Tasks: desktopicon
