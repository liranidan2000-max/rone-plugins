#pragma once
#include <JuceHeader.h>

// ============================================================================
// Plugin status — determined by comparing remote version vs local registry
// ============================================================================
enum class PluginStatus
{
    NotInstalled,
    UpToDate,
    UpdateAvailable,
    Queued,           // waiting in the download queue behind another plugin
    Downloading,
    ReadyToInstall,   // downloaded and verified; installs with the rest of the batch (one permission prompt)
    Installing,
    WaitingForHost,   // downloaded; a DAW or the standalone still holds the files (Windows)
    Uninstalling,     // the plugin's own uninstaller is running (the card's UNINSTALL)
    Error
};

// Downloading, installing, uninstalling... anything a refresh must not reset and
// a second click must not start again.
inline bool isBusyStatus (PluginStatus s) noexcept
{
    return s == PluginStatus::Queued || s == PluginStatus::Downloading || s == PluginStatus::ReadyToInstall
        || s == PluginStatus::Installing || s == PluginStatus::WaitingForHost || s == PluginStatus::Uninstalling;
}

// ============================================================================
// Lightweight struct holding everything the UI needs per plugin
// ============================================================================
struct PluginInfo
{
    juce::String id;
    juce::String name;
    juce::String description;
    juce::String remoteVersion;
    juce::String installedVersion;    // empty if not installed
    juce::String whatsNew;
    juce::String downloadUrl;
    juce::String downloadUrlMac;      // .pkg URL for macOS
    juce::String sha256;
    juce::String sha256Mac;           // hash of the macOS .pkg (may be empty)
    juce::String standaloneExe;
    juce::String vst3Bundle;
    juce::String auBundle;            // e.g. "RONE Reverse Reverb.component"
    juce::String manualPdf;           // "RONE Stutter - User Manual.pdf" (ships in the install folder)
    juce::String videoUrl;            // the YouTube guide; empty until the plugin has one
    juce::String registryKey;
    juce::String type;                // "plugin" or "standalone"
    juce::StringArray formats;
    PluginStatus status = PluginStatus::NotInstalled;
    double       downloadProgress = 0.0;
    juce::String waitingFor;          // WaitingForHost: the program to close ("FL Studio"); empty = its own window

    // Individual LIFETIME pricing, carried straight from the manifest so the
    // Center never keeps a second price list. Held as vars because only the
    // plugins sold on their own have them, and absent has to stay absent all
    // the way to the UI — a defaulted 0 would read as "free".
    juce::var    price;               // regular USD
    juce::var    launchPrice;         // what is actually charged during the sale
    juce::String storeUrl;            // product page to send a locked card to

    // Center 2.0 catalog fields. All optional: an older manifest leaves them
    // empty and the page falls back to what it can say without them.
    bool              free = false;   // unlocked by any signed-in RONE account
    int               giftMinPaid = 0; // a gift (RONE Hook): opens only when the server lists it in this account's owned (3 paid plugins or a paid ALL ACCESS)
    bool              dev  = false;   // from the DEV CHANNEL: a plug-in in development, shown only to Liran's accounts
    bool              app  = false;   // the manifest's "apps": a RONE app given to customers (RONE VST MANAGER), not a plug-in

    // Sold apart (8.12.2026: a special-edition line, sold on its own). Opens ONLY when the server's signed
    // owned list names it - never ALL ACCESS, open mode, a Lemon Squeezy serial or a gift claim - and is
    // never counted as one of "all N plugins". Absent = an ordinary catalog plug-in, as before.
    bool              soldApart = false;
    juce::String      collection;     // "<label>": the page groups such cards in their own section under it
    bool              library = false; // ships a sample library: after an install the Center downloads it (LibrarySync.h)
    juce::StringArray categories;     // "transitions", "space", "rhythm", "vocal", "mix"
    juce::StringArray tags;           // what a producer types: "riser", "vocal chop"
    juce::String      accent;         // the plugin's own neon, "#2BD9FF"
    juce::String      released;       // "2026-10-04": a plugin younger than a month reads as NEW
    juce::String      previewDry;     // https://roneaudio.com/media/previews/<id>-dry.mp3
    juce::String      previewWet;
    juce::String      innoAppId;      // "{GUID}": the installer's AppId, so a new plugin needs no Center release
    juce::int64       sizeBytes = 0;  // this platform's installer
    juce::var         i18n;           // {"pt": {"description": ...}, "es": {...}}: the page picks the user's language
};

