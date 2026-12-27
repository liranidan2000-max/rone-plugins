#pragma once

#include <JuceHeader.h>

// ============================================================================
// CenterHome - where the Center lives on Windows, and how it updates itself
// without a permission prompt (27.12.2026).
//
// Until now every Center update ran the whole installer, which writes to Program
// Files and so asks Windows for permission - a prompt nobody sees while the Center
// sits in the tray, so a Center nobody opened never updated.
//
// Now there are two places:
//
//   Program Files\RONE Plugins\RONE Plugins Center.exe     the MACHINE copy
//       what the installer put there. Every shortcut, the login entry, the
//       ronecenter:// link and every plugin already sold open THIS path. It never
//       moves and is never replaced without the installer.
//
//   %LOCALAPPDATA%\RONE Plugins Center\app\RONE Plugins Center.exe    the USER copy
//       a newer Center, one file, put there by the Center itself. No permission
//       needed: it is the user's own folder.
//
// The machine copy, when it starts, looks for a newer user copy and starts that
// instead (handOff). It is also the way back: a user copy that is missing, changed,
// not signed by us, or that failed to stay up three times is ignored, and the
// Center the installer put there opens as always.
//
// What may run from the user's folder: only a file whose SHA-256 is the catalog's
// AND that carries a valid signature by the same signer as the running Center. The
// signature is checked again before every start. A Center that is not signed (a
// build from a source tree) accepts an unsigned file; a released one never does.
//
// Everything that runs with administrator rights keeps running from Program Files,
// where only an administrator can change a file (elevatedExe).
//
// The path of the user copy is one fixed place, not a folder per version: Windows
// remembers "always show in the tray", taskbar pins and firewall answers by path.
// ============================================================================
#if JUCE_WINDOWS

 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <wintrust.h>
 #include <softpub.h>
 #include <wincrypt.h>
 #include <shobjidl.h>
 #pragma comment (lib, "wintrust.lib")
 #pragma comment (lib, "crypt32.lib")

namespace CenterHome
{
static constexpr const char* kExeName   = "RONE Plugins Center.exe";
static constexpr const char* kWaitFlag  = "--wait-for=";
static constexpr int         kMaxStarts = 3;        // a user copy that never stayed up this many times is left alone

inline juce::File exe()        { return juce::File::getSpecialLocation (juce::File::currentExecutableFile); }
inline juce::File programDir() { return juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory).getChildFile ("RONE Plugins"); }
inline juce::File localRoot()  { return juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("RONE Plugins Center"); }

// RONE_CENTER_TEST_HOME=<folder>: both places inside one folder ("machine" and
// "user"), for a test beside an installed Center. Never read by an installed one.
inline juce::File testHome()
{
    const auto dir = exe().getParentDirectory();
    if (dir == programDir() || dir == localRoot().getChildFile ("app"))
        return {};
    const auto path = juce::SystemStats::getEnvironmentVariable ("RONE_CENTER_TEST_HOME", {});
    return juce::File::isAbsolutePath (path) && juce::File (path).isDirectory() ? juce::File (path) : juce::File();
}

inline juce::File machineExe()
{
    const auto test = testHome();
    return (test != juce::File() ? test.getChildFile ("machine") : programDir()).getChildFile (kExeName);
}

inline juce::File userDir()
{
    const auto test = testHome();
    return (test != juce::File() ? test.getChildFile ("user") : localRoot()).getChildFile ("app");
}

inline juce::File userExe()    { return userDir().getChildFile (kExeName); }
inline juce::File stateFile()  { return userDir().getChildFile ("state.json"); }
inline bool isMachineCopy()    { return exe() == machineExe(); }
inline bool isUserCopy()       { return exe() == userExe(); }

/** Installed for real: either of the two places, never a test home or a source tree. */
inline bool isInstalledCopy()
{
    const auto dir = exe().getParentDirectory();
    return dir == programDir() || dir == localRoot().getChildFile ("app");
}

/** The path the login entry and the ronecenter:// link name: the one that never moves. */
inline juce::File launcher()
{
    return isUserCopy() && machineExe().existsAsFile() ? machineExe() : exe();
}

/** The program for work that needs administrator rights: always the copy in Program Files,
    never the one in the user's folder, where a file beside it could be loaded with those
    rights. So a user copy may be served by an older machine copy (2.1.79 at the least):
    what the elevated runs are told, on the command line and in the job file, must stay
    something 2.1.79 understands. If it ever cannot, that release goes out with the installer
    alone (no url_win_app in the catalog). */
