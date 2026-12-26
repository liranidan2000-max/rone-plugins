#include "VersionChecker.h"
#include <map>

#if JUCE_WINDOWS
 #include <windows.h>
#endif

// ============================================================================
// Version persistence helpers
// ============================================================================

#if JUCE_MAC || JUCE_LINUX
// On macOS/Linux we store installed versions in a shared XML file
// at ~/Library/Application Support/RonePlugins/versions.xml
static juce::File getVersionsXmlFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("RonePlugins")
               .getChildFile ("versions.xml");
}
#endif

// ============================================================================
// Registry / XML helpers — read & write installed version per plugin
// ============================================================================

#if JUCE_WINDOWS
// The installers are Inno Setup, and Inno records what it actually finished
// installing under the machine's Uninstall key (DisplayVersion). That entry
// is written only when an install completes and removed only by the
// uninstaller, so it is the truth about what is on disk - unlike our own
// HKCU stamp, which a silent install that ROLLED BACK (a plugin file open in
// the DAW, exit code 5) leaves at whatever it said before. On 2026-09-14
// every stamp on Liran's machine was one to three releases behind the
// uninstall entries, and the Center offered the same Analyzer update forever.
static const std::map<juce::String, juce::String>& innoAppIds()
{
    static const std::map<juce::String, juce::String> ids {
        { "ReverseReverb",  "{B2C3D4E5-F6A7-8901-BCDE-F12345678901}" },
        { "RoneStutter",    "{D4E5F6A7-B8C9-0123-DEFA-234567890123}" },
        { "RoneStucker",    "{DEDF18E3-6C8E-4090-B461-655FE6048BA6}" },
        { "RoneThrow",      "{547A9CAA-B46F-414C-BFEE-7699EB212906}" },
        { "RoneClipper",    "{E02BE7CD-F957-43CC-81A5-950AC7AE62B0}" },   // installer/RoneClipper.iss
        { "RoneRise",       "{E4F73C6B-63EB-4D37-9E02-0C6E91F7E9CE}" },   // installer/RoneRise.iss
        { "RoneIron",       "{DAFDABED-2E84-4166-86BB-EC4810E01F1F}" },   // installer/RoneIron.iss
        { "RoneDelay",      "{04213AF9-9AD6-4447-B6AE-7F544C41994C}" },   // installer/RoneDelay.iss (same AppId as the dev builds)
        { "RoneGrain",      "{6025BEC5-E441-415F-9CA3-825DBEC49685}" },   // installer/RoneGrain.iss = RONE DMT (same AppId as the dev builds)
        { "RoneGater",      "{6720533E-A799-4898-9EFA-0AAFEEDFDD7E}" },   // installer/RoneGater.iss
        { "RoneHook",       "{B812F406-735A-4DA6-8E7B-69E0051B8AA9}" },   // installer/RoneHook.iss (same AppId as the dev builds)
        { "RoneReverb",     "{F27564D5-966F-4768-8637-2271CBC94272}" },   // installer/RoneReverb.iss (same AppId as the dev builds)
        { "RoneListen",     "{32349622-2EEB-4C4C-836C-4134BF9E8AD2}" },   // installer/RoneListen.iss (same AppId as the dev builds)
        { "RoneFuzz",       "{1A0ED777-C375-4E41-B0C2-CADC7E0015FC}" },   // installer/RoneFuzz.iss (same AppId as the dev builds)
        { "RoneFilter",     "{6ED572A2-2123-4A69-BD14-4C1A3FDA5077}" },   // installer/RoneFilter.iss = RONE Eclipse (same AppId as the dev builds)
        { "RoneWide",       "{31E0DD79-9B60-41DF-B539-7E67212A0E49}" },   // installer/RoneWide.iss (same AppId as the dev builds)
        { "RonePanorama",   "{C296891D-7457-4CE7-9390-1F3E6F86A41E}" },   // installer/RonePanorama.iss (same AppId as the dev builds)
        { "RoneTimer",      "{F906CA3B-315F-4112-931F-70E8A29907A7}" },   // installer/RoneTimer.iss (same AppId as the dev builds, first called RONE Hours)
        { "RoneMax",        "{338F9604-9892-4A00-AF3C-8530C2742EDF}" },   // installer/RoneMax.iss (same AppId as the dev builds)
        { "RoneTonic",      "{8853835A-CB85-4DC8-8F56-5CE501B1C8BB}" },   // installer/RoneTonic.iss (same AppId as the dev builds)
        // 2.1.26: the four products released after the manifest's inno_app_id took
        // over (Center 2.0) were never added here. The elevated UNINSTALL copy has
        // no manifest, so for them it found no uninstaller, deleted the files and
        // left the Uninstall entry (support issue #10, 4 machines). The AppId now
        // also travels on the command line (PluginUninstaller.h --app-id); this
        // table stays the fallback for an offline Center with an old manifest.
        { "RoneSidechain",  "{1697BE9A-F028-4267-87B6-0DB1CA940FF4}" },   // installer/RoneSidechain.iss
        { "Rone1176",       "{3C6B2F8A-9D41-4E7B-A0C5-7E1176C0DE01}" },   // installer/Rone1176.iss
        { "Rone2A",         "{E71FD2E1-4A7E-44C2-9B69-E701A3CE2F8E}" },   // installer/Rone2A.iss
        { "RoneVstManager", "{6B1F3E2A-9C47-4E58-B0D2-7A41C8E5F913}" },   // RoneVstManager/installer/RoneVstManager.iss
        { "RoneFlanger",    "{E5F6A7B8-C9D0-1234-EFAB-345678901234}" },
        { "RoneAfterspace", "{A1B2C3D4-E5F6-7890-ABCD-AFTERSPACE01}" },
        { "RONEAnalyzer",   "{E7F8A9B0-C1D2-3456-EF01-6789ABCDEF01}" },
        { "RoneStemsFixer", "{C3D4E5F6-A7B8-9012-CDEF-123456789012}" },
        { "RoneSyncVerb",   "{A1B2C3D4-E5F6-7890-ABCD-SYNCVERB0001}" },
        { "__center__",     "{A1B2C3D4-E5F6-7890-ABCD-EF1234567890}" },
    };
    return ids;
}