// ============================================================================
// VersionChecker — reads/writes Windows Registry, compares version strings
// ============================================================================
class VersionChecker
{
public:
    // Read the installed version from the Windows Registry.
    // Returns empty string if not installed.
    static juce::String getInstalledVersion (const juce::String& registryKey);

    // Write (or create) the installed version after a successful install.
    static void setInstalledVersion (const juce::String& registryKey,
                                     const juce::String& version);

    // True if remoteVersion is newer than installedVersion.
    // Uses simple semantic-version comparison (major.minor.patch).
    static bool isNewerVersion (const juce::String& installed,
                                const juce::String& remote);

    // installedVersion + status from what is on this machine now: the installer's
    // record first, then the files themselves (a manual install shows as "?").
    static void refreshInstallState (PluginInfo& info);

    // Windows: the command line the plugin's Inno uninstaller registered
    // (UninstallString); empty when there is none, and on macOS.
    static juce::String getUninstallCommand (const juce::String& registryKey);

    // Forget the version the Center stamped for this plugin (after an uninstall).
    static void clearInstalledVersion (const juce::String& registryKey);

    // Audit R050: the SHA256 of the installer the Center last installed for this
    // plugin, kept with the version that was on disk right after it. While the
    // manifest still offers that very file and that version is still what is
    // installed, a different version LABEL is not an update - before 2.1.4 a label
    // that differed from the exe's own version was offered (and installed) forever.
    static void setInstalledSha (const juce::String& registryKey, const juce::String& sha256);

    // The installer AppId the manifest names for a plugin (Windows). The built-in
    // table below stays the fallback for manifests written before the field.
    static void registerInnoAppId (const juce::String& registryKey, const juce::String& appId);

    // macOS: the version inside an installed bundle's Info.plist ("1.1.10"), for
    // a plugin installed from the website's .pkg - the Center never stamped it.
    static juce::String readBundleVersion (const juce::File& bundle);

    // Determine the PluginStatus from the two version strings.
    static PluginStatus determineStatus (const juce::String& installed,
                                          const juce::String& remote);

    // The RONE Analyzer's plug-in bundles, without extension: "RONE Analyzer
    // Bridge" (master bus) and, since 1.3.32, "RONE Analyzer Channel" (per track).
    // Its installer puts them at the top of the VST3 folder, outside the RONE
    // subfolder, so the manifest's vst3_bundle is empty for it. One list for the
    // uninstall, the in-use checks and the install batch's holder scan (2.1.26:
    // the Channel was unknown to all three, so a DAW holding only a Channel made
    // an Analyzer update fail with no program named).
    static juce::StringArray analyzerBundleNames();

    // Check whether the standalone exe or VST3/AU bundle exists on disk.
    static bool isStandaloneInstalled (const juce::String& exeName);
    static bool isVst3Installed       (const juce::String& bundleName);
    static bool isAUInstalled         (const juce::String& bundleName);

    // Get the install directories.
    static juce::File getStandaloneInstallDir();
    static juce::File getVst3InstallDir();
    // Windows: C:\Program Files\Common Files\Avid\Audio\Plug-Ins\RONE, where each plugin's
    // installer puts its AAX (Pro Tools) since 20.11.2026. Elsewhere: an empty File.
    static juce::File getAaxInstallDir();
    // "RONE Clipper.vst3" -> "RONE Clipper.aaxplugin" (the AAX bundle has the PRODUCT_NAME too).
    static juce::String aaxBundleFor (const juce::String& vst3Bundle)
    {
        return vst3Bundle.endsWithIgnoreCase (".vst3") ? vst3Bundle.dropLastCharacters (5) + ".aaxplugin" : juce::String();
    }
    static juce::File getAUInstallDir();

   #if JUCE_MAC
    // Center 2.1: a plugin that is not already on the Mac system-wide installs
    // into the user's own folders, with no password - ~/Library/Audio/Plug-Ins/
    // VST3 and Components, ~/Applications, and the manual in Application Support.
    // Every DAW scans the user folders too.
    static juce::File getUserVst3Dir();
    static juce::File getUserAUDir();
    static juce::File getUserAppsDir();
    static juce::File getUserManualsDir();

    // Where an installed copy is, system-wide first; File() when there is none.
    static juce::File findVst3 (const juce::String& bundleName);
    static juce::File findAU (const juce::String& bundleName);
    static juce::File findApp (const juce::String& exeName);   // "RONE Stutter.exe" -> the .app
   #endif

private:
    // Split "1.2.3" into {1, 2, 3}.
    static juce::Array<int> parseVersion (const juce::String& v);
};
