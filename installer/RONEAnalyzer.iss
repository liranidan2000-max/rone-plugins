; 2026-10-26: rebuilt for the macOS .pkg - run #323 lost it to Apple notarization timeouts (fixed in b9db578)
; Signed with Authenticode by CI since 24.11.2026, the Bridge and the Channel too, the Pro Tools plug-in with the same certificate (docs/CODE-SIGNING.md).
; ============================================================================
; RONE Analyzer — Silent Installer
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
AppId={{E7F8A9B0-C1D2-3456-EF01-6789ABCDEF01}
AppName=RONE Analyzer
AppVersion={#MyAppVersion}
AppPublisher=Liran Rone Kalifa
DefaultDirName={commonpf}\RONE Plugins
DisableProgramGroupPage=yes
OutputBaseFilename=RONEAnalyzer_Installer_v{#MyAppVersion}
OutputDir=..\build-output
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
UninstallDisplayName=RONE Analyzer (RONE)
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
; Files — the standalone analyser plus its VST3 companion. The bridge sits
; on the DAW's master bus: it taps the master for the analyser to measure
; and renders band solo / mono inside the DAW's own signal path.
; ============================================================================
[Files]
; AAX for Pro Tools (Windows): the Bridge and the Channel. Built and signed with PACE on the
; iLok PC (scripts/aax), uploaded to the "AAX-signed" release; CI unpacks them into ..\aax\
; before this compile and checks that their FileVersion matches CMakeLists. No signed bundle
; for this version = no AAX in this installer (skipifsourcedoesntexist). Pro Tools marks every
; AAX it scanned read-only, hence overwritereadonly / uninsremovereadonly.
Source: "..\aax\RONE Analyzer Bridge.aaxplugin\*"; \
  DestDir: "{commoncf64}\Avid\Audio\Plug-Ins\RONE\RONE Analyzer Bridge.aaxplugin"; \
  Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist overwritereadonly uninsremovereadonly
Source: "..\aax\RONE Analyzer Channel.aaxplugin\*"; \
  DestDir: "{commoncf64}\Avid\Audio\Plug-Ins\RONE\RONE Analyzer Channel.aaxplugin"; \
  Flags: ignoreversion recursesubdirs createallsubdirs skipifsourcedoesntexist overwritereadonly uninsremovereadonly
Source: "..\RONEAnalyzer\build-ci\RONEAnalyzer_artefacts\Release\RONE Analyzer.exe"; \
  DestDir: "{app}"; \
  Flags: ignoreversion

; The WebView2 loader has to sit beside the executable: JUCE loads it with
; LoadLibrary at runtime, and without it the UI silently falls back to the
; legacy IE control and shows an error page instead of the instrument.
; CI downloads the NuGet package to <workspace>\webview2 before compiling.
Source: "..\webview2\Microsoft.Web.WebView2.1.0.1901.177\build\native\x64\WebView2Loader.dll"; \
  DestDir: "{app}"; \
  Flags: onlyifdoesntexist uninsneveruninstall

Source: "..\RONEAnalyzer\build-ci\RONEBridge_artefacts\Release\VST3\RONE Analyzer Bridge.vst3\*"; \
  DestDir: "{commoncf64}\VST3\RONE Analyzer Bridge.vst3"; \
  Flags: ignoreversion recursesubdirs createallsubdirs

; RONE Analyzer Channel (1.3.32): the small plugin for a mixer channel - KICK,
; BASS, VOX - whose spectrum the analyzer draws over the master's. Built from
; the same CMake project as the Bridge, installed beside it.
Source: "..\RONEAnalyzer\build-ci\RONEChannel_artefacts\Release\VST3\RONE Analyzer Channel.vst3\*"; \
  DestDir: "{commoncf64}\VST3\RONE Analyzer Channel.vst3"; \
  Flags: ignoreversion recursesubdirs createallsubdirs

; The licence and the third-party notices travel with the binary. The JUCE
; Starter tier and the absent ASIO SDK are both licence conditions, and a
; condition nobody can read is a condition nobody can keep.
Source: "..\RONEAnalyzer\LICENSE";         DestDir: "{app}"; DestName: "RONE Analyzer LICENSE.txt"; Flags: ignoreversion
Source: "..\RONEAnalyzer\THIRD-PARTY.md";  DestDir: "{app}"; DestName: "RONE Analyzer THIRD-PARTY.txt"; Flags: ignoreversion

; The interface typefaces are embedded in the executable. The SIL Open Font
; License permits that; it requires the licence texts to travel with them.
Source: "..\RONEAnalyzer\Resources\fonts\OFL-Inter.txt"; DestDir: "{app}"; DestName: "Inter OFL.txt"; Flags: ignoreversion
Source: "..\RONEAnalyzer\Resources\fonts\OFL-JetBrainsMono.txt"; DestDir: "{app}"; DestName: "JetBrains Mono OFL.txt"; Flags: ignoreversion

; The user manual ships with the plugin (docs/manuals in the monorepo, built by
; docs/manuals/tools). The Center's "Manual" menu entry opens it from here.
Source: "..\docs\manuals\RONE Analyzer - User Manual.pdf"; \
  DestDir: "{app}\Manuals"; \
  Flags: ignoreversion

; ============================================================================
; Shortcuts — a standalone application, unlike the plugins, is something you
; actually launch.
; ============================================================================
[Icons]
Name: "{commonprograms}\RONE Analyzer"; Filename: "{app}\RONE Analyzer.exe"


; ============================================================================
; Registry — write installed version for Center detection
; ============================================================================
[Registry]
Root: HKCU; Subkey: "Software\RONE\Plugins\RONEAnalyzer"; ValueType: string; \
  ValueName: "InstalledVersion"; ValueData: "{#MyAppVersion}"; Flags: uninsdeletekey

; ============================================================================
; The bridge was called "RONE Bridge" before this build. Left behind, a DAW
; rescan lists the plugin twice - one plugin code, two names - and half the
; time the user loads the stale copy.
; ============================================================================
[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\RONE Bridge.vst3"
; A moduleinfo.json from an older build (VST3_AUTO_MANIFEST was on until 2026-09) describes
; that build, not this one - RONE Reverse Reverb's said "Instrument|Synth", so FL Studio kept
; listing 1.1.7, an effect, as a synth. These builds ship no manifest: drop the old one first.
Type: files; Name: "{commoncf64}\VST3\RONE Analyzer Bridge.vst3\Contents\Resources\moduleinfo.json"
Type: files; Name: "{commoncf64}\VST3\RONE Analyzer Channel.vst3\Contents\Resources\moduleinfo.json"
