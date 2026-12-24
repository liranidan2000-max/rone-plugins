; The plugin's own icon in Windows Settings > Installed apps (Liran 24.12.2026: the list showed a blank program icon).
; Every plugin installer has  #include "app-icon.iss"  after its [Setup] section, just before [Languages]: the icon is
; found by that installer's AppName, art\app-icons\<AppName>.ico. Make them with art\source\app_icons.py.
; A missing icon stops the compile on purpose. Plugins installed before this get theirs from the Center's installer.
#define RoneAppIcon SetupSetting("AppName") + ".ico"

[Setup]
UninstallDisplayIcon={app}\Icons\{#RoneAppIcon}

[Files]
Source: "{#ExtractFilePath(__PATHFILENAME__)}\art\app-icons\{#RoneAppIcon}"; DestDir: "{app}\Icons"; Flags: ignoreversion