inline juce::File elevatedExe()
{
    return isUserCopy() ? machineExe() : exe();
}

// ---- the user copy's own note: which version it is, and whether it ever stayed up ----
struct State
{
    juce::String version;       // the catalog's ("2.1.79.521")
    juce::int64  size = 0;
    int          starts = 0;        // starts since it last stayed up (or closed by itself)
    bool         healthy = false;   // it stayed up at least once

    bool isValid() const     { return version.isNotEmpty() && size > 0; }
    bool gaveUp() const      { return starts >= kMaxStarts; }

    static State load()
    {
        State s;
        const auto v = juce::JSON::parse (stateFile().loadFileAsString());
        s.version = v.getProperty ("version", "").toString();
        s.size    = (juce::int64) v.getProperty ("size", 0);
        s.starts  = (int) v.getProperty ("starts", 0);
        s.healthy = (bool) v.getProperty ("healthy", false);
        return s;
    }

    bool save() const
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("version", version);
        o->setProperty ("size", size);
        o->setProperty ("starts", starts);
        o->setProperty ("healthy", healthy);
        return stateFile().replaceWithText (juce::JSON::toString (juce::var (o), true));
    }
};

/** The full version of the running user copy, empty for any other copy. Read once, as the
    program starts (Main.cpp): later the note may already name the next Center. */
inline juce::String runningVersion()
{
    static const juce::String mine = isUserCopy() ? State::load().version : juce::String();
    return mine;
}

/** A Center is open: a second one only hands it its request and ends. */
inline bool isCenterOpen()
{
    if (const HANDLE h = OpenMutexW (SYNCHRONIZE, FALSE, testHome() != juce::File() ? L"RonePluginsCenterRunningTest" : L"RonePluginsCenterRunning"))
    {
        CloseHandle (h);
        return true;
    }
    return GetLastError() == ERROR_ACCESS_DENIED;
}

// "Run as administrator" on an account with UAC on: a file in the user's own folder is
// not started with those rights. Such a Center stays the machine copy and updates
// through the installer, which then asks for nothing anyway.
inline bool runsElevatedByChoice()
{
    HANDLE token = nullptr;
    if (! OpenProcessToken (GetCurrentProcess(), TOKEN_QUERY, &token))
        return false;
    TOKEN_ELEVATION_TYPE type = TokenElevationTypeDefault;
    DWORD got = 0;
    const bool ok = GetTokenInformation (token, TokenElevationType, &type, sizeof (type), &got) != 0;
    CloseHandle (token);
    return ok && type == TokenElevationTypeFull;
}

inline bool isReparsePoint (const juce::File& f)
{
    const auto attrs = GetFileAttributesW (f.getFullPathName().toWideCharPointer());
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
}

/** Who signed `file`, when Windows trusts the signature and the file is unchanged since;
    empty otherwise. No network: a Center that starts at login never waits for one. */
inline juce::String trustedSigner (const juce::File& file)
{
    const auto path = file.getFullPathName();

    WINTRUST_FILE_INFO fi {};
    fi.cbStruct = sizeof (fi);
    fi.pcwszFilePath = path.toWideCharPointer();

    WINTRUST_DATA wd {};
    wd.cbStruct = sizeof (wd);
    wd.dwUIChoice = WTD_UI_NONE;
    wd.fdwRevocationChecks = WTD_REVOKE_NONE;
    wd.dwUnionChoice = WTD_CHOICE_FILE;
    wd.pFile = &fi;
    wd.dwStateAction = WTD_STATEACTION_VERIFY;
    wd.dwProvFlags = WTD_CACHE_ONLY_URL_RETRIEVAL;

    GUID action = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    juce::String who;
    if (WinVerifyTrust ((HWND) INVALID_HANDLE_VALUE, &action, &wd) == ERROR_SUCCESS)
        if (auto* prov = WTHelperProvDataFromStateData (wd.hWVTStateData))
            if (auto* signer = WTHelperGetProvSignerFromChain (prov, 0, FALSE, 0))
                if (signer->csCertChain > 0 && signer->pasCertChain != nullptr)
                {
                    wchar_t name[512] {};
                    CertGetNameStringW (signer->pasCertChain[0].pCert, CERT_NAME_SIMPLE_DISPLAY_TYPE, 0, nullptr, name, 512);
                    who = juce::String (name).trim();
                }

    wd.dwStateAction = WTD_STATEACTION_CLOSE;
    WinVerifyTrust ((HWND) INVALID_HANDLE_VALUE, &action, &wd);
    return who;
}

/** `mine`: who signed the running Center; `theirs`: who signed the file; `installed`: is
    the running one an installed copy. An unsigned Center is a build from a source tree and
    takes an unsigned file; an installed one whose own signature does not hold is damaged or
    changed, and starts nothing from the user's folder. */
inline bool signerVerdict (const juce::String& mine, const juce::String& theirs, bool installed)
{
    return mine.isEmpty() ? ! installed : theirs == mine;
}

/** May `file` run in this Center's place? Signed by whoever signed this one. */
inline bool isOurs (const juce::File& file, juce::String* why = nullptr)
{
    const auto mine = trustedSigner (exe());
    const auto theirs = trustedSigner (file);
    if (signerVerdict (mine, theirs, isInstalledCopy()))
        return true;
    if (why != nullptr)
        *why = mine.isEmpty() ? juce::String ("this Center's own signature does not hold")
             : theirs.isEmpty() ? juce::String ("no valid signature") : "signed by somebody else: " + theirs;
    return false;
}

/** Starts the user copy with `args`. True when it is still up a moment later, or ended
    with 0 - which is what a second Center does after handing its request to the first. */
inline bool start (const juce::String& args, juce::String& why)
{
    const auto path = userExe().getFullPathName();
    const auto line = "\"" + path + "\"" + (args.trim().isEmpty() ? juce::String() : " " + args.trim());
    std::vector<wchar_t> cmd (line.toWideCharPointer(), line.toWideCharPointer() + line.length() + 1);

    STARTUPINFOW si {};
    si.cb = sizeof (si);
    PROCESS_INFORMATION pi {};
    if (! CreateProcessW (path.toWideCharPointer(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr,
                          userDir().getFullPathName().toWideCharPointer(), &si, &pi))
    {
        why = "could not start, Windows error " + juce::String ((int) GetLastError());
        return false;
    }

    AllowSetForegroundWindow (pi.dwProcessId);   // the click that started us was meant for it
    CloseHandle (pi.hThread);
    bool ok = true;
    if (WaitForSingleObject (pi.hProcess, 1500) == WAIT_OBJECT_0)
    {
        DWORD code = 0;
        GetExitCodeProcess (pi.hProcess, &code);
        ok = code == 0;
        if (! ok)
            why = "ended at once, code " + juce::String::toHexString ((int) code);
    }
    CloseHandle (pi.hProcess);
    return ok;
}

/** Machine copy, before anything else starts: is there a newer user copy? Then it runs
    instead and this process ends (true). `isNewer (a, b)`: b is newer than a. */
inline bool handOff (const juce::String& args, const juce::String& ownVersion,
                     const std::function<bool (const juce::String&, const juce::String&)>& isNewer)
{
    if (! isMachineCopy() || ! userExe().existsAsFile() || runsElevatedByChoice())
        return false;

    auto state = State::load();
    if (! state.isValid() || state.gaveUp() || ! isNewer (ownVersion, state.version)
        || userExe().getSize() != state.size || isReparsePoint (userDir()) || isReparsePoint (userExe())
        || ! isOurs (userExe()))
        return false;

    // Every start counts until the Center has been up for a while (markHealthy): one that
    // works in the tray and falls when its window opens is left alone too.
    if (! isCenterOpen())
    {
        ++state.starts;
        if (! state.save())
            return false;      // could not be counted: never a loop of failed starts
    }

    juce::String why;
    return start (args, why);
}

/** Puts a downloaded Center in the user's folder. Nothing of the running Center is
    touched: a running exe may be renamed, not overwritten. Any thread. */
inline bool place (const juce::File& download, const juce::String& sha256, const juce::String& version, juce::String& why)
{
    if (sha256.length() != 64)            { why = "the catalog has no hash for it"; return false; }

    const auto dir = userDir();
    if (! dir.createDirectory())          { why = "the folder could not be made"; return false; }
    if (isReparsePoint (dir) || isReparsePoint (dir.getParentDirectory()))
                                          { why = "the folder is a link to another place"; return false; }

    const auto tag = juce::Uuid().toString().substring (0, 8);
    const auto incoming = dir.getChildFile ("incoming-" + tag + ".exe");
    const auto previous = dir.getChildFile ("previous-" + tag + ".exe");

    // Checked where it will run from, not where it was downloaded: %TEMP% is open to all.
    if (! download.copyFileTo (incoming)) { why = "the copy failed (disk full?)"; incoming.deleteFile(); return false; }
    {
        juce::FileInputStream in (incoming);
        if (! in.openedOk() || ! juce::SHA256 (in).toHexString().equalsIgnoreCase (sha256))
            why = "the file is not the one the catalog names";
    }
    if (why.isEmpty())
        isOurs (incoming, &why);

    // The file says its own version: never an older Center under a newer name.
    if (why.isEmpty())
    {
        const auto base = juce::StringArray::fromTokens (incoming.getVersion(), ".", {});
        const auto want = juce::StringArray::fromTokens (version, ".", {});
        if (base.size() < 3 || want.size() < 3 || base[0] != want[0] || base[1] != want[1] || base[2] != want[2])
            why = "the file says version " + incoming.getVersion();
    }
    if (why.isNotEmpty())                 { incoming.deleteFile(); return false; }

    State fresh;
    fresh.version = version;
    fresh.size = incoming.getSize();
    fresh.starts = 1;                     // the start that follows (start())

    // No note = nothing to hand over to, so a stop anywhere here leaves the machine copy in charge.
    const auto oldNote = stateFile().loadFileAsString();
    stateFile().deleteFile();
    const bool had = userExe().existsAsFile();
    if (had && ! userExe().moveFileTo (previous))
    {
        why = "the old file could not be moved aside";
        incoming.deleteFile();
        if (oldNote.isNotEmpty()) stateFile().replaceWithText (oldNote);
        return false;
    }
    if (! incoming.moveFileTo (userExe()) || ! fresh.save())
    {
        why = "the new file could not be put in place";
        incoming.deleteFile();
        userExe().deleteFile();
        if (had) previous.moveFileTo (userExe());
        if (oldNote.isNotEmpty()) stateFile().replaceWithText (oldNote);
        return false;
    }
    return true;
}

/** The new one did not start: it is never offered again, and the machine copy stays in charge. */
inline void giveUpOnUserCopy()
{
    auto s = State::load();
    s.starts = kMaxStarts;
    s.healthy = false;
    s.save();
}

/** The Center has been up for a while, or was closed the normal way: this copy works. Only
    for the copy this process is - the next one may be in its place already. */
inline void markHealthy()
{
    if (! isUserCopy())
        return;
    auto s = State::load();
    if (s.isValid() && s.version == runningVersion() && ! s.gaveUp() && (! s.healthy || s.starts != 0))
    {
        s.healthy = true;
        s.starts = 0;
        s.save();
    }
    // Not a file of an update that is being put in place right now.
    const auto old = juce::Time::getCurrentTime() - juce::RelativeTime::minutes (30);
    for (const auto& f : userDir().findChildFiles (juce::File::findFiles, false, "previous-*.exe;incoming-*.exe"))
        if (f.getLastModificationTime() < old || f.getFileName().startsWith ("previous-"))
            f.deleteFile();
}

/** "--wait-for=<pid>": started by the Center this one replaces. That one still holds the
    single-instance lock; a second Center beside it would hand over its request and quit. */
inline void waitForPredecessor (const juce::String& args)
{
    const auto pid = (DWORD) args.fromFirstOccurrenceOf (kWaitFlag, false, false).getLargeIntValue();
    if (! args.contains (kWaitFlag) || pid == 0)
        return;
    if (const HANDLE h = OpenProcess (SYNCHRONIZE, FALSE, pid))
    {
        WaitForSingleObject (h, 120000);   // closing takes up to 25 s; the installer waits as long
        CloseHandle (h);
    }
}

/** What the user typed or clicked, without the program's own path. */
inline juce::String commandLineArgs()
{
    const juce::String all (GetCommandLineW());
    return all.startsWithChar ('"') ? all.substring (1).fromFirstOccurrenceOf ("\"", false, false).trim()
                                    : all.fromFirstOccurrenceOf (" ", false, false).trim();
}

/** One name for both copies on the taskbar, the same as the installer's shortcuts carry:
    a pinned icon then belongs to whichever copy runs. */
inline void nameForTaskbar()
{
    SetCurrentProcessExplicitAppUserModelID (L"RONE.PluginsCenter");
}
} // namespace CenterHome

#endif
