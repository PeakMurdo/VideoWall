; VideoWall 动态壁纸 安装脚本（Inno Setup 6）
; Media Foundation 优先解码 + FFmpeg 静态库兜底；D3D11/DirectComposition 桌面渲染

#define MyAppName "VideoWall 动态壁纸"
#define MyAppVersion "2.3.8.5"
#define MyAppExe "VideoWall.exe"
#define MyAppId "VideoWallOfficial"

[Setup]
AppId={{9B1A7C42-5E31-4C0B-9A47-2F6D5C8B1043}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher=VideoWall
AppComments=让桌面活起来
DefaultDirName={localappdata}\Programs\VideoWall
DefaultGroupName={#MyAppName}
PrivilegesRequired=lowest
UninstallDisplayIcon={app}\{#MyAppExe}
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\dist
OutputBaseFilename=VideoWall_Setup_{#MyAppVersion}
SetupIconFile=app.ico
LicenseFile=软件许可与免责声明.txt
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "chinese"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "创建桌面快捷方式"; Flags: unchecked
Name: "autostart"; Description: "开机自动启动（静默启动，直接上壁纸）"

[Files]
Source: "..\app\VideoWall.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "app.ico"; DestDir: "{app}"; DestName: "VideoWall.ico"; Flags: ignoreversion
Source: "软件许可与免责声明.txt"; DestDir: "{app}"; Flags: ignoreversion

[Dirs]
Name: "{app}\wallpapers"
Name: "{app}\thumbs"

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExe}"; IconFilename: "{app}\VideoWall.ico"
Name: "{group}\卸载 {#MyAppName}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExe}"; IconFilename: "{app}\VideoWall.ico"; Tasks: desktopicon

[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; \
    ValueName: "VideoWall"; ValueData: """{app}\{#MyAppExe}"" -silent"; \
    Flags: uninsdeletevalue; Tasks: autostart
; 卸载时把配置键和启动项记录一起清掉，避免残留影响其它软件
Root: HKCU; Subkey: "Software\VideoWallOfficial"; ValueType: none; Flags: dontcreatekey uninsdeletekey
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: none; ValueName: "VideoWall"; Flags: dontcreatekey uninsdeletevalue
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\Run"; ValueType: none; ValueName: "VideoWall"; Flags: dontcreatekey uninsdeletevalue

[Run]
Filename: "{app}\{#MyAppExe}"; Description: "立即启动 {#MyAppName}"; Flags: nowait postinstall skipifsilent

[UninstallRun]
Filename: "{cmd}"; Parameters: "/c taskkill /F /IM {#MyAppExe} >nul 2>&1"; Flags: runhidden; RunOnceId: "KillMain"
Filename: "{cmd}"; Parameters: "/c ping -n 6 127.0.0.1 >nul"; Flags: runhidden; RunOnceId: "WaitHandle"

[UninstallDelete]
Type: files; Name: "{app}\debug.log"
Type: dirifempty; Name: "{app}\thumbs"
Type: dirifempty; Name: "{app}\wallpapers"
Type: dirifempty; Name: "{app}"

[Code]
function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  ResultCode: Integer;
begin
  { 覆盖安装时先结束正在运行的程序，避免文件被占用 }
  Exec(ExpandConstant('{cmd}'), '/c taskkill /F /IM VideoWall.exe >nul 2>&1',
       '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  Result := '';
end;

{ 卸载收尾：清掉壁纸库/缩略图/剩余目录，并把注册表再杀一遍 }
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  WpDir, ThumbDir, AppDir: String;
  ResultCode: Integer;
begin
  if CurUninstallStep = usPostUninstall then
  begin
    Exec(ExpandConstant('{cmd}'), '/c taskkill /F /IM VideoWall.exe >nul 2>&1',
         '', SW_HIDE, ewWaitUntilTerminated, ResultCode);

    AppDir := ExpandConstant('{app}');
    WpDir := ExpandConstant('{app}\wallpapers');
    ThumbDir := ExpandConstant('{app}\thumbs');

    if MsgBox('是否同时删除壁纸库与缩略图缓存？' + #13#10 + #13#10 +
              '壁纸库：' + WpDir + #13#10 +
              '缩略图：' + ThumbDir + #13#10 + #13#10 +
              '选“是”连同你添加的素材一起清空（最彻底）；选“否”只删程序，保留素材。',
              mbConfirmation, MB_YESNO) = IDYES then
    begin
      DelTree(WpDir, True, True, True);
      DelTree(ThumbDir, True, True, True);
      RemoveDir(AppDir);
    end;

    { 注册表兜底：配置键、开机启动、StartupApproved 记录 }
    RegDeleteKeyIncludingSubkeys(HKEY_CURRENT_USER, 'Software\VideoWallOfficial');
    RegDeleteValue(HKEY_CURRENT_USER, 'Software\Microsoft\Windows\CurrentVersion\Run', 'VideoWall');
    RegDeleteValue(HKEY_CURRENT_USER,
      'Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\Run', 'VideoWall');
  end;
end;

