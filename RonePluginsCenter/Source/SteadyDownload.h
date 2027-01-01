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
//   - after a try that brought nothing the other route gets a go: the same file
//     from roneaudio.com (/download/<plugin>/mac), which does not pass through
//     GitHub's download servers. It lands in a file of its own, so what GitHub
//     already sent is never thrown away for it. The caller checks the file's
//     SHA256 as always, so it does not matter which road it came by;
//   - no network for a moment (Wi-Fi changed, the computer woke up) is not a dead
//     route: it is asked again for a minute, and the file goes on after it;
//   - only tries that brought nothing new are counted: a bad line that moves a
//     little each time gets there;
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
        int emptyTries     = 4;        // tries in a row on the first route that brought (almost) nothing = given up
        int siteTries      = 2;        // goes the second route gets in between
        int offlineSeconds = 60;       // no network for this long in the middle of a file = given up; a quarter of it
                                       // when not one byte came yet (twenty plugins in a row on a computer that is offline)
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

    // curl's exit codes. 22 is an HTTP answer, 28 a silence, 33 / 36 "cannot go on from the middle".
    inline bool isDiskFailure (int exitCode) { return exitCode == 23; }

    // No name, no connection, or one that was cut before it gave anything: it fails at once, so counting such tries
    // would end a download within seconds of a Wi-Fi that blinked.
    inline bool isNoNetwork (int exitCode)
    {
        return exitCode == 5 || exitCode == 6 || exitCode == 7 || exitCode == 35
            || exitCode == 52 || exitCode == 55 || exitCode == 56;
    }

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
                p.waitForProcessToFinish (1000);          // also takes it off the system's list (Mac)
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

    struct Try { int exitCode = -1; bool ended = false, cancelled = false, started = true; juce::int64 before = 0, after = 0; juce::String words; };

    // One run of curl into `file`, going on from what is there already.
    inline Try runOnce (const juce::String& curl, const juce::String& url, const juce::File& file, const juce::String& protocols,
                        const Limits& lim, const std::function<bool()>& shouldAbort, const std::function<void (juce::int64)>& onSize)
    {
        Try t;
        t.before = file.existsAsFile() ? file.getSize() : (juce::int64) 0;
        t.after = t.before;

        juce::StringArray args { curl, "-L", "-f", "--proto", protocols, "--silent", "--show-error",
                                 "--connect-timeout", juce::String (lim.connectSeconds),
                                 "--speed-limit", juce::String (lim.minBytesPerSecond),
                                 "--speed-time", juce::String (lim.silentSeconds) };
        if (t.before > 0)
            args.addArray (juce::StringArray { "-C", juce::String (t.before) });
        args.addArray (juce::StringArray { "-o", file.getFullPathName(), url });

        juce::ChildProcess p;
        if (! p.start (args, juce::ChildProcess::wantStdErr))
        {
            t.started = false;
            t.words = "curl did not start";
            return t;
        }

        auto lastSize = t.before;
        auto lastMove = juce::Time::getMillisecondCounter();
        auto lastTold = lastMove;
        const auto patience = (juce::uint32) (lim.connectSeconds + lim.silentSeconds + lim.graceSeconds) * 1000;

        t.ended = waitFor (p, [&]
        {
            if (shouldAbort()) { t.cancelled = true; return false; }

            const auto now = juce::Time::getMillisecondCounter();
            if (now - lastTold >= 100)
            {
                lastTold = now;
                const auto size = file.getSize();
                if (size != lastSize) { lastSize = size; lastMove = now; }
                onSize (size);
            }
            return now - lastMove < patience;
        });

        if (t.ended)
        {
            t.words = p.readAllProcessOutput().trim();
            t.exitCode = (int) p.getExitCode();
        }
        else if (! t.cancelled)
            t.words = "no data arrived and curl did not end by itself";

        t.after = file.existsAsFile() ? file.getSize() : (juce::int64) 0;
        return t;
    }

    /** Brings one file to `dest`. Blocks; call it on the download thread.
        urls: the address, and the same file on our own site when there is one. onProgress gets 0..1, about ten times
        a second, only when the size is known, and never goes back.
        protocols: "=https" always; a test on this computer passes "=http". */
    inline Outcome fetch (const juce::String& curl, const juce::StringArray& urls, const juce::File& dest, const Limits& lim,
                          const std::function<bool()>& shouldAbort, const std::function<void (double)>& onProgress,
                          const juce::String& protocols = "=https")
    {
        Outcome out;
        const auto side = dest.getSiblingFile (dest.getFileName() + ".site");
        dest.deleteFile();
        side.deleteFile();

        int siteLeft = urls.size() > 1 ? lim.siteTries : 0;
        int emptyInARow = 0, slowAsks = 0;
        bool onSite = false, fromStartOnly = false, offline = false;
        juce::uint32 offlineSince = 0;
        juce::int64 best = 0;          // the furthest the first route ever got
        juce::int64 mark = 0;          // how far it was when it last counted as moving: small steps add up
        double told = 0.0;

        for (;;)
        {
            if (shouldAbort()) { out.cancelled = true; break; }
            ++out.tries;

            const auto url = urls[onSite ? 1 : 0];
            if (out.totalBytes <= 0 && slowAsks < 2)
            {
                const auto asked = juce::Time::getMillisecondCounter();
                out.totalBytes = askSize (curl, url, protocols, lim, shouldAbort);
                if (juce::Time::getMillisecondCounter() - asked > 3000)
                    ++slowAsks;
                if (shouldAbort()) { out.cancelled = true; break; }
            }

            const auto& file = onSite ? side : dest;
            if (onSite || fromStartOnly)
                file.deleteFile();                        // our site, for one, sends a file from its first byte only

            const auto t = runOnce (curl, url, file, protocols, lim, shouldAbort, [&] (juce::int64 size)
            {
                if (out.totalBytes > 0 && onProgress)
                    onProgress (told = juce::jmax (told, juce::jlimit (0.0, 1.0, (double) size / (double) out.totalBytes)));
            });

            if (t.cancelled) { out.cancelled = true; break; }
            if (! t.started) { out.stalled = false; out.httpStatus = 0; out.detail = t.words; break; }

            // All of it is here, also when the line went silent right after the last byte.
            if (out.totalBytes > 0 ? t.after == out.totalBytes || (t.exitCode == 0 && t.after > out.totalBytes) : t.exitCode == 0)
            {
                if (onSite && ! side.moveFileTo (dest))
                {
                    out.stalled = false;
                    out.httpStatus = 0;
                    out.detail = "the file could not be put in its place";
                    break;
                }
                out.ok = true;
                out.stalled = false;
                out.httpStatus = 0;
                out.detail.clear();
                out.otherRoute = onSite;
                break;
            }

            if (isDiskFailure (t.exitCode))
            {
                out.stalled = false;
                out.httpStatus = 0;
                out.detail = t.words;
                break;
            }

            const int http = t.exitCode != 22 ? 0 : t.words.fromLastOccurrenceOf ("returned error:", false, true).trim()
                                                           .upToFirstOccurrenceOf (" ", false, false).getIntValue();
            const bool noNetwork = isNoNetwork (t.exitCode) && t.after - t.before < kProgressBytes;

            if (noNetwork && (! offline || t.after > t.before))
                offlineSince = juce::Time::getMillisecondCounter();
            offline = noNetwork;

            if (onSite)
            {
                // Whatever it was, back to the first route, which goes on from where it stopped and whose reason is the one
                // that is told. A 4xx here only says that the site has no such file.
                side.deleteFile();
                if (http >= 400 && http < 500) siteLeft = 0;
                else if (! noNetwork)          --siteLeft;
                onSite = false;
            }
            else
            {
                if ((t.exitCode == 33 || t.exitCode == 36) && ! fromStartOnly)
                {
                    fromStartOnly = true;                 // this server cannot go on from the middle: again, at once
                    continue;
                }

                out.detail = t.words;
                out.httpStatus = http;
                out.stalled = ! t.ended || t.exitCode == 28;

                if (http == 416)
                    dest.deleteFile();                    // what is here does not fit the file there: from the start
                else if (http >= 400 && http < 500)
                    break;                                // gone or refused: that is the answer about the file, and the site is not
                                                          // asked: what was taken down must not come in through the side door

                const bool moved = t.after - mark >= kProgressBytes;
                if (moved) mark = t.after;
                best = juce::jmax (best, t.after);

                if (moved)             emptyInARow = 0;
                else if (! noNetwork)  ++emptyInARow;

                if (emptyInARow >= lim.emptyTries)
                    break;
                onSite = ! moved && siteLeft > 0;
            }

            if (offline && juce::Time::getMillisecondCounter() - offlineSince
                               >= (juce::uint32) lim.offlineSeconds * (best > 0 ? 1000 : 250))
                break;

            // A busy server (5xx) gets longer and longer, as it always did: 1.5, 4.5 and 10.5 s.
            static constexpr int busy[] = { 1, 3, 7 };
            const int wait = lim.backoffMs * (onSite || offline ? 1
                                              : out.httpStatus >= 500 ? busy[juce::jlimit (0, 2, emptyInARow - 1)]
                                                                      : juce::jlimit (1, 3, emptyInARow));
            for (int waited = 0; waited < wait && ! shouldAbort(); waited += 50)
                juce::Thread::sleep (50);
        }

        side.deleteFile();
        return out;
    }
}
