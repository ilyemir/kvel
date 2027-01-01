#define MyAppName "VIGIL"
#define MyAppVersion "1.5.0"
#define MyAppPublisher "ilyemir"
#define MyAppURL "https://github.com/ilyemir/vigil"
#define MyAppExeName "vigil.exe"

[Setup]
AppId={{8F3B4A7E-2D9C-4E12-A5B1-0E7A2C6F9D41}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
DefaultDirName={localappdata}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
OutputDir=..\dist
OutputBaseFilename=vigil-v{#MyAppVersion}-windows-setup
SetupIconFile=..\assets\logo.ico
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a Desktop shortcut"; GroupDescription: "Shortcuts:"

[Files]
Source: "..\vigil.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\assets\scenes\*.rgb"; DestDir: "{app}\assets\scenes"; Flags: ignoreversion
Source: "..\assets\audio\*.pcm"; DestDir: "{app}\assets\audio"; Flags: ignoreversion
Source: "..\assets\logo.ico"; DestDir: "{app}\assets"; Flags: ignoreversion
Source: "..\assets\logo.png"; DestDir: "{app}\assets"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "Launch-VIGIL.bat"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; IconFilename: "{app}\assets\logo.ico"; WorkingDir: "{app}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; IconFilename: "{app}\assets\logo.ico"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "Launch VIGIL now"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent
