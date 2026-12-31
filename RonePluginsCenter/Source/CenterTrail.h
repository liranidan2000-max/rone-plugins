#pragma once

#include <juce_core/juce_core.h>
#include "../../Shared/RoneCrashReporter.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>

// ============================================================================
// CenterTrail: the last things the Center did before it crashed.
//
// Support #102: the Center dies inside the system's own message loop, where the
// stack no longer shows what we were doing. This keeps the last 24 steps, as
// words from the closed list below and the second each one happened. Never a
// name, a path, an address, a text or anything typed: a word that is not on the
// list is written down as "other".
//
// The steps are in memory, and after each one in a file of a kilobyte per run, so
// nothing has to be written at the moment of a crash. The next start finds the crash
// the system recorded (OsCrashScanner) and adds the steps of that run. A disk that
// is full or refuses costs the file, never the Center.
// ============================================================================

namespace CenterTrail
{

inline constexpr const char* words[] =
{
    "other", "start", "page-on", "page-off", "page-ready", "window-front", "window-back", "link", "quit", "closing", "closed",
    "manifest", "manifest-error", "licence", "account", "download-start", "download-done",
    // what the page asks for (MainComponent::makeWebOptions)
    "getPlugins", "installPlugin", "openPlugin", "openManual", "openFolder", "openInstallFolder", "refreshPlugins", "activateLicense",
    "deactivateLicense", "getLicenseStatus", "accountSignIn", "accountSignOut", "accountGoogleSignIn", "accountGoogleCancel",
    "getAccountStatus", "getAppVersion", "getAutoStart", "setAutoStart", "applyCenterUpdate", "getAnnouncements", "getUpsell",
    "getOptin", "setOptin", "getFriend", "sendSupport", "scanOldVersions", "deleteOldVersions", "scanUserFolderMove",
    "moveToUserFolders", "uninstallPlugin", "closeHosts", "cancelInstall", "getDaws", "getCenterSettings", "setCenterSetting",
    "openExternalUrl", "playSound", "reportUiError", "pluginHolders",
    // what it tells the page (emitStatusMessage)
    "already_current", "back_online", "center_update_by_hand", "center_update_declined", "center_update_downloading",
    "center_update_from_dmg", "center_update_held", "center_update_manual", "center_update_permission", "center_update_quit_held",
    "center_update_restarting", "center_update_unfinished", "center_update_waiting", "center_updated", "checking_newer",
    "download_failed", "download_retry_later", "installer_open_failed", "license_required", "mac_installer_opening",
    "newer_build_downloading", "newer_build_pending", "offline", "offline_cached", "sign_in_required", "updating",
    "verify_retry_failed", "waiting_host", "waiting_own", "declined", "disk_full", "failed", "hash", "in_use_host", "in_use_own",
    "in_use_own_hidden", "install_aborted", "install_locked", "installed", "installer_init_failed", "restart_needed"
};

// The only texts of an exception that are ever sent. The rest can hold a file name.
inline constexpr const char* thrownTexts[] =
{
    "mutex lock failed: Invalid argument", "mutex lock failed: Operation not permitted", "mutex unlock failed: Invalid argument",
    "recursive_mutex lock failed: Invalid argument", "condition_variable wait failed: Invalid argument",
    "thread::join failed: Invalid argument", "thread::join failed: No such process", "thread::join failed: Resource deadlock avoided",
    "thread constructor failed: Resource temporarily unavailable", "bad allocation", "std::bad_alloc", "bad_function_call",
    "bad_weak_ptr", "vector", "basic_string", "map::at:  key not found", "invalid map<K, T> key"
};

/** "uncaught exception std::system_error: mutex lock failed: Invalid argument", with nothing in it that is not known in advance
    but the name of the type, which is a name in a program and not a person's. */
inline juce::String describeThrown (const juce::String& type, const juce::String& what)
{
    auto name = type.trim().replace ("std::__1::", "std::");
    if (name.length() < 3 || name.length() > 60
        || ! name.containsOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_:"))
        name = "another type";

    for (const auto* text : thrownTexts)
        if (what.trim().equalsIgnoreCase (text))      // the two systems differ in one capital letter
            return "uncaught exception " + name + ": " + text;
    return "uncaught exception " + name + ": (its text is not sent)";
}

namespace detail
{
    constexpr int numSteps = 24, wordSize = 28, numPlaces = 6;
    constexpr char mark[8] = { 'R', 'O', 'N', 'E', 'T', 'R', 'L', '1' };

    struct Step { juce::uint32 second, times; char word[wordSize]; };

    struct Record
    {
        char magic[8];
        juce::int64 startedMs;
        juce::uint32 count;
        Step steps[numSteps];
        char thrown[128];
        juce::uint32 thrownAt[numPlaces];     // offsets in the Center's own program, the nearest first; 0 = none
    };

    inline Record& record()               { static Record r {}; return r; }
    inline juce::CriticalSection& writing()     { static auto* l = new juce::CriticalSection(); return *l; }    // never gone: a thread may still
    inline juce::FileOutputStream*& file()      { static juce::FileOutputStream* f = nullptr; return f; }       // add a step while the app ends
    inline double& began()                { static double ms = 0; return ms; }      // the computer's own counter: a changed clock moves no step
    inline juce::File folder()            { return RoneCrashReporter::getReportsRoot().getChildFile ("trail"); }
    inline juce::String filePrefix (juce::int64 pid) { return juce::String (pid) + "-"; }

    // Under the lock. Straight to the system, which keeps it when the process dies; no flush to the disk.
    inline void keep()
    {
        if (auto* f = file(); f != nullptr && ! (f->setPosition (0) && f->write (&record(), sizeof (Record))))
            file() = nullptr;
    }

    inline juce::String said (const Record& r)
    {
        juce::StringArray out;
        const auto shown = juce::jmin (r.count, (juce::uint32) numSteps);
        for (auto i = r.count - shown; i < r.count; ++i)
        {
            const auto& s = r.steps[i % (juce::uint32) numSteps];
            const juce::String word (juce::CharPointer_UTF8 (s.word), (size_t) wordSize - 1);
            for (const auto* w : words)          // again on the way out: the file sat on a disk
                if (word == w)
                {
                    out.add (juce::String (s.second) + " " + w + (s.times > 1 ? "*" + juce::String (s.times) : juce::String()));
                    break;
                }
        }

        juce::String text;
        if (r.thrown[0] != 0)
        {
            const juce::String line (juce::CharPointer_UTF8 (r.thrown), sizeof (r.thrown) - 1);
            const auto rest = line.fromFirstOccurrenceOf ("uncaught exception ", false, false);
            text << describeThrown (rest.upToFirstOccurrenceOf (": ", false, false), rest.fromFirstOccurrenceOf (": ", false, false)) << "\n";
            if (r.thrownAt[0] != 0)
                text << "thrown at:\n";
            for (const auto at : r.thrownAt)
                if (at != 0)
                    text << "  RONE Plugins Center+0x" << juce::String::toHexString ((juce::int64) at) << "\n";
        }
        if (! out.isEmpty())
            text << "last actions (second, action): " << out.joinIntoString (", ");
        return text.trimEnd();
    }
}

/** One step. Any thread. The same word again and again is one step with a count. */
inline void add (juce::StringRef word)
{
    const char* known = words[0];
    for (const auto* w : words)
        if (word == juce::StringRef (w)) { known = w; break; }

    const juce::ScopedLock sl (detail::writing());
    auto& r = detail::record();
    const auto second = r.startedMs == 0 ? 0u : (juce::uint32) juce::jmax (0.0, (juce::Time::getMillisecondCounterHiRes() - detail::began()) / 1000.0);

    if (auto& last = r.steps[(r.count - 1) % (juce::uint32) detail::numSteps]; r.count > 0 && std::strcmp (last.word, known) == 0)
    {
        last.second = second;
        ++last.times;
    }
    else
    {
        auto& s = r.steps[r.count % (juce::uint32) detail::numSteps];
        s.second = second;
        s.times = 1;
        juce::String (known).copyToUTF8 (s.word, sizeof (s.word));
        ++r.count;
    }
    detail::keep();
}

/** The exception nobody caught, from the terminate hook: it is about to end this process. */
inline void setThrown (const juce::String& type, const juce::String& what, const std::array<juce::uint32, detail::numPlaces>& at = {})
{
    const juce::ScopedTryLock sl (detail::writing());
    if (! sl.isLocked()) return;
    describeThrown (type, what).copyToUTF8 (detail::record().thrown, sizeof (detail::Record::thrown));
    std::copy (at.begin(), at.end(), detail::record().thrownAt);
    detail::keep();
}

/** Once, at start-up. Without a file (a full disk, a folder that refuses) the steps stay in memory only. */
inline void start (juce::int64 pid)
{
    {
        const juce::ScopedLock sl (detail::writing());
        auto& r = detail::record();
        if (r.startedMs != 0) return;
        std::memcpy (r.magic, detail::mark, sizeof (r.magic));
        r.startedMs = juce::Time::currentTimeMillis();
        detail::began() = juce::Time::getMillisecondCounterHiRes();

        const auto path = detail::folder().getChildFile (detail::filePrefix (pid) + juce::String (r.startedMs) + ".bin");
        path.getParentDirectory().createDirectory();
        auto f = std::make_unique<juce::FileOutputStream> (path, (size_t) 16);
        if (f->openedOk())
            detail::file() = f.release();
    }
    add ("start");
}

/** What this run did so far, for a report it writes itself (Windows). Nothing when the crash came in the middle of a step. */
inline juce::String text()
{
    const juce::ScopedTryLock sl (detail::writing());
    return sl.isLocked() ? detail::said (detail::record()) : juce::String();
}

/** The steps of the run with this process id that the system started at `launchedMs` and saw crash at `crashedMs`. A number
    is used again by another run, so without both times there is no answer. */
inline juce::String of (juce::int64 pid, juce::int64 launchedMs, juce::int64 crashedMs)
{
    detail::Record found {};
    if (launchedMs > 0 && crashedMs > 0)
        for (const auto& f : detail::folder().findChildFiles (juce::File::findFiles, false, detail::filePrefix (pid) + "*.bin"))
        {
            juce::MemoryBlock data;
            detail::Record r {};
            if (f.getSize() != (juce::int64) sizeof (r) || ! f.loadFileAsData (data) || data.getSize() != sizeof (r))
                continue;
            std::memcpy (&r, data.getData(), sizeof (r));
            if (std::memcmp (r.magic, detail::mark, sizeof (r.magic)) == 0
                && r.startedMs >= launchedMs - 2000 && r.startedMs <= juce::jmin (launchedMs + 120000, crashedMs + 2000)
                && r.startedMs > found.startedMs)
                found = r;
        }
    return found.startedMs != 0 ? detail::said (found) : juce::String();
}

/** Runs that ended well leave a file of a kilobyte: the newest few stay, for a crash the system writes down late. */
inline void tidy()
{
    auto files = detail::folder().findChildFiles (juce::File::findFiles, false, "*.bin");
    const auto started = [] (const juce::File& f) { return f.getFileNameWithoutExtension().fromFirstOccurrenceOf ("-", false, false).getLargeIntValue(); };
    std::sort (files.begin(), files.end(), [&] (const juce::File& a, const juce::File& b) { return started (a) > started (b); });
    for (int i = 20; i < files.size(); ++i)
        if (started (files.getReference (i)) != detail::record().startedMs)
            files.getReference (i).deleteFile();
}

} // namespace CenterTrail
