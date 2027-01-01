// CenterWait.h: what the Center says while its own update waits.
//   cmake -S . -B <build> -DJUCE_DIR_SRC=<a JUCE 8 checkout>, build, run. Any system.
#include <JuceHeader.h>
#include "../../Source/CenterWait.h"
#include <cstdio>

static int failures = 0;
static void check (bool ok, const char* what, const juce::String& got)
{
    std::printf ("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (! ok) { std::printf ("     %s\n", got.toRawUTF8()); ++failures; }
}

static PluginInfo plugin (const char* name, PluginStatus s, const char* host = "")
{
    PluginInfo p;
    p.id = juce::String (name).removeCharacters (" ");
    p.name = name;
    p.status = s;
    p.waitingFor = host;
    return p;
}

int main()
{
    using S = PluginStatus;
    auto say = [] (std::vector<PluginInfo> v, bool own = false, double at = 0.0)
    {
        return CenterWait::describe (v, "2.1.84.540", own, at);
    };
    auto is = [] (const CenterWait::Line& l, const char* code, const char* text, const char* what)
    {
        check (l.code == code && l.text == text, what, l.code + " | " + l.text);
    };

    is (say ({}, true, 0.437), "center_update_getting",
        "Center 2.1.84 is downloading (43%). It updates by itself when the download is done.", "its own download, nothing installing");
    is (say ({}, true, 0.0), "center_update_getting",
        "Center 2.1.84 is downloading (0%). It updates by itself when the download is done.", "its own download, not started");
    check (say ({}, true, 1.0).params["percent"] == juce::var (99), "never 100% while it is still downloading", {});
    check (say ({}, true, -1.0).params["percent"] == juce::var (0), "an unknown size reads 0%", {});
    is (say ({ plugin ("RONE Reverb", S::Downloading) }), "center_update_wait_download",
        "The Center updates itself when the installs finish. RONE Reverb is downloading now.", "a plugin downloads");
    is (say ({ plugin ("RONE Reverb", S::Downloading) }, true, 0.5), "center_update_wait_download",
        "The Center updates itself when the installs finish. RONE Reverb is downloading now.", "a plugin and the Center both download");
    is (say ({ plugin ("RONE Delay", S::Queued), plugin ("RONE Reverb", S::Downloading), plugin ("RONE Sidechain", S::WaitingForHost, "Ableton Live") }),
        "center_update_wait_host", "The Center updates itself when the installs finish. RONE Sidechain is loaded in Ableton Live. Close Ableton Live and it installs by itself.",
        "what needs the user comes first");
    is (say ({ plugin ("RONE Listen", S::WaitingForHost) }), "center_update_wait_own",
        "The Center updates itself when the installs finish. RONE Listen is still open. Close it and it installs by itself.", "its own window is open");
    is (say ({ plugin ("RONE Delay", S::ReadyToInstall), plugin ("RONE Reverb", S::Installing) }), "center_update_wait_install",
        "The Center updates itself when the installs finish. RONE Reverb is installing now.", "an install runs");
    is (say ({ plugin ("RONE Delay", S::Uninstalling) }), "center_update_wait_uninstall",
        "The Center updates itself when RONE Delay is uninstalled.", "an uninstall runs");
    is (say ({ plugin ("RONE Delay", S::Queued) }), "center_update_wait_next",
        "The Center updates itself when the installs finish. RONE Delay is next.", "one in the queue");
    is (say ({ plugin ("RONE Delay", S::UpToDate), plugin ("RONE Reverb", S::UpdateAvailable) }), "center_update_waiting",
        "The Center updates itself as soon as the installs finish.", "nothing to name: the old line");

    std::printf (failures == 0 ? "ALL PASS\n" : "%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
