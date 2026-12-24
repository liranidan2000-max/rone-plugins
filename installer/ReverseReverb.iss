; ============================================================================
; Signed with Authenticode by CI since 24.11.2026, the Pro Tools plug-in with the same certificate (docs/CODE-SIGNING.md).
; ReverseReverb — Silent Plugin Installer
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
AppId={{B2C3D4E5-F6A7-8901-BCDE-F12345678901}
AppName=RONE Reverse Reverb
AppVersion={#MyAppVersion}
AppPublisher=Liran Rone Kalifa
DefaultDirName={commonpf}\RONE Plugins
DisableProgramGroupPage=yes
OutputBaseFilename=ReverseReverb_Installer_v{#MyAppVersion}
OutputDir=..\build-output
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
UninstallDisplayName=RONE Reverse Reverb (RONE)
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
Source: "..\aax\RONE Reverse Reverb.aaxplugin\*"; \
  DestDir: "{commoncf64}\Avid\Audio\Plug-Ins\RONE\RONE Reverse Reverb.aaxplugin"; \
  Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist overwritereadonly uninsremovereadonly
; VST3 plugin bundle
Source: "..\ReverseReverbVST\build-ci\ReverseReverb_artefacts\Release\VST3\RONE Reverse Reverb.vst3\*"; \
  DestDir: "{commoncf}\VST3\RONE\RONE Reverse Reverb.vst3"; \
  Flags: ignoreversion recursesubdirs createallsubdirs

; Standalone executable
Source: "..\ReverseReverbVST\build-ci\ReverseReverb_artefacts\Release\Standalone\RONE Reverse Reverb.exe"; \
  DestDir: "{app}"; \
  Flags: ignoreversion

; Not needed by this build: the plugin and the standalone link WebView2's
; loader statically (JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 in the
; product's CMakeLists.txt). The DLL is still installed for older builds on
; disk that predate static linking and load it at runtime, and it is never
; uninstalled because {app} is shared with them (audit R247).
; CI downloads the NuGet package to <workspace>\webview2 before compiling.
Source: "..\webview2\Microsoft.Web.WebView2.1.0.1901.177\build\native\x64\WebView2Loader.dll"; \
  DestDir: "{app}"; \
  Flags: onlyifdoesntexist uninsneveruninstall


; The user manual ships with the plugin (docs/manuals in the monorepo, built by
; docs/manuals/tools). The Center's "Manual" menu entry opens it from here.
Source: "..\docs\manuals\RONE Reverse Reverb - User Manual.pdf"; \
  DestDir: "{app}\Manuals"; \
  Flags: ignoreversion restartreplace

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
Root: HKCU; Subkey: "Software\RONE\Plugins\ReverseReverb"; ValueType: string; \
  ValueName: "InstalledVersion"; ValueData: "{#MyAppVersion}"; Flags: uninsdeletekey

; ============================================================================
; The plugin was called "ReverseReverb" before this build. Left behind, a DAW
; rescan lists it twice - one plugin code, two names - and half the time the
; user loads the stale copy. The plugin code is unchanged, so projects that
; saved the old name load the renamed plugin without a remap.
; ============================================================================
[InstallDelete]
; A copy of this plugin at the TOP of Common Files\VST3 (JUCE's default dev-build
; target, or a hand-copied bundle) shadows the installed one in \RONE\ - a DAW
; that sees both opens whichever it scanned first, usually the stale one.
Type: filesandordirs; Name: "{commoncf}\VST3\RONE Reverse Reverb.vst3"
Type: filesandordirs; Name: "{commoncf}\VST3\RONE\ReverseReverb.vst3"
Type: files; Name: "{app}\ReverseReverb.exe"
; A moduleinfo.json from an older build (VST3_AUTO_MANIFEST was on until 2026-09) describes
; that build, not this one - RONE Reverse Reverb's said "Instrument|Synth", so FL Studio kept
; listing 1.1.7, an effect, as a synth. These builds ship no manifest: drop the old one first.
; (Plugins Center 1.6.0, Settings > DELETE OLD VERSIONS, clears it on existing installs too.)
Type: files; Name: "{commoncf}\VST3\RONE\RONE Reverse Reverb.vst3\Contents\Resources\moduleinfo.json"
