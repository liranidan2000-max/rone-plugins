#pragma once

#include <JuceHeader.h>
#include <functional>

// ============================================================================
// MacInstallerApp - a plugin's .pkg through the Mac's own Installer app.
//
// Support #206 (24.11), #283 (17-24.12), #325 (27.12.2026): on some Macs osascript
// cannot open AppleScript at all, by default or by name, so the Center's one
// password window never comes and a restart does not always bring it back. The
// Installer app asks for the password itself (Authorization Services, no
// AppleScript), and our .pkg files are signed and notarized. So on such a Mac the
// Center opens each .pkg there and waits for the Mac's own receipt of it.
//
// Used only after osascript has said it cannot run: every other Mac keeps the one
// password for the whole batch. Tried with a real password on 27.12.2026 (tests/mac_install_no_applescript.sh).
// ============================================================================
namespace MacInstallerApp
{
    enum class Outcome { installed, closed, timedOut, couldNotOpen, quitting };

    // The newest "install-time" in `pkgutil --file-info` (one block per receipt that
    // holds the path); 0 when no .pkg ever put it there.
    inline juce::int64 newestInstallTime (const juce::String& fileInfo)
    {
        juce::int64 newest = 0;
        for (const auto& line : juce::StringArray::fromLines (fileInfo))
            if (line.trimStart().startsWith ("install-time:"))
                newest = juce::jmax (newest, line.fromFirstOccurrenceOf (":", false, false).trim().getLargeIntValue());
        return newest;
    }

    // What the wait needs from the Mac, so it can be tested without one.
    struct Mac
    {
        std::function<bool()> open;                 // the .pkg, in the Installer app
        std::function<juce::int64()> receiptTime;   // newestInstallTime of the installed bundle
        std::function<bool()> installerRunning;
        std::function<bool()> stop;                 // the Center is quitting
        std::function<void (int)> sleepMs;
    };

    // The receipt is written last, after the files and the package's own scripts, so a
    // new one means it is done. The Installer app gone without one = the user closed it.
    inline Outcome installAndWait (const Mac& mac, int timeoutMs = 15 * 60 * 1000, int stepMs = 1000)
    {
        const auto before = mac.receiptTime();
        if (! mac.open())
            return Outcome::couldNotOpen;

        bool seen = false;
        int gone = 0;
        for (int waited = 0; waited < timeoutMs; waited += stepMs)
        {
            if (mac.stop())
                return Outcome::quitting;
            if (mac.receiptTime() > before)
                return Outcome::installed;

            if (mac.installerRunning())   { seen = true; gone = 0; }
            else if (seen && ++gone >= 3) return Outcome::closed;

            mac.sleepMs (stepMs);
        }
        return Outcome::timedOut;
    }
}