static juce::String readRegString (HKEY root, const juce::String& subKey, const wchar_t* valueName, REGSAM extra = 0)
{
    HKEY hKey = nullptr;
    if (RegOpenKeyExW (root, subKey.toWideCharPointer(), 0, KEY_READ | extra, &hKey) != ERROR_SUCCESS)
        return {};

    juce::String result;
    DWORD type = REG_SZ, bufSize = 0;

    // Query required buffer size first to avoid overflow
    if (RegQueryValueExW (hKey, valueName, nullptr, &type, nullptr, &bufSize) == ERROR_SUCCESS && bufSize > 0)
    {
        std::vector<wchar_t> buf (bufSize / sizeof (wchar_t) + 1, 0);
        if (RegQueryValueExW (hKey, valueName, nullptr, &type,
                              reinterpret_cast<LPBYTE> (buf.data()), &bufSize) == ERROR_SUCCESS)
            result = juce::String (buf.data());
    }

    RegCloseKey (hKey);
    return result;
}

// AppIds the manifest carries (inno_app_id). A plugin released after this
// Center build is found through these, without a Center release of its own.
static juce::CriticalSection& manifestIdsLock() { static juce::CriticalSection l; return l; }
static std::map<juce::String, juce::String>& manifestIds() { static std::map<juce::String, juce::String> m; return m; }

static juce::String appIdFor (const juce::String& registryKey)
{
    {
        const juce::ScopedLock sl (manifestIdsLock());
        const auto it = manifestIds().find (registryKey);
        if (it != manifestIds().end())
            return it->second;
    }
    const auto& ids = innoAppIds();
    const auto it = ids.find (registryKey);
    return it == ids.end() ? juce::String() : it->second;
}

