#pragma once
#include <juce_core/juce_core.h>

// ============================================================================
// SteadyDownload - the Mac's installer download, which never waits for ever
// ----------------------------------------------------------------------------
// Until 2.1.82 the Mac ran /usr/bin/curl with no limit of any kind. A connection
// that went silent (reported five times by one customer between November and
// January: stuck at 0 %, stuck half way, "came back when I connected my VPN")
// kept curl waiting with no end, and with it the ONE download thread: every
// other plugin and the Center's own update stood behind it. At 0 % even Cancel
// did nothing, because the size question before the transfer was waited for
// without looking at anything else.
//
// Now:
//   - a transfer that moves less than 1 KB/s for 20 s is ended (curl's own
//     limit), and a second clock here ends a curl that does not end itself;
//   - the next try goes on from the byte where the last one stopped;
//   - a route that brings nothing is left for the other one: the same file from
//     roneaudio.com (/download/<plugin>/mac), which does not pass through
//     GitHub's download servers. The caller checks the file's SHA256 as always,
//     so it does not matter which road it came by;
//   - every wait looks at Cancel.
//
// No JUCE GUI, no Center: tests/steady_download runs it against a server that
// goes silent on purpose, on Windows and on a Mac.
// ============================================================================
namespace SteadyDownload
{
    struct Limits
    {
        int connectSeconds = 15;       // no connection by then = the try is over
        int silentSeconds  = 20;       // under minBytesPerSecond for this long = the try is over
        int minBytesPerSecond = 1024;
        int sizeSeconds    = 12;       // the size question before the transfer, all of it
        int graceSeconds   = 15;       // on top of the two above, before curl itself is ended from here
        int backoffMs      = 1500;
        int emptyTries     = 2;        // tries in a row that brought (almost) nothing before a route is given up;
                                       // one is enough while there is another route to go to
        int maxTries       = 12;       // all tries together, however well each one goes
    };

    // Less than this is not progress: a route that gives a few KB and stops is a dead one.
    constexpr juce::int64 kProgressBytes = 256 * 1024;

    struct Outcome
    {
        bool ok = false;
        bool cancelled = false;
        bool stalled = false;          // the last try ended because nothing moved
        int httpStatus = 0;            // the server's answer, when that was the reason
        int tries = 0;
        bool otherRoute = false;       // the file came by the second route
        juce::int64 totalBytes = 0;    // what the server said, 0 = it did not
        juce::String detail;           // curl's own words
    };

    // The same installer on our own site, for a release asset of GitHub's: ".../RoneReverb-latest/<file>.pkg".
    // Empty when the site has no such address (the Center itself, a DEV build, a plugin that is not in its list yet).
    // The list is the site's PLUGIN_INSTALLERS_MAC (worker/index.js); a plugin missing there answers 404, which
    // only means that this route is not one.
    inline juce::String siteRouteFor (const juce::String& pluginId, const juce::String& url)
    {
        static const char* const known[][2] = {
            { "ReverseReverb", "reverse-reverb" }, { "RoneStutter", "stutter" },   { "RoneStucker", "stucker" },
            { "RoneThrow", "throw" },              { "RoneClipper", "clipper" },   { "RoneRise", "rise" },
            { "RoneIron", "iron" },                { "RoneFlanger", "flanger" },   { "RoneAfterspace", "afterspace" },
            { "RONEAnalyzer", "analyzer" },        { "Rone1176", "1176" },         { "Rone2A", "2a" },
            { "RoneSidechain", "sidechain" },      { "RoneDelay", "delay" },       { "RoneReverb", "reverb" },
            { "RoneFilter", "eclipse" },           { "RoneGrain", "dmt" },         { "RoneListen", "listen" },
            { "RoneFuzz", "fuzz" },                { "RoneWide", "wide" },         { "RonePanorama", "panorama" },
            { "RoneTimer", "timer" },              { "RoneMax", "max" },           { "RoneTonic", "tonic" },
        };

        if (! url.startsWithIgnoreCase ("https://github.com/") || ! url.endsWithIgnoreCase (".pkg"))
            return {};
        for (const auto& k : known)
            if (pluginId == k[0])
                return "https://roneaudio.com/download/" + juce::String (k[1]) + "/mac";
        return {};
    }

    // curl's exit codes that mean "the line, not the file": worth another go. 22 (an HTTP answer) is read apart,
    // 23 is our own disk.
    inline bool isDiskFailure (int exitCode) { return exitCode == 23; }

    // Waits for a child without ever losing its exit code: on a Mac a second isRunning() after the end finds
    // nothing to wait for and reports 0, so it is asked until the first "no" and never again.
    template <typename Keep>
    inline bool waitFor (juce::ChildProcess& p, Keep&& keepGoing)
    {
        while (p.isRunning())
        {
            if (! keepGoing())
            {
                p.kill();
                return false;
            }
            juce::Thread::sleep (50);
        }
        return true;
    }

    inline juce::int64 askSize (const juce::String& curl, const juce::String& url, const juce::String& protocols,
                                const Limits& lim, const std::function<bool()>& shouldAbort)
    {
        juce::ChildProcess head;
        const juce::StringArray args { curl, "-sIL", "--proto", protocols,
                                       "--connect-timeout", juce::String (lim.connectSeconds),
                                       "--max-time", juce::String (lim.sizeSeconds), url };
        if (! head.start (args, juce::ChildProcess::wantStdOut))
            return 0;

        const auto started = juce::Time::getMillisecondCounter();
        if (! waitFor (head, [&] { return ! shouldAbort()
                                       && juce::Time::getMillisecondCounter() - started < (juce::uint32) (lim.sizeSeconds + 3) * 1000; }))
            return 0;

        // The last answer of the redirects is the file's own. An error page has a length too: only a 2xx counts.
        juce::int64 total = 0;
        int status = 0;
        for (const auto& line : juce::StringArray::fromLines (head.readAllProcessOutput()))
        {
            const auto t = line.trim();
            if (t.startsWithIgnoreCase ("HTTP/"))
            {
                status = t.fromFirstOccurrenceOf (" ", false, false).getIntValue();
                total = 0;
            }
            else if (t.startsWithIgnoreCase ("content-length:") && status >= 200 && status < 300)
                total = t.fromFirstOccurrenceOf (":", false, true).trim().getLargeIntValue();
        }
        return total;
    }

