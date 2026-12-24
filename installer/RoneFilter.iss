; ============================================================================
; First public release 1.0.0. AppId = the dev builds' (RoneFilter/dev-channel.json), so a public install takes a dev one over.
; RONE Eclipse — Silent Plugin Installer
; Designed to be invoked by RONE Plugins Center with /VERYSILENT flag
; ============================================================================

#ifndef MyAppVersion
  #define MyAppVersion "1.0"
#endif

[Setup]
#ifdef SIGN
; CI passes /DSIGN + /Srone=... (scripts/ci/sign-windows.ps1): Setup.exe and the
; uninstaller get an Authenticode signature. Without /DSIGN nothing changes.
SignTool=rone
SignedUninstaller=yes
SignToolRunMinimized=yes
SignToolRetryCount=3
#endif
AppId={{6ED572A2-2123-4A69-BD14-4C1A3FDA5077}
AppName=RONE Eclipse
AppVersion={#MyAppVersion}
AppPublisher=Liran Rone Kalifa
DefaultDirName={commonpf}\RONE Plugins
DisableProgramGroupPage=yes
OutputBaseFilename=RoneFilter_Installer_v{#MyAppVersion}
OutputDir=..\build-output
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
UninstallDisplayName=RONE Eclipse (RONE)
; Streamlined for silent operation
DisableWelcomePage=yes
DisableDirPage=yes
DisableReadyPage=yes
; Never let a silent plugin install force-close the running Plugins Center
; (Restart Manager would kill the app that launched this installer)
CloseApplications=no
RestartApplications=no

#include "app-icon.iss"

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

; ============================================================================
; Files — VST3 + Standalone
; ============================================================================
[Files]
; AAX for Pro Tools (Windows). Built and signed with PACE on the iLok PC (scripts/aax), then
; uploaded to the "AAX-signed" release; CI unpacks it into ..\aax\ before this compile and checks
; that its FileVersion matches CMakeLists. No signed bundle for this version = no AAX in this
; installer (skipifsourcedoesntexist), never a stale or unsigned one.
Source: "..\aax\RONE Eclipse.aaxplugin\*"; \
  DestDir: "{commoncf64}\Avid\Audio\Plug-Ins\RONE\RONE Eclipse.aaxplugin"; \
  Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist overwritereadonly uninsremovereadonly
; VST3 plugin bundle
Source: "..\RoneFilter\build-ci\RoneFilter_artefacts\Release\VST3\RONE Eclipse.vst3\*"; \
  DestDir: "{commoncf}\VST3\RONE\RONE Eclipse.vst3"; \
  Flags: ignoreversion recursesubdirs createallsubdirs

; Standalone executable
Source: "..\RoneFilter\build-ci\RoneFilter_artefacts\Release\Standalone\RONE Eclipse.exe"; \
  DestDir: "{app}"; \
  Flags: ignoreversion

; The WebView2 loader has to sit beside the standalone executable: JUCE loads
; it with LoadLibrary at runtime, and without it the UI silently falls back
; to the legacy IE control and shows an error page instead of the interface.
; CI downloads the NuGet package to <workspace>\webview2 before compiling.
Source: "..\webview2\Microsoft.Web.WebView2.1.0.1901.177\build\native\x64\WebView2Loader.dll"; \
  DestDir: "{app}"; \
  Flags: onlyifdoesntexist uninsneveruninstall

; The user manual ships with the plugin (docs/manuals in the monorepo, built by
; docs/manuals/tools). The Center's "Manual" menu entry opens it from here.
Source: "..\docs\manuals\RONE Eclipse - User Manual.pdf"; \
  DestDir: "{app}\Manuals"; \
  Flags: ignoreversion skipifsourcedoesntexist

; RONE Control's hands (the rack): the hand model and its runtime (Google MediaPipe,
; Apache 2.0, NOTICE.txt beside them), fetched by CI with scripts/ci/fetch_hands.py when
; this plugin has a rack (Source/rack.json). One folder shared by every RONE plugin with a
; rack, so it stays when this plugin is uninstalled. Without the files the installer just
; skips them (a build before the rack, a local dev build).
Source: "..\hands\mp\*"; \
  DestDir: "{app}\Hands"; \
  Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist uninsneveruninstall

; ============================================================================
; Registry — write installed version for Center detection
; ============================================================================
[Registry]
Root: HKCU; Subkey: "Software\RONE\Plugins\RoneFilter"; ValueType: string; \
  ValueName: "InstalledVersion"; ValueData: "{#MyAppVersion}"; Flags: uninsdeletekey

; A copy of this plugin at the TOP of Common Files\VST3 (JUCE's default dev-build
; target, or a hand-copied bundle) shadows the installed one in \RONE\ - a DAW
; that sees both opens whichever it scanned first, usually the stale one.
[InstallDelete]
Type: filesandordirs; Name: "{commoncf}\VST3\RONE Eclipse.vst3"
; A moduleinfo.json from an older build (VST3_AUTO_MANIFEST was on until 2026-09) describes
; that build, not this one - RONE Reverse Reverb's said "Instrument|Synth", so FL Studio kept
; listing 1.1.7, an effect, as a synth. These builds ship no manifest: drop the old one first.
Type: files; Name: "{commoncf}\VST3\RONE\RONE Eclipse.vst3\Contents\Resources\moduleinfo.json"
; The first DEV build was called RONE Filter (the same plug-in id: two copies would shadow each other)
Type: filesandordirs; Name: "{commoncf}\VST3\RONE\RONE Filter.vst3"
Type: files; Name: "{app}\RONE Filter.exe"