static juce::String innoUninstallValue (const juce::String& registryKey, const wchar_t* valueName)
{
    const auto appId = appIdFor (registryKey);
    if (appId.isEmpty())
        return {};

    // The installers run in 64-bit mode, so the entry lives in the native
    // view; ask for it explicitly in case the Center is ever built 32-bit.
    return readRegString (HKEY_LOCAL_MACHINE,
                          "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\" + appId + "_is1",
                          valueName, KEY_WOW64_64KEY);
}

static juce::String innoInstalledVersion (const juce::String& registryKey)
{
    return innoUninstallValue (registryKey, L"DisplayVersion");
}
#endif

juce::String VersionChecker::getUninstallCommand (const juce::String& registryKey)
{
#if JUCE_WINDOWS
    return innoUninstallValue (registryKey, L"UninstallString");
#else
    juce::ignoreUnused (registryKey);
    return {};
#endif
}

void VersionChecker::clearInstalledVersion (const juce::String& registryKey)
{
    if (registryKey.isEmpty())
        return;

#if JUCE_WINDOWS
    // The installer's own [Registry] entry (uninsdeletekey) is this same key.
    const auto path = juce::String (RONE_REGISTRY_PATH) + "\\" + registryKey;
    RegDeleteKeyValueW (HKEY_CURRENT_USER, path.toWideCharPointer(), L"InstalledVersion");
    RegDeleteKeyValueW (HKEY_CURRENT_USER, path.toWideCharPointer(), L"InstalledSha256");
#else
    auto file = getVersionsXmlFile();
    if (! file.existsAsFile())
        return;

    auto xml = juce::parseXML (file);
    if (xml == nullptr)
        return;

    for (auto* child : xml->getChildIterator())
        if (child->getStringAttribute ("id") == registryKey)
        {
            xml->removeChildElement (child, true);
            xml->writeTo (file, {});
            return;
        }
#endif
}

// "<sha256>@<installed version right after that install>" - see setInstalledSha.
static juce::String readInstalledSha (const juce::String& registryKey)
{
    if (registryKey.isEmpty())
        return {};
#if JUCE_WINDOWS
    return readRegString (HKEY_CURRENT_USER, juce::String (RONE_REGISTRY_PATH) + "\\" + registryKey, L"InstalledSha256");
#else
    auto file = getVersionsXmlFile();
    if (! file.existsAsFile())
        return {};
    auto xml = juce::parseXML (file);
    if (xml == nullptr)
        return {};
    for (auto* child : xml->getChildIterator())
        if (child->getStringAttribute ("id") == registryKey)
            return child->getStringAttribute ("sha");
    return {};
#endif
}

void VersionChecker::setInstalledSha (const juce::String& registryKey, const juce::String& sha256)
{
    if (registryKey.isEmpty())
        return;

    const auto sha = sha256.trim().toLowerCase();
    const auto value = sha.length() == 64 && sha.containsOnly ("0123456789abcdef")
                           ? sha + "@" + getInstalledVersion (registryKey)
                           : juce::String();
#if JUCE_WINDOWS
    const auto path = juce::String (RONE_REGISTRY_PATH) + "\\" + registryKey;
    if (value.isEmpty())
    {
        RegDeleteKeyValueW (HKEY_CURRENT_USER, path.toWideCharPointer(), L"InstalledSha256");
        return;
    }
    HKEY hKey = nullptr;
    if (RegCreateKeyExW (HKEY_CURRENT_USER, path.toWideCharPointer(), 0, nullptr, REG_OPTION_NON_VOLATILE,
                         KEY_WRITE, nullptr, &hKey, nullptr) == ERROR_SUCCESS)
    {
        RegSetValueExW (hKey, L"InstalledSha256", 0, REG_SZ, reinterpret_cast<const BYTE*> (value.toWideCharPointer()),
                        (DWORD) ((value.length() + 1) * sizeof (wchar_t)));
        RegCloseKey (hKey);
    }
#else
    auto file = getVersionsXmlFile();
    std::unique_ptr<juce::XmlElement> xml;
    if (file.existsAsFile())
        xml = juce::parseXML (file);
    if (xml == nullptr)
        return;   // setInstalledVersion writes the file first; nothing to attach the hash to
    for (auto* child : xml->getChildIterator())
        if (child->getStringAttribute ("id") == registryKey)
        {
            if (value.isEmpty()) child->removeAttribute ("sha");
            else                 child->setAttribute ("sha", value);
            xml->writeTo (file, {});
            return;
        }
#endif
}

