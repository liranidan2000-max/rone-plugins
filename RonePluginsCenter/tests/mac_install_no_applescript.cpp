// The whole Mac install path on a Mac whose osascript cannot open AppleScript (support #325).
// Linked against the Center's own objects; run with a pretend osascript first on PATH and a home whose
// plug-in folders cannot be written (see mac_install_no_applescript.sh). Usage: <pkg> <sha256>
#include <CoreFoundation/CoreFoundation.h>   // before JUCE: both have a Point
#include "../Source/InstallBatcher.h"
#include <cstdio>

int main (int argc, char** argv)
{
    if (argc < 3) return 2;
    juce::ScopedJuceInitialiser_GUI init;
    setvbuf (stdout, nullptr, _IONBF, 0);
    std::printf ("user vst3 dir: %s\n", VersionChecker::getUserVst3Dir().getFullPathName().toRawUTF8());
    int rc = 3;
    {
        InstallBatcher b;
        b.downloadsPending = [] { return false; };
        b.onStatus = [] (const juce::String& id, PluginStatus s, const juce::String&) { std::printf ("status %s %d\n", id.toRawUTF8(), (int) s); };
        b.onInstallerOpening = [] (const juce::String& t) { std::printf ("NOTICE %s\n", t.toRawUTF8()); };
        b.onResult = [&rc] (const InstallBatcher::Result& r)
        {
            std::printf ("RESULT ok=%d declined=%d code=%s | %s\n", r.ok, r.declined, r.code.toRawUTF8(), r.message.toRawUTF8());
            rc = 0;
        };
        InstallBatcher::Item i;
        i.id = "RoneClipper"; i.name = "RONE Clipper"; i.registryKey = "RoneClipperTest1227"; i.version = "2.0.1";
        i.vst3Bundle = "RONE Clipper.vst3"; i.auBundle = "RONE Clipper.component"; i.standaloneExe = "RONE Clipper.exe";
        i.installer = juce::File (argv[1]); i.sha256 = argv[2];
        b.add (i);
        // Not runDispatchLoop: over ssh there is no NSApp to run. callAsync only needs the run loop.
        for (int k = 0; k < 10000 && rc != 0; ++k)
            CFRunLoopRunInMode (kCFRunLoopDefaultMode, 0.1, false);
    }
    return rc;
}
