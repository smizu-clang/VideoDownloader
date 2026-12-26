#ifndef AppVersion
  #error AppVersion must be supplied
#endif
#ifndef StageDir
  #error StageDir must be supplied
#endif

[Setup]
AppId={{D70E01C7-2870-4C19-A3F7-4D8EAF649DC5}
AppName=VideoDownloader
AppVersion={#AppVersion}
AppPublisher=smizu-clang
AppPublisherURL=https://github.com/smizu-clang/VideoDownloader
DefaultDirName={localappdata}\Programs\VideoDownloader
DefaultGroupName=VideoDownloader
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
UninstallDisplayIcon={app}\bin\VideoDownloader.exe
SetupIconFile=..\..\resources\VideoDownloader.ico
OutputBaseFilename=VideoDownloader-{#AppVersion}-win-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Files]
Source: "{#StageDir}\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion

[Icons]
Name: "{group}\VideoDownloader"; Filename: "{app}\bin\VideoDownloader.exe"
