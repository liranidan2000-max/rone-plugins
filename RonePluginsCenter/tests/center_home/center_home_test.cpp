// CenterHome.h and DawRunning.h on their own: what may run from the user's folder, what
// happens when a step fails, and which programs hold a background update back.
//   Windows only, by hand: cmake -DJUCE_DIR_SRC=<a JUCE 8 checkout>, then run it as
//   <home>\machine\RONE Plugins Center.exe with RONE_CENTER_TEST_HOME=<home> and the path of a released Center.
#include <JuceHeader.h>
#include "../../Source/CenterHome.h"
#include "../../Source/DawRunning.h"
#include <cstdio>

static int failures = 0;
static void check (bool ok, const char* what)
{
    std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", what);
    if (! ok) ++failures;
}

static juce::String shaOf (const juce::File& f) { juce::FileInputStream in (f); return juce::SHA256 (in).toHexString(); }

static bool newer (const juce::String& a, const juce::String& b)
{
    const auto x = juce::StringArray::fromTokens (a, ".", {}), y = juce::StringArray::fromTokens (b, ".", {});
    for (int i = 0; i < 4; ++i)
        if (x[i].getIntValue() != y[i].getIntValue()) return y[i].getIntValue() > x[i].getIntValue();
    return false;
}

int main (int argc, char** argv)
{
    using namespace CenterHome;
    juce::StringArray args (argv, argc);

    // Started by handOff / start below, as the "user copy": leave a note of the command line.
    if (isUserCopy())
    {
        userDir().getChildFile ("ran.txt").appendText (commandLineArgs() + "\n");
        return args.contains ("--die") ? 7 : 0;
    }

    const juce::File signedCenter (args[1]);          // a released Center
    const auto work = userDir().getParentDirectory().getParentDirectory().getChildFile ("work");
    work.createDirectory();
    std::printf ("test home: %s\n", testHome().getFullPathName().toRawUTF8());
    check (testHome() != juce::File() && isMachineCopy() && ! isInstalledCopy(), "runs as the machine copy of a test home");

    std::printf ("signatures\n");
    check (trustedSigner (signedCenter) == "liran rone kalifa", "a released Center: our name");
    const auto changed = work.getChildFile ("changed.exe");
    signedCenter.copyFileTo (changed);
    {
        juce::FileOutputStream out (changed);
        out.setPosition (400000); out.writeByte (0x5a); out.writeByte (0x5b);
    }
    check (trustedSigner (changed).isEmpty(), "two bytes changed: no signer");
    check (trustedSigner (exe()).isEmpty(), "an unsigned program: no signer");
    const auto ms = trustedSigner (juce::File ("C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe"));
    check (ms.isNotEmpty() && ms != "liran rone kalifa", "somebody else's program: their name, not ours");
    check (signerVerdict ("liran rone kalifa", "liran rone kalifa", true), "ours beside ours: runs");
    check (! signerVerdict ("liran rone kalifa", ms, true) && ! signerVerdict ("liran rone kalifa", {}, true), "another signer, or none: does not run");
    check (! signerVerdict ({}, "liran rone kalifa", true) && ! signerVerdict ({}, {}, true), "an installed Center with a broken signature starts nothing");
    check (! signerVerdict ("liran rone kalifa", {}, false), "a signed Center outside its folder does not take an unsigned file either");
    check (signerVerdict ({}, {}, false), "a build from a source tree takes an unsigned file");

    std::printf ("place\n");
    juce::String why;
    const auto good = exe();                       // version 2.1.80, from version.rc
    const auto sha = shaOf (good);
    check (! place (good, sha.replaceCharacter (sha[0], sha[0] == 'a' ? 'b' : 'a'), "2.1.80.1", why) && ! userExe().exists(), "another hash: refused, nothing left");
    std::printf ("      %s\n", why.toRawUTF8()); why.clear();
    check (! place (good, {}, "2.1.80.1", why) && ! userExe().exists(), "no hash: refused"); why.clear();
    check (! place (good, sha, "2.1.99.1", why) && ! userExe().exists(), "an older Center under a newer name: refused");
    std::printf ("      %s\n", why.toRawUTF8()); why.clear();
    check (userDir().findChildFiles (juce::File::findFiles, false, "*.exe").isEmpty(), "no leftovers after a refusal");
    check (place (good, sha, "2.1.80.1", why) && why.isEmpty() && userExe().existsAsFile(), "the right file: in place");
    auto s = State::load();
    check (s.isValid() && s.version == "2.1.80.1" && ! s.healthy && s.starts == 1, "its note: the version, not proven yet");

    std::printf ("handing over\n");
    const auto ran = userDir().getChildFile ("ran.txt");
    auto runs = [&] { const auto l = juce::StringArray::fromLines (ran.loadFileAsString().trim()); return ran.existsAsFile() ? l.size() : 0; };
    check (! handOff ("--tray", "2.1.80.1", newer) && runs() == 0, "the same version: the installer's copy stays");
    check (! handOff ("--tray", "2.1.81.5", newer) && runs() == 0, "the installer's copy is newer: it stays");
    check (handOff ("--link \"ronecenter://open?x=a b\"", "2.1.79.3", newer) && runs() == 1, "newer: it runs instead");
    check (ran.loadFileAsString().trim() == "--link \"ronecenter://open?x=a b\"", "with the same command line, quotes and all");
    check (State::load().starts == 2, "the start is counted");
    check (handOff ("--third", "2.1.79.3", newer) && State::load().starts == 3, "third start, still not proven");
    check (! handOff ({}, "2.1.79.3", newer) && runs() == 2, "never stayed up three times: left alone");

    s = State::load(); s.healthy = true; s.starts = 0; s.save();
    check (handOff ({}, "2.1.79.3", newer) && State::load().starts == 1, "proven: runs, and the start is still counted");
    {
        const auto open = CreateMutexW (nullptr, FALSE, L"RonePluginsCenterRunningTest");
        check (handOff ({}, "2.1.79.3", newer) && State::load().starts == 1, "a Center is open already: a second one is not counted");
        CloseHandle (open);
    }
    s = State::load(); s.starts = 3; s.save();
    check (! handOff ({}, "2.1.79.3", newer), "stayed up in the tray, then fell three times: left alone too");
    s.starts = 0; s.save();
    check (! handOff ("--die", "2.1.79.3", newer), "ends at once with an error: the installer's copy opens");
    { juce::FileOutputStream out (userExe()); out.setPosition (userExe().getSize()); out.writeByte (1); }
    check (! handOff ({}, "2.1.79.3", newer), "its size changed since: left alone");
    stateFile().replaceWithText ("{ broken");
    check (! handOff ({}, "2.1.79.3", newer), "a broken note: left alone");

    std::printf ("replacing a copy that runs\n");
    check (place (good, sha, "2.1.80.2", why), "over the changed one");
    const auto held = CreateFileW (userExe().getFullPathName().toWideCharPointer(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    check (! place (good, sha, "2.1.80.3", why) && State::load().version == "2.1.80.2" && userExe().existsAsFile(), "a file that cannot be moved: the old one and its note stay");
    std::printf ("      %s\n", why.toRawUTF8()); why.clear();
    CloseHandle (held);
    const auto mapped = LoadLibraryExW (userExe().getFullPathName().toWideCharPointer(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
    check (mapped != nullptr && place (good, sha, "2.1.80.4", why) && State::load().version == "2.1.80.4", "a program that is running: replaced under it");
    if (mapped != nullptr) FreeLibrary (mapped);
    giveUpOnUserCopy();
    check (State::load().gaveUp() && ! handOff ({}, "2.1.79.3", newer), "given up: not started again");

    std::printf ("music programs\n");
    for (auto* n : { "FL64", "fl64 (scaled)", "FL Studio 2026", "Ableton Live 12 Suite", "Cubase14", "Nuendo13", "Studio One", "reaper", "REAPER", "Bitwig Studio", "Logic Pro", "GarageBand", "Pro Tools", "ProTools", "Reason", "Resolve", "MPC Beats", "MPC" })
        check (DawRunning::isDawName (n), n);
    for (auto* n : { "chrome", "flux", "FlashPlayer", "RONE Plugins Center", "explorer", "Spotify", "Live", "logioptionsplus", "acidtest", "Lunar Client", "mpc-hc64", "MpCmdRun", "" })
        check (! DawRunning::isDawName (n), (juce::String ("not: ") + n).toRawUTF8());
    check (DawRunning::runningPrograms().size() > 20, "the running programs are read");
    std::printf ("  open now: %s\n", DawRunning::name().toRawUTF8());

    std::printf (failures == 0 ? "ALL PASSED\n" : "%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