// The manifest offers exactly the installer this Center last installed, and the
// version that install left on disk is still the one there (audit R050).
static bool isSameInstallerAsInstalled (const PluginInfo& info)
{
   #if JUCE_MAC
    const auto want = info.sha256Mac.trim();
   #else
    const auto want = info.sha256.trim();
   #endif
    if (want.length() != 64 || info.installedVersion.isEmpty() || info.installedVersion == "?")
        return false;

    const auto stamp = readInstalledSha (info.registryKey);
    return stamp.upToFirstOccurrenceOf ("@", false, false).equalsIgnoreCase (want)
        && stamp.fromFirstOccurrenceOf ("@", false, false) == info.installedVersion;
}

void VersionChecker::registerInnoAppId (const juce::String& registryKey, const juce::String& appId)
{
   #if JUCE_WINDOWS
    const auto id = appId.trim();
    // "{GUID}" only: the value ends up inside a registry path.
    if (registryKey.isEmpty() || ! id.startsWithChar ('{') || ! id.endsWithChar ('}')
        || ! id.containsOnly ("{}-0123456789ABCDEFabcdefGHIJKLMNOPQRSTUVWXYZghijklmnopqrstuvwxyz"))
        return;
    const juce::ScopedLock sl (manifestIdsLock());
    manifestIds()[registryKey] = id;
   #else
    juce::ignoreUnused (registryKey, appId);
   #endif
}

juce::String VersionChecker::readBundleVersion (const juce::File& bundle)
{
   #if JUCE_MAC
    const auto plist = bundle.getChildFile ("Contents").getChildFile ("Info.plist");
    if (! plist.existsAsFile())
        return {};

    // Info.plist is XML in every bundle JUCE builds: <key>CFBundleShortVersionString</key><string>1.1.10</string>
    if (auto xml = juce::parseXML (plist))
        if (auto* dict = xml->getChildByName ("dict"))
            for (auto* e = dict->getFirstChildElement(); e != nullptr; e = e->getNextElement())
                if (e->hasTagName ("key") && e->getAllSubText() == "CFBundleShortVersionString")
                    if (auto* value = e->getNextElement())
                        return value->getAllSubText().trim();
   #else
    juce::ignoreUnused (bundle);
   #endif
    return {};
}

#if JUCE_MAC
// "1.1.10.249" -> "1.1.10": the bundles carry the CMake version, the manifest adds the build number.
static juce::String baseVersion (const juce::String& v)
{
    auto parts = juce::StringArray::fromTokens (v, ".", {});
    while (parts.size() > 3) parts.remove (parts.size() - 1);
    return parts.joinIntoString (".");
}
#endif

