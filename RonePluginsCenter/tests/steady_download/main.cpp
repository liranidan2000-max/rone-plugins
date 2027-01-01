// One download through SteadyDownload, or the catalog check. run.py drives it against a server that misbehaves.
//   steady_download_test fetch <curl> <dest> <cancel after ms, 0 = never> <url> [second url]
//   steady_download_test catalog <versions.json>
//   steady_download_test routes
#include <juce_core/juce_core.h>
#include <juce_cryptography/juce_cryptography.h>
#include "../../Source/SteadyDownload.h"
#include "../../Source/CatalogForSystem.h"
#include <cstdio>

int main (int argc, char** argv)
{
    juce::StringArray a;
    for (int i = 1; i < argc; ++i) a.add (juce::String::fromUTF8 (argv[i]));

    if (a[0] == "routes")
    {
        const juce::String gh ("https://github.com/liranidan2000-max/rone-plugins/releases/download/RoneReverb-latest/RoneReverb_Installer-508.1.pkg");
        std::printf ("%s|%s|%s|%s\n", SteadyDownload::siteRouteFor ("RoneReverb", gh).toRawUTF8(),
                     SteadyDownload::siteRouteFor ("__center__", gh.replace (".pkg", ".zip")).toRawUTF8(),
                     SteadyDownload::siteRouteFor ("RoneReverb", "https://roneaudio.com/api/v1/app/dev-file?x=.pkg").toRawUTF8(),
                     SteadyDownload::siteRouteFor ("RoneUnknown", gh).toRawUTF8());
        return 0;
    }
    if (a[0] == "catalog")
    {
        const auto root = juce::JSON::parse (juce::File (a[1]).loadFileAsString());
        for (int mac = 0; mac < 2; ++mac)
        {
            const auto seen = catalogForSystem (root, mac != 0);
            for (const auto& p : *seen.getProperty ("plugins", {}).getArray())
                std::printf ("%s %s %s\n", mac ? "mac" : "win", p["id"].toString().toRawUTF8(), p["version"].toString().toRawUTF8());
        }
        for (const auto& p : *root.getProperty ("plugins", {}).getArray())   // the catalog itself stays as it was
            std::printf ("root %s %s\n", p["id"].toString().toRawUTF8(), p["version"].toString().toRawUTF8());
        return 0;
    }

    SteadyDownload::Limits lim;
    lim.connectSeconds = 3; lim.silentSeconds = 3; lim.sizeSeconds = 3; lim.graceSeconds = 3; lim.backoffMs = 200; lim.offlineSeconds = 6;
    const juce::File dest (a[2]);
    const auto cancelAfter = a[3].getIntValue();
    juce::StringArray urls;
    for (int i = 4; i < a.size(); ++i) urls.add (a[i]);

    const auto t0 = juce::Time::getMillisecondCounter();
    double last = -1, backwards = 0;
    const auto r = SteadyDownload::fetch (a[1], urls, dest, lim,
        [&] { return cancelAfter > 0 && juce::Time::getMillisecondCounter() - t0 > (juce::uint32) cancelAfter; },
        [&] (double p) { if (p < last) ++backwards; last = p; }, "=http");
    juce::String sha;
    if (r.ok) { juce::FileInputStream in (dest); sha = juce::SHA256 (in).toHexString(); }
    std::printf ("{\"ok\":%d,\"cancelled\":%d,\"stalled\":%d,\"http\":%d,\"tries\":%d,\"other\":%d,\"total\":%lld,\"ms\":%u,\"progress\":%.3f,\"backwards\":%d,\"sha\":\"%s\",\"detail\":\"%s\"}\n",
                 r.ok, r.cancelled, r.stalled, r.httpStatus, r.tries, r.otherRoute, (long long) r.totalBytes,
                 juce::Time::getMillisecondCounter() - t0, last, (int) backwards, sha.toRawUTF8(),
                 r.detail.replace ("\\", "/").replace ("\"", "'").replace ("\n", " ").replace ("\r", "").toRawUTF8());
    return 0;
}
