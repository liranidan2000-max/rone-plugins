#pragma once

#include <JuceHeader.h>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <tlhelp32.h>
#elif JUCE_MAC
 #include <libproc.h>
#endif

// ============================================================================
// DawRunning - is a music program open right now?
//
// The Center's own update in the background (27.12.2026) restarts the Center, and
// the Center holds RONE Control's MIDI port (ControlPort.h): restarted under an
// open session, the knobs would go dead for a moment. So nobody's DAW, no matter
// which one, is ever open while the Center updates itself unseen.
// ============================================================================
namespace DawRunning
{
/** `program`: the exe's name without ".exe", or the .app's without ".app". */
inline bool isDawName (const juce::String& program)
{
    const auto n = program.trim().toLowerCase();

    // Exact, where a prefix would catch too much ("fl" is also "flux").
    for (auto* exact : { "fl", "fl64", "fl (scaled)", "fl64 (scaled)", "luna", "mixcraft", "samplitude", "sequoia", "acid", "mpc" })
        if (n == exact)
            return true;

    for (auto* start : { "fl studio", "ableton live", "cubase", "nuendo", "dorico", "studio one", "studio pro", "reaper",
                         "bitwig studio", "logic pro", "garageband", "pro tools", "protools", "reason", "cakewalk",
                         "sonar", "waveform", "digital performer", "ardour", "mixbus", "wavelab", "adobe audition",
                         "maschine", "mpc beats", "mpc software", "mpc 2", "mpc 3", "renoise", "davinci resolve", "resolve" })
        if (n.startsWith (start))
            return true;

    return false;
}

inline juce::StringArray runningPrograms()
{
    juce::StringArray names;

   #if JUCE_WINDOWS
    const HANDLE snap = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return names;
    PROCESSENTRY32W e {};
    e.dwSize = sizeof (e);
    for (BOOL ok = Process32FirstW (snap, &e); ok; ok = Process32NextW (snap, &e))
    {
        const juce::String n (e.szExeFile);
        names.add (n.endsWithIgnoreCase (".exe") ? n.dropLastCharacters (4) : n);
    }
    CloseHandle (snap);
   #elif JUCE_MAC
    std::vector<pid_t> pids ((size_t) juce::jmax (0, ::proc_listallpids (nullptr, 0)) + 64);
    const int n = ::proc_listallpids (pids.data(), (int) (pids.size() * sizeof (pid_t)));
    for (int i = 0; i < n; ++i)
    {
        char path[PROC_PIDPATHINFO_MAXSIZE] {};
        if (::proc_pidpath (pids[(size_t) i], path, sizeof (path)) <= 0)
            continue;
        // ".../Ableton Live 12 Suite.app/Contents/MacOS/Live": the app's own name, and only
        // the app itself - not a helper inside its Frameworks.
        const auto p = juce::String::fromUTF8 (path);
        if (p.contains (".app/Contents/MacOS/"))
            names.add (p.upToFirstOccurrenceOf (".app/Contents/MacOS/", false, false).fromLastOccurrenceOf ("/", false, false));
    }
   #endif
    return names;
}

/** The first music program found open, or empty. */
inline juce::String name()
{
    for (const auto& n : runningPrograms())
        if (isDawName (n))
            return n;
    return {};
}
} // namespace DawRunning