void VersionChecker::refreshInstallState (PluginInfo& info)
{
    info.installedVersion = getInstalledVersion (info.registryKey);
    info.status = determineStatus (info.installedVersion, info.remoteVersion);

   #if JUCE_WINDOWS
    // Audit R323: the HKCU stamp outlives an uninstall run by ANOTHER Windows
    // account (Inno's uninsdeletekey clears only the uninstalling user's hive), and
    // the card said Installed / Open for a plugin that is gone. Only when the
    // installer's own record AND every file are gone - a copy on disk stays Installed.
    if (info.status != PluginStatus::NotInstalled
        && (info.standaloneExe.isNotEmpty() || info.vst3Bundle.isNotEmpty())
        && innoInstalledVersion (info.registryKey).isEmpty()
        && ! isStandaloneInstalled (info.standaloneExe) && ! isVst3Installed (info.vst3Bundle))
    {
        clearInstalledVersion (info.registryKey);
        info.installedVersion = {};
        info.status = PluginStatus::NotInstalled;
    }
   #endif

    if (info.status == PluginStatus::UpdateAvailable && isSameInstallerAsInstalled (info))
        info.status = PluginStatus::UpToDate;

   #if JUCE_MAC
    // A Center before 2.1.11 read only 'version', so in the hour between the Windows
    // and the Mac release it could install the previous .pkg under the new number
    // and then call it current. This Center last installed other bytes for this
    // very version than the manifest offers now: the real build is still to come.
    if (info.status == PluginStatus::UpToDate && info.sha256Mac.trim().length() == 64)
    {
        const auto stamp = readInstalledSha (info.registryKey);
        if (stamp.fromFirstOccurrenceOf ("@", false, false) == info.installedVersion
            && stamp.upToFirstOccurrenceOf ("@", false, false).length() == 64
            && ! stamp.upToFirstOccurrenceOf ("@", false, false).equalsIgnoreCase (info.sha256Mac.trim()))
            info.status = PluginStatus::UpdateAvailable;
    }
   #endif

    // Fallback: if registry says not installed but the files exist on disk,
    // treat as installed (handles manual installs / first run after existing install)
    if (info.status == PluginStatus::NotInstalled)
    {
        bool found = isStandaloneInstalled (info.standaloneExe)
                  || isVst3Installed (info.vst3Bundle)
                  || isAUInstalled (info.auBundle);
        if (found)
        {
            info.installedVersion = "?";
            info.status = PluginStatus::UpdateAvailable;  // can't compare -> prompt update

           #if JUCE_MAC
            // A .pkg from the website never told the Center its version, and "?"
            // offered the same update forever. The bundle itself knows.
            // System-wide or in the user's folders (Center 2.1), wherever it is.
            juce::String bundleVersion;
            for (const auto& bundle : { findVst3 (info.vst3Bundle), findAU (info.auBundle), findApp (info.standaloneExe) })
                if (bundleVersion.isEmpty() && bundle != juce::File())
                    bundleVersion = readBundleVersion (bundle);

            if (bundleVersion.isNotEmpty())
            {
                const bool current = baseVersion (bundleVersion) == baseVersion (info.remoteVersion);
                info.installedVersion = current ? info.remoteVersion : bundleVersion;
                info.status = current ? PluginStatus::UpToDate : PluginStatus::UpdateAvailable;
                if (current)
                    setInstalledVersion (info.registryKey, info.remoteVersion);
            }
           #endif
        }
    }
}

juce::String VersionChecker::getInstalledVersion (const juce::String& registryKey)
{
#if JUCE_WINDOWS
    const auto stamped = readRegString (HKEY_CURRENT_USER,
                                        juce::String (RONE_REGISTRY_PATH) + "\\" + registryKey,
                                        L"InstalledVersion");

    const auto actual = innoInstalledVersion (registryKey);

    if (actual.isNotEmpty())
    {
        if (actual != stamped)
            setInstalledVersion (registryKey, actual);   // heal the stamp in passing
        return actual;
    }

    return stamped;

#else
    // macOS / Linux: read from shared XML file
    auto file = getVersionsXmlFile();
    if (! file.existsAsFile())
        return {};

    auto xml = juce::parseXML (file);
    if (xml == nullptr)
        return {};

    for (auto* child : xml->getChildIterator())
    {
        if (child->getStringAttribute ("id") == registryKey)
            return child->getStringAttribute ("version");
    }

    return {};
#endif
}