    /** Brings one file to `dest`. Blocks; call it on the download thread.
        urls: the routes, best first. onProgress gets 0..1, about ten times a second, only when the size is known.
        protocols: "=https" always; a test on this computer passes "=http". */
    inline Outcome fetch (const juce::String& curl, const juce::StringArray& urls, const juce::File& dest, const Limits& lim,
                          const std::function<bool()>& shouldAbort, const std::function<void (double)>& onProgress,
                          const juce::String& protocols = "=https")
    {
        Outcome out;
        dest.deleteFile();

        auto routes = urls;
        int route = 0, emptyInARow = 0;

        while (out.tries < lim.maxTries && route < routes.size())
        {
            if (shouldAbort()) { out.cancelled = true; break; }
            ++out.tries;

            const auto url = routes[route];
            if (out.totalBytes <= 0)
                out.totalBytes = askSize (curl, url, protocols, lim, shouldAbort);
            if (shouldAbort()) { out.cancelled = true; break; }

            const auto before = dest.existsAsFile() ? dest.getSize() : (juce::int64) 0;

            juce::StringArray args { curl, "-L", "-f", "--proto", protocols, "--silent", "--show-error",
                                     "--connect-timeout", juce::String (lim.connectSeconds),
                                     "--speed-limit", juce::String (lim.minBytesPerSecond),
                                     "--speed-time", juce::String (lim.silentSeconds) };
            if (before > 0)
                args.addArray (juce::StringArray { "-C", juce::String (before) });
            args.addArray (juce::StringArray { "-o", dest.getFullPathName(), url });

            out.stalled = false;
            out.httpStatus = 0;
            int exitCode = -1;
            bool ended = false;
            {
                juce::ChildProcess p;
                if (! p.start (args, juce::ChildProcess::wantStdErr))
                {
                    out.detail = "curl did not start";
                    break;
                }

                auto lastSize = before;
                auto lastMove = juce::Time::getMillisecondCounter();
                auto lastTold = lastMove;
                const auto patience = (juce::uint32) (lim.connectSeconds + lim.silentSeconds + lim.graceSeconds) * 1000;

                ended = waitFor (p, [&]
                {
                    if (shouldAbort()) { out.cancelled = true; return false; }

                    const auto now = juce::Time::getMillisecondCounter();
                    if (now - lastTold >= 100)
                    {
                        lastTold = now;
                        const auto size = dest.getSize();
                        if (size != lastSize) { lastSize = size; lastMove = now; }
                        if (out.totalBytes > 0 && onProgress)
                            onProgress (juce::jlimit (0.0, 1.0, (double) size / (double) out.totalBytes));
                    }
                    return now - lastMove < patience;
                });

                if (ended)
                {
                    out.detail = p.readAllProcessOutput().trim();
                    exitCode = (int) p.getExitCode();
                }
            }

            if (out.cancelled)
                break;

            const auto after = dest.existsAsFile() ? dest.getSize() : (juce::int64) 0;

            if (exitCode == 0 && (out.totalBytes <= 0 || after >= out.totalBytes))
            {
                out.ok = true;
                out.detail.clear();
                out.otherRoute = route > 0;
                break;
            }

            if (isDiskFailure (exitCode))
                break;

            if (exitCode == 22)
            {
                out.httpStatus = out.detail.fromLastOccurrenceOf ("returned error:", false, true).trim()
                                           .upToFirstOccurrenceOf (" ", false, false).getIntValue();
                if (out.httpStatus == 416)
                    dest.deleteFile();                    // what is here does not fit the file there: from the start
                else if (out.httpStatus < 500)
                {
                    // Gone or refused. On the first route that is the answer about the file, and the other one is
                    // not asked: a release that was taken down must not come in through the side door. On the
                    // second it only says that there is no second route: back to the first, for its own tries.
                    if (route == 0)
                        break;
                    out.httpStatus = 0;
                    out.stalled = true;
                    routes.remove (route);
                    route = 0;
                    emptyInARow = 0;
                    dest.deleteFile();
                    continue;
                }
            }
            else if (! ended || exitCode == 28)
            {
                out.stalled = true;
                if (! ended) out.detail = "no data arrived and curl did not end by itself";
            }
            else if (exitCode == 33 || exitCode == 36)
                dest.deleteFile();                        // this server cannot go on from the middle

            emptyInARow = after - before >= kProgressBytes ? 0 : emptyInARow + 1;
            const bool another = route + 1 < routes.size();

            if (emptyInARow >= (another ? 1 : lim.emptyTries))
            {
                if (! another)
                    break;
                ++route;
                emptyInARow = 0;
                dest.deleteFile();                        // our site sends the file from its first byte only
            }

            const int wait = lim.backoffMs * juce::jlimit (1, 4, out.httpStatus >= 500 ? out.tries * 2 : emptyInARow + 1);
            for (int waited = 0; waited < wait && ! shouldAbort(); waited += 50)
                juce::Thread::sleep (50);
        }

        return out;
    }
}
