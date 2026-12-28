; ============================================================================
; 2.1.59 (2.12.2026): rebuilt alone after run #469 (no macOS runner) and #470 (a ';' line after the [Code] section's end broke the compile). Outside [Code], ';' is a comment; inside it, use //.
; Signed with Authenticode by CI since 24.11.2026 (docs/CODE-SIGNING.md).
; RONE Plugins Center — Lightweight Hub Installer
; Inno Setup Script
;
; Installs ONLY the RONE Plugins Center hub application.
; Individual plugins are installed/updated through the Center itself.
;
;   RONE Plugins Center → C:\Program Files\RONE Plugins\
;   Desktop + Start Menu shortcuts
;   Registry root for RONE plugin version tracking
;
; Build from repo root:
;   iscc installer\RONE_Plugins.iss
; ============================================================================

#ifndef MyAppVersion
  #define MyAppVersion "1.0"
#endif

#define MyAppName     "RONE Plugins Center"
#define MyAppPublisher "Liran Rone Kalifa"
#define MyAppURL      "https://roneaudio.com"

[Setup]
#ifdef SIGN
; CI passes /DSIGN + /Srone=... (scripts/ci/sign-windows.ps1): Setup.exe and the
; uninstaller get an Authenticode signature. Without /DSIGN nothing changes.
SignTool=rone
SignedUninstaller=yes
SignToolRunMinimized=yes
SignToolRetryCount=3
#endif
AppId={{A1B2C3D4-E5F6-7890-ABCD-EF1234567890}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}
DefaultDirName={commonpf}\RONE Plugins
DefaultGroupName=RONE Plugins
DisableProgramGroupPage=yes
; Audit R091 (Center 2.1.4): fewer clicks for a new customer. The folder page
; shows on a first install only (auto: an upgrade keeps the folder the Center
; is in - UsePreviousAppDir, the default), and the Ready page is skipped. Inno
; still shows the Ready page when no page came before it, so an interactive
; upgrade keeps one click before it installs. The self-update runs
; /VERYSILENT and shows no page either way. The Finish page and its
; "Launch RONE Plugins Center" box ([Run] postinstall) stay.
DisableDirPage=auto
DisableReadyPage=yes
OutputBaseFilename=RONE_Plugins_Center_Installer_v{#MyAppVersion}
OutputDir=..\build-output
Compression=lzma2
SolidCompression=yes
; The look (approved by Liran 5.12.2026, mockup docs/mockups/installer-design): dark wizard, the Center's own
; icon on Setup.exe, our pictures. Inno Setup 6.7+ (CI gets 6.7.1 from choco); each picture comes in several
; sizes and Setup picks the one that fits the screen's scaling. Remake them: python installer/art/source/build.py
; WizardBackImageFile is ONE picture behind every page: nothing may sit where a page puts text.
WizardStyle=modern dark
SetupIconFile=art\setup.ico
WizardImageFile=art\wizard-side-100.png,art\wizard-side-150.png,art\wizard-side-200.png,art\wizard-side-250.png
WizardSmallImageFile=art\wizard-small-58.png,art\wizard-small-77.png,art\wizard-small-97.png,art\wizard-small-116.png,art\wizard-small-124.png,art\wizard-small-143.png,art\wizard-small-159.png
WizardBackImageFile=art\wizard-back-100.png,art\wizard-back-150.png,art\wizard-back-200.png,art\wizard-back-250.png
PrivilegesRequired=admin
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
UninstallDisplayName={#MyAppName}
UninstallDisplayIcon={app}\RONE Plugins Center.exe
; Support #193 (fix round 12, 21.11.2026): no Restart Manager, as in every
; plugin installer. Under /VERYSILENT it found the old Center still alive a
; moment after it let go of its mutex (or McAfee Framework Host scanning the
; exe), could not close it and aborted the self-update: customers were stuck
; on 2.1.31-2.1.39 with "Stopped after: go_seen". PrepareToInstall below
; waits for the old Center's process itself instead.
CloseApplications=no
RestartApplications=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

; ============================================================================
; Files — the Center application + WebView2 Runtime bootstrapper
; ============================================================================
[Files]
Source: "..\RonePluginsCenter\build-ci\RonePluginsCenter_artefacts\Release\RONE Plugins Center.exe"; \
  DestDir: "{app}"; \
  Flags: ignoreversion

; The WebView2 loader has to sit beside the standalone executable: JUCE loads
; it with LoadLibrary at runtime, and without it the UI silently falls back
; to the legacy IE control and shows an error page instead of the interface.
; CI downloads the NuGet package to <workspace>\webview2 before compiling.
Source: "..\webview2\Microsoft.Web.WebView2.1.0.1901.177\build\native\x64\WebView2Loader.dll"; \
  DestDir: "{app}"; \
  Flags: ignoreversion uninsneveruninstall

; The icon of every plugin for Windows Settings > Installed apps (GiveInstalledPluginsIcons below).
; They stay when the Center is removed: plugins still installed point at them. RONE Tonic's is in since 2.1.82.
Source: "art\app-icons\*.ico"; \
  DestDir: "{app}\Icons"; \
  Flags: ignoreversion uninsneveruninstall

; Microsoft Edge WebView2 Runtime evergreen bootstrapper.
; Only extracted/run when WebView2 is not already present (see NeedsWebView2).
Source: "MicrosoftEdgeWebview2Setup.exe"; \
  DestDir: "{tmp}"; \
  Flags: deleteafterinstall; \
  Check: NeedsWebView2

; ============================================================================
; Start Menu + Desktop shortcuts
; ============================================================================
[Icons]
; AppUserModelID: the Center may run from the user's own folder after an update without a
; permission prompt (Source/CenterHome.h). One id = one taskbar button for both places.
Name: "{group}\RONE Plugins Center"; Filename: "{app}\RONE Plugins Center.exe"; AppUserModelID: "RONE.PluginsCenter"
Name: "{group}\Uninstall {#MyAppName}"; Filename: "{uninstallexe}"
Name: "{commondesktop}\RONE Plugins Center"; Filename: "{app}\RONE Plugins Center.exe"; AppUserModelID: "RONE.PluginsCenter"

; ============================================================================
; Registry — create the RONE root key for plugin version tracking
; ============================================================================
[Registry]
Root: HKCU; Subkey: "Software\RONE\Plugins"; Flags: uninsdeletekeyifempty
; The Center's own installed version - read back by the app so it can offer
; (and apply) its own updates exactly like it does for plugins.
Root: HKCU; Subkey: "Software\RONE\Plugins\__center__"; ValueType: string;   ValueName: "InstalledVersion"; ValueData: "{#MyAppVersion}"; Flags: uninsdeletekey

; ============================================================================
; Uninstall - the folder the elevated install batch stages installers in
; (Center 2.1.4, audit R048), only when it is empty
; ============================================================================
[UninstallDelete]
Type: dirifempty; Name: "{app}\InstallCache"
; The user's own copy of the Center (Source/CenterHome.h). Two files by name, never the
; whole folder: the uninstaller is elevated and this place is not.
Type: files;      Name: "{localappdata}\RONE Plugins Center\app\RONE Plugins Center.exe"
Type: files;      Name: "{localappdata}\RONE Plugins Center\app\state.json"
Type: dirifempty; Name: "{localappdata}\RONE Plugins Center\app"
Type: dirifempty; Name: "{localappdata}\RONE Plugins Center"

; ============================================================================
; Post-install: install WebView2 Runtime (if needed), then launch the Center
; ============================================================================
[Run]
; Install the WebView2 Runtime first so the Center's UI can render.
Filename: "{tmp}\MicrosoftEdgeWebview2Setup.exe"; \
  Parameters: "/silent /install"; \
  StatusMsg: "Installing Microsoft WebView2 Runtime..."; \
  Check: NeedsWebView2; \
  Flags: waituntilterminated

Filename: "{app}\RONE Plugins Center.exe"; \
  Description: "Launch RONE Plugins Center"; \
  Flags: nowait postinstall skipifsilent

; Center 2.0 self-update (MainComponent::applyCenterUpdate): the running Center
; opens this installer with /VERYSILENT /RELAUNCH=1. Once setup is running
; elevated it waits for that Center to exit (InitializeSetup below), installs,
; and starts the new Center here - as the user, not elevated.
Filename: "{app}\RONE Plugins Center.exe"; \
  Parameters: "--updated"; \
  Flags: nowait runasoriginaluser; \
  Check: WantRelaunch

; ============================================================================
; WebView2 detection — skip the install if the runtime is already present
; ============================================================================
[Code]
// ---- Center self-update handshake ----
// The Center (Source/Main.cpp) holds the mutex "RonePluginsCenterRunning" for
// as long as it runs. With /RELAUNCH=1, setup creates "RoneCenterUpdateGo" -
// the Center's sign that permission was given and it should quit - then waits
// up to 120 s for the Center's mutex to go before it replaces the exe (30 s
// until Center 2.1.26: the Center's shutdown joins can add up to ~25 s, and an
// exe still running made setup abort with exit 5). An older Center (1.6.x) waits
// for its own exit before it starts setup and passes no /RELAUNCH, so nothing
// here changes for it.
function WantRelaunch: Boolean;
begin
  Result := ExpandConstant('{param:RELAUNCH|0}') = '1';
end;

function InitializeSetup(): Boolean;
var
  Waited: Integer;
begin
  Result := True;
  if WantRelaunch then
  begin
    CreateMutex('RoneCenterUpdateGo');
    Waited := 0;
    while CheckForMutexes('RonePluginsCenterRunning') and (Waited < 600) do
    begin
      Sleep(200);
      Waited := Waited + 1;
    end;
  end;
end;

// ---- The old Center's process, not only its mutex (support #193) ----
// The Center closes "RonePluginsCenterRunning" at the end of shutdown(), but its
// process lives on for a moment after that (JUCE and WebView2 teardown) and still
// holds the exe. Measured in the field: Restart Manager found "RONE Plugins Center"
// using our files right after InitializeSetup's wait ended. So before any file is
// replaced, wait for the process that runs from THIS install folder (or is the user's copy) to be gone.
// Returns how many such processes run; Pids gets the ids of those whose path is
// known to be ours (only these are ever closed by force). A process whose path
// Windows does not report is waited for, never killed.
const
  CenterExe = 'RONE Plugins Center.exe';
  // The copy that updated itself without a permission prompt (Source/CenterHome.h).
  // Left open, it would answer when the new Center starts and stay on the old version.
  UserCopyTail = '\rone plugins center\app\rone plugins center.exe';
  CenterExitWaitMs = 60000;

var
  WmiService: Variant;   // connected once: a WMI connect costs ~1 s

function GetTickCount: DWord; external 'GetTickCount@kernel32.dll stdcall';

function RunningCenters(var Pids: TArrayOfString): Integer;
var
  Locator, Procs, P: Variant;
  I, N: Integer;
  Want, Path: String;
begin
  Result := 0;
  N := 0;
  SetArrayLength(Pids, 0);
  Want := Lowercase(AddBackslash(ExpandConstant('{app}')) + CenterExe);
  try
    if VarIsEmpty(WmiService) then
    begin
      Locator := CreateOleObject('WbemScripting.SWbemLocator');
      WmiService := Locator.ConnectServer('.', 'root\CIMV2');
    end;
    Procs := WmiService.ExecQuery('SELECT ProcessId, ExecutablePath FROM Win32_Process WHERE Name = ''' + CenterExe + '''');
    for I := 0 to Procs.Count - 1 do
    begin
      P := Procs.ItemIndex(I);
      Path := '';
      if not VarIsNull(P.ExecutablePath) then
      begin
        Path := P.ExecutablePath;
        Path := Lowercase(Path);
      end;
      if (Path = Want) or ((Length(Path) > Length(UserCopyTail)) and
          (Copy(Path, Length(Path) - Length(UserCopyTail) + 1, Length(UserCopyTail)) = UserCopyTail)) then
      begin
        SetArrayLength(Pids, N + 1);
        Pids[N] := IntToStr(P.ProcessId);
        N := N + 1;
        Result := Result + 1;
      end
      else if Path = '' then
        Result := Result + 1;
    end;
  except
    // No WMI (a stripped Windows, a broken repository): no wait, as before.
    Log('Center process check failed: ' + GetExceptionMessage);
    Result := 0;
  end;
end;

procedure CloseCenters(const Pids: TArrayOfString);
var
  I, Code: Integer;
begin
  for I := 0 to GetArrayLength(Pids) - 1 do
  begin
    Log('Closing RONE Plugins Center, process ' + Pids[I]);
    Exec(ExpandConstant('{sys}\taskkill.exe'), '/F /PID ' + Pids[I], '', SW_HIDE, ewWaitUntilTerminated, Code);
  end;
  if GetArrayLength(Pids) > 0 then
    Sleep(1000);   // the exe's handle goes a moment after the process
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  Pids: TArrayOfString;
  Start, Waited: DWord;
begin
  Result := '';
  if WantRelaunch then
  begin
    // Self-update: the Center already said yes and is on its way out. Give its
    // teardown up to 60 s (by the clock), then close what is left of it.
    Start := GetTickCount;
    Waited := 0;
    while (RunningCenters(Pids) > 0) and (Waited < CenterExitWaitMs) do
    begin
      Sleep(250);
      Waited := GetTickCount - Start;
    end;
    if Waited > 0 then
      Log('Waited ' + IntToStr(Waited) + ' ms for the old Center to exit');
    if RunningCenters(Pids) > 0 then
      CloseCenters(Pids);
  end
  else if RunningCenters(Pids) > 0 then
  begin
    // Run by hand while the Center is open (Restart Manager used to offer this).
    if SuppressibleMsgBox('RONE Plugins Center is open. Setup will close it now to update it.',
        mbConfirmation, MB_OKCANCEL, IDOK) <> IDOK then
    begin
      Result := 'RONE Plugins Center is still open. Close it and run this installer again.';
      exit;
    end;
    CloseCenters(Pids);
  end;
end;

function WV2Installed(const RootKey: Integer; const SubKey: String): Boolean;
var
  Version: String;
begin
  Result := False;
  if RegQueryStringValue(RootKey, SubKey, 'pv', Version) then
    if (Version <> '') and (Version <> '0.0.0.0') then
      Result := True;
end;

function NeedsWebView2: Boolean;
var
  Client: String;
begin
  Client := 'Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}';
  Result := not (
    WV2Installed(HKLM, 'SOFTWARE\WOW6432Node\' + Client) or
    WV2Installed(HKLM, 'SOFTWARE\' + Client) or
    WV2Installed(HKCU, 'SOFTWARE\' + Client)
  );
end;


// ---- The plugins' icons in Windows Settings > Installed apps (Liran 24.12.2026) ----
// Installers built before installer/app-icon.iss wrote no DisplayIcon, so Windows shows a blank program
// icon. Fill it in for every plugin that lives in this folder; an entry that has an icon is left alone,
// except our own fallback (the Center's icon, for a plugin with no mark of its own yet).
procedure GiveInstalledPluginsIcons;
var
  Keys: TArrayOfString;
  I: Integer;
  Root, Key, Name, Dir, Old, Icon, Fallback: String;
begin
  Root := 'Software\Microsoft\Windows\CurrentVersion\Uninstall';
  Fallback := ExpandConstant('{app}\') + CenterExe;
  if not RegGetSubkeyNames(HKA, Root, Keys) then
    exit;
  for I := 0 to GetArrayLength(Keys) - 1 do
  begin
    Key := Root + '\' + Keys[I];
    if RegQueryStringValue(HKA, Key, 'DisplayName', Name) and
       RegQueryStringValue(HKA, Key, 'InstallLocation', Dir) and
       (CompareText(RemoveBackslash(Dir), ExpandConstant('{app}')) = 0) and
       (Copy(Name, Length(Name) - 6, 7) = ' (RONE)') then
    begin
      Old := '';
      RegQueryStringValue(HKA, Key, 'DisplayIcon', Old);
      Icon := ExpandConstant('{app}\Icons\') + Copy(Name, 1, Length(Name) - 7) + '.ico';
      if not FileExists(Icon) then
        Icon := Fallback;
      if ((Old = '') or (CompareText(Old, Fallback) = 0)) and (CompareText(Old, Icon) <> 0) then
        if not RegWriteStringValue(HKA, Key, 'DisplayIcon', Icon) then
          Log('No icon written for ' + Name);
    end;
  end;
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then
    GiveInstalledPluginsIcons;
end;

// ---- Uninstall cleanup of the per-user entries the Center writes itself ----
// The Center registers its login autostart (HKCU Run) and the ronecenter://
// handler from inside the app. Remove them only when they point at THIS
// install ({app}), so a dev build's entries are left alone.
function PointsToThisInstall(const Cmd: String): Boolean;
begin
  Result := Pos(Lowercase(ExpandConstant('{app}')), Lowercase(Cmd)) > 0;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  Cmd: String;
  Pids: TArrayOfString;
begin
  // The Center in the tray holds its own file, and the user's copy would stay behind and go on updating itself.
  if CurUninstallStep = usUninstall then
    if RunningCenters(Pids) > 0 then
      CloseCenters(Pids);
  if CurUninstallStep = usPostUninstall then
  begin
    if RegQueryStringValue(HKCU, 'Software\Microsoft\Windows\CurrentVersion\Run',
        'RONE Plugins Center', Cmd) then
      if PointsToThisInstall(Cmd) then
        RegDeleteValue(HKCU, 'Software\Microsoft\Windows\CurrentVersion\Run',
          'RONE Plugins Center');
    if RegQueryStringValue(HKCU, 'Software\Classes\ronecenter\shell\open\command',
        '', Cmd) then
      if PointsToThisInstall(Cmd) then
        RegDeleteKeyIncludingSubkeys(HKCU, 'Software\Classes\ronecenter');
  end;
end;