void VersionChecker::setInstalledVersion (const juce::String& registryKey,
                                           const juce::String& version)
{
#if JUCE_WINDOWS
    juce::String path = RONE_REGISTRY_PATH;
    path += "\\" + registryKey;

    HKEY hKey = nullptr;
    DWORD disposition = 0;
    auto pathWide = path.toWideCharPointer();

    if (RegCreateKeyExW (HKEY_CURRENT_USER, pathWide, 0, nullptr,
                         REG_OPTION_NON_VOLATILE, KEY_WRITE, nullptr,
                         &hKey, &disposition) == ERROR_SUCCESS)
    {
        auto versionWide = version.toWideCharPointer();
        RegSetValueExW (hKey, L"InstalledVersion", 0, REG_SZ,
                        reinterpret_cast<const BYTE*> (versionWide),
                        (DWORD) ((version.length() + 1) * sizeof (wchar_t)));
        RegCloseKey (hKey);
    }
#else
    // macOS / Linux: write to shared XML file
    auto file = getVersionsXmlFile();
    file.getParentDirectory().createDirectory();

    std::unique_ptr<juce::XmlElement> xml;
    if (file.existsAsFile())
        xml = juce::parseXML (file);
    if (xml == nullptr)
        xml = std::make_unique<juce::XmlElement> ("RoneVersions");

    // Find or create the plugin entry
    bool found = false;
    for (auto* child : xml->getChildIterator())
    {
        if (child->getStringAttribute ("id") == registryKey)
        {
            child->setAttribute ("version", version);
            found = true;
            break;
        }
    }

    if (! found)
    {
        auto* entry = xml->createNewChildElement ("Plugin");
        entry->setAttribute ("id", registryKey);
        entry->setAttribute ("version", version);
    }

    xml->writeTo (file, {});
#endif
}

// ============================================================================
// Version comparison
// ============================================================================

juce::Array<int> VersionChecker::parseVersion (const juce::String& v)
{
    juce::Array<int> parts;
    auto tokens = juce::StringArray::fromTokens (v, ".", {});

    for (auto& t : tokens)
        parts.add (t.getIntValue());

    // Ensure at least 3 components
    while (parts.size() < 3)
        parts.add (0);

    return parts;
}

bool VersionChecker::isNewerVersion (const juce::String& installed,
                                      const juce::String& remote)
{
    if (installed.isEmpty())
        return true; // not installed → remote is "newer"

    auto a = parseVersion (installed);
    auto b = parseVersion (remote);

    int maxLen = juce::jmax (a.size(), b.size());

    for (int i = 0; i < maxLen; ++i)
    {
        int ai = i < a.size() ? a[i] : 0;
        int bi = i < b.size() ? b[i] : 0;

        if (bi > ai) return true;
        if (bi < ai) return false;
    }
    return false;
}

PluginStatus VersionChecker::determineStatus (const juce::String& installed,
                                               const juce::String& remote)
{
    if (installed.isEmpty())
        return PluginStatus::NotInstalled;

    // The catalog is the truth: anything that is not exactly the published
    // version gets offered the published version. The old "only if remote is
    // strictly newer" rule met registry stamps written in a three-part scheme
    // ("1.0.92") against the four-part manifest ("1.0.0.98"); compared
    // component-wise the *installed* side looked newer, and every machine in
    // that state was told it was up to date, forever. Converging on the
    // manifest self-heals those machines on their next sync.
    auto a = parseVersion (installed);
    auto b = parseVersion (remote);

    const int maxLen = juce::jmax (a.size(), b.size());

    for (int i = 0; i < maxLen; ++i)
    {
        const int ai = i < a.size() ? a[i] : 0;
        const int bi = i < b.size() ? b[i] : 0;

        if (ai != bi)
            return PluginStatus::UpdateAvailable;
    }

    return PluginStatus::UpToDate;
}

// ============================================================================
// Filesystem checks — scan well-known install paths
// ============================================================================

juce::File VersionChecker::getStandaloneInstallDir()
{
#if JUCE_WINDOWS
    auto progFiles = juce::File::getSpecialLocation (
        juce::File::globalApplicationsDirectory);
    return progFiles.getChildFile (RONE_INSTALL_DIR);
#else
    return juce::File::getSpecialLocation (
        juce::File::userApplicationDataDirectory).getChildFile ("RONE Plugins");
#endif
}

juce::File VersionChecker::getAaxInstallDir()
{
#if JUCE_WINDOWS
    return juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory)
        .getChildFile ("Common Files").getChildFile ("Avid").getChildFile ("Audio")
        .getChildFile ("Plug-Ins").getChildFile (RONE_VST3_SUBDIR);
#elif JUCE_MAC
    // Where the .pkg puts the AAX and the only folder Pro Tools on a Mac scans.
    return juce::File ("/Library/Application Support/Avid/Audio/Plug-Ins");
#else
    return {};
#endif
}

juce::File VersionChecker::getVst3InstallDir()
{
#if JUCE_WINDOWS
    // C:\Program Files\Common Files\VST3\RONE, where every installer puts it
    // ({commoncf}\VST3\RONE). The old code took the parent of Program Files (x86),
    // which is C:\, so the VST3 check and "Open Folder" never matched.
    auto common = juce::File::getSpecialLocation (
        juce::File::globalApplicationsDirectory)
        .getChildFile ("Common Files")
        .getChildFile ("VST3")
        .getChildFile (RONE_VST3_SUBDIR);
    return common;
#elif JUCE_MAC
    return juce::File ("/Library/Audio/Plug-Ins/VST3");
#else
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory)
               .getChildFile (".vst3/RONE");
#endif
}

juce::File VersionChecker::getAUInstallDir()
{
#if JUCE_MAC
    return juce::File ("/Library/Audio/Plug-Ins/Components");
#else
    return juce::File(); // AU is macOS-only
#endif
}

#if JUCE_MAC
juce::File VersionChecker::getUserVst3Dir()
{
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/Audio/Plug-Ins/VST3");
}

juce::File VersionChecker::getUserAUDir()
{
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/Audio/Plug-Ins/Components");
}

juce::File VersionChecker::getUserAppsDir()
{
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Applications");
}

juce::File VersionChecker::getUserManualsDir()
{
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory)
               .getChildFile ("Library/Application Support/RONE Plugins/Manuals");
}

juce::File VersionChecker::findVst3 (const juce::String& bundleName)
{
    if (bundleName.isEmpty()) return {};
    for (const auto& dir : { getVst3InstallDir(), getUserVst3Dir() })
        if (dir.getChildFile (bundleName).exists())
            return dir.getChildFile (bundleName);
    return {};
}

juce::File VersionChecker::findAU (const juce::String& bundleName)
{
    if (bundleName.isEmpty()) return {};
    for (const auto& dir : { getAUInstallDir(), getUserAUDir() })
        if (dir.getChildFile (bundleName).exists())
            return dir.getChildFile (bundleName);
    return {};
}

juce::File VersionChecker::findApp (const juce::String& exeName)
{
    if (exeName.isEmpty()) return {};
    const auto appName = exeName.replace (".exe", "") + ".app";
    // /Applications (the .pkg), /Applications/RONE Plugins (older installers),
    // ~/Applications (Center 2.1), ~/Library/RONE Plugins (older still)
    for (const auto& dir : { juce::File ("/Applications"), juce::File ("/Applications/RONE Plugins"),
                             getUserAppsDir(), getStandaloneInstallDir() })
        if (dir.getChildFile (appName).exists())
            return dir.getChildFile (appName);
    return {};
}
#endif

juce::StringArray VersionChecker::analyzerBundleNames()
{
    // installer/RONEAnalyzer.iss and scripts/ci/format_contract.py name the same two.
    return { "RONE Analyzer Bridge", "RONE Analyzer Channel" };
}

bool VersionChecker::isStandaloneInstalled (const juce::String& exeName)
{
    if (exeName.isEmpty()) return false;

#if JUCE_MAC
    return findApp (exeName) != juce::File();
#else
    return getStandaloneInstallDir().getChildFile (exeName).existsAsFile();
#endif
}

bool VersionChecker::isVst3Installed (const juce::String& bundleName)
{
    if (bundleName.isEmpty()) return false;
#if JUCE_MAC
    return findVst3 (bundleName) != juce::File();
#else
    auto vst3 = getVst3InstallDir().getChildFile (bundleName);
    return vst3.exists(); // could be file or directory (bundle)
#endif
}

bool VersionChecker::isAUInstalled (const juce::String& bundleName)
{
    if (bundleName.isEmpty()) return false;

#if JUCE_MAC
    return findAU (bundleName) != juce::File();
#else
    juce::ignoreUnused (bundleName);
    return false;
#endif
}
