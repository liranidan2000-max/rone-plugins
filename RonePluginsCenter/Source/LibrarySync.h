#pragma once

#include <JuceHeader.h>
#include <map>

// ============================================================================
// LibrarySync - a product's private sample library, from roneaudio.com into
// the user's own folder (8.12.2026, the manifest's "library": true).
//
// After a successful install of such a product - and from its card's
// "Download library" - the Center asks <api>/app/library?product=<id> with this
// computer's device token, exactly as it asks /app/dev. The server answers only
// an account that may have the library (a live licence of the product, a dev
// account, a listed tester); anyone else gets 404. The answer:
//   { product, version, folder, files: [ { name, size, sha256, url } ] }
// where every url is a signed /api/v1/app/library-file link that expires after
// six hours (a long download asks for fresh links, see runJob).
//
// The files land in the user's own folder - no installer, no admin rights:
//   Windows  %APPDATA%\RonePlugins\<id>\Library
//   macOS    ~/Library/Application Support/RonePlugins/<id>/Library
// which is the folder the plug-in reads first. The server's `folder` is never
// used to make a path: the id and each file name are checked here, and a name
// that could climb out of the folder refuses the whole answer.
//
// A file whose SHA256 already matches is never fetched again. A stamp beside the
// files (.rone-library.json) remembers size, time and hash of every file it
// verified, so a library of gigabytes is not hashed again on every check. A
// transfer goes into <folder>/.rone-download/<name>.part, resumes where it
// stopped (HTTP Range; curl -C - on the Mac) after a dropped connection or a
// restart of the Center, is checked against its SHA256 and only then moved into
// place. The plug-in lists the top of the folder only, so it never meets a half
// file.
//
// One worker thread: one product at a time, one file at a time - a library is
// big, and its owner is usually working while it arrives. Files the server does
// not list are left alone (they may be the user's own). Nothing here ever runs a
// downloaded file. Reuses NetworkManager's ways: https only, a .part file, short
// retries with growing waits, a progress tick a few times a second, the curl path
// on the Mac.
// ============================================================================
class LibrarySync : private juce::Thread
{
public:
    // What the page shows on a card. "missing" / "ok" come from the disk alone
    // (no network): the stamp says whether the last run went through.
    struct Status
    {
        juce::String state;        // "missing", "ok", "checking", "downloading", "error"
        double       progress = 0.0;
        juce::String error;        // with "error": not_available, offline, server, expired, disk, verify, in_use, bad_answer, write
    };

    // GET /app/library?product=<id> with the device token: the JSON answer and the HTTP status (0 = no answer).
    using ListFetch = std::function<juce::var (int& status)>;

    LibrarySync() : juce::Thread ("RONE-Library") {}

    ~LibrarySync() override
    {
        alive->store (false);
        cancelCurrent = true;
        signalThreadShouldExit();
        wake.signal();
        stopThread (8000);
    }

    // Message thread. onStateChanged: a card's state moved (queued, checking, downloading, done, failed).
    // onProgress: a few times a second while bytes arrive. onFinished: a run ended - files = how many were
    // fetched (0 = everything was already there), error = the code above when it failed.
    std::function<void (const juce::String& id)> onStateChanged;
    std::function<void (const juce::String& id, double progress)> onProgress;
    std::function<void (const juce::String& id, bool ok, const juce::String& error, int files)> onFinished;

    // Queue a run for one product. origin: where the signed file links live ("https://roneaudio.com").
    // False when the id cannot be a folder name or the run is already queued / running.
    bool start (const juce::String& productId, ListFetch fetch, const juce::String& origin)
    {
        if (! isSafeProductId (productId) || fetch == nullptr || ! origin.startsWithIgnoreCase ("https://"))
            return false;
        {
            const juce::ScopedLock sl (lock);
            if (currentId == productId)
                return false;
            for (auto& j : queue)
                if (j.id == productId)
                    return false;
            queue.add ({ productId, std::move (fetch), origin });
            live[productId] = { "checking", 0.0, {} };
        }
        if (! isThreadRunning())
            startThread();
        wake.signal();
        changed (productId);
        return true;
    }

    // A queued run leaves the queue; the running one stops at its next block (its .part stays for a resume).
    void cancel (const juce::String& productId)
    {
        bool wasQueued = false;
        {
            const juce::ScopedLock sl (lock);
            for (int i = queue.size(); --i >= 0;)
                if (queue.getReference (i).id == productId) { queue.remove (i); wasQueued = true; }
            if (currentId == productId)
                cancelCurrent = true;
            else if (wasQueued)
                live.erase (productId);
        }
        if (wasQueued)
            changed (productId);
    }

    bool isActive (const juce::String& productId) const
    {
        const juce::ScopedLock sl (lock);
        if (currentId == productId)
            return true;
        for (auto& j : queue)
            if (j.id == productId)
                return true;
        return false;
    }

    bool isWorking() const
    {
        const juce::ScopedLock sl (lock);
        return currentId.isNotEmpty() || ! queue.isEmpty();
    }

    // The card's state: the live one while a run is queued, running or has failed, else the disk's.
    Status statusOf (const juce::String& productId) const
    {
        {
            const juce::ScopedLock sl (lock);
            const auto it = live.find (productId);
            if (it != live.end())
                return it->second;
        }
        return { isCompleteOnDisk (productId) ? "ok" : "missing", 0.0, {} };
    }

    // A transfer that stopped half way (the Center quit, the computer slept): worth resuming by itself.
    static bool hasPartialDownload (const juce::String& productId)
    {
        if (! isSafeProductId (productId))
            return false;
        const auto dl = folderFor (productId).getChildFile (kDownloadDir);
        return dl.isDirectory() && ! dl.findChildFiles (juce::File::findFiles, true, "*.part").isEmpty();
    }

    // ---- the rules, static so they can be read (and tried) on their own ----

    static constexpr const char* kStampName   = ".rone-library.json";
    static constexpr const char* kDownloadDir = ".rone-download";

    static juce::File folderFor (const juce::String& productId)
    {
       #if JUCE_MAC
        // JUCE's userApplicationDataDirectory is ~/Library on a Mac; apps keep their data one level in.
        auto base = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/Application Support");
       #else
        auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);   // %APPDATA%
       #endif
        return base.getChildFile ("RonePlugins").getChildFile (productId).getChildFile ("Library");
    }

    // A manifest id is a folder name here: letters, digits, '_' and '-' only.
    static bool isSafeProductId (const juce::String& id)
    {
        return id.isNotEmpty() && id.length() <= 64
            && id.containsOnly ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-");
    }

    // A file name from the server as a path inside the library folder ("Bank A.sf2", "Extra/Take 2.wav"), or
    // empty when it could land anywhere else: no drive, no backslash, no "." / ".." or hidden segment, no
    // character Windows refuses, no device name, at most four levels.
    static juce::String safeRelativeName (const juce::String& raw)
    {
        const auto name = raw.trim();
        if (name.isEmpty() || name.length() > 200 || name.startsWithChar ('/') || name.containsAnyOf ("\\:*?\"<>|"))
            return {};
        for (auto c : name)
            if (c < 0x20 || c == 0x7f)
                return {};

        auto parts = juce::StringArray::fromTokens (name, "/", {});
        if (parts.size() > 4)
            return {};

        static const juce::StringArray reserved { "CON", "PRN", "AUX", "NUL",
                                                  "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
                                                  "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9" };
        for (auto& seg : parts)
        {
            if (seg.isEmpty() || seg.length() > 128 || seg.startsWithChar ('.') || seg.endsWithChar ('.')
                || seg.startsWithChar (' ') || seg.endsWithChar (' ')
                || reserved.contains (seg.upToFirstOccurrenceOf (".", false, false).trim(), true))
                return {};
        }
        return parts.joinIntoString ("/");
    }

    // The server's link as a full https address on the API's own host, or empty when it is anything else:
    // only <origin>/api/v1/app/library-file?..., given as that path or in full.
    static juce::String fileUrlFor (const juce::String& url, const juce::String& origin)
    {
        const auto o = origin.trimCharactersAtEnd ("/");
        if (! o.startsWithIgnoreCase ("https://") || url.containsAnyOf ("#\\ ") || url.isEmpty())
            return {};

        juce::String full;
        if (url.startsWithChar ('/') && ! url.startsWith ("//"))
            full = o + url;
        else if (url.startsWithIgnoreCase (o + "/"))
            full = o + url.substring (o.length());
        else
            return {};

        const auto path = full.substring (o.length()).upToFirstOccurrenceOf ("?", false, false);
        if (path != "/api/v1/app/library-file" || ! full.containsChar ('?'))
            return {};
        return full;
    }

    static bool isSha256Hex (const juce::String& s)
    {
        return s.length() == 64 && s.containsOnly ("0123456789abcdefABCDEF");
    }

    // The stamp says the last run went through, and every file it verified is still there at its size.
    static bool isCompleteOnDisk (const juce::String& productId)
    {
        if (! isSafeProductId (productId))
            return false;
        const auto folder = folderFor (productId);
        const auto stamp = juce::JSON::parse (folder.getChildFile (kStampName).loadFileAsString());
        if (! (bool) stamp.getProperty ("complete", false))
            return false;
        const auto* files = stamp.getProperty ("files", {}).getDynamicObject();
        if (files == nullptr)
            return false;
        for (auto& kv : files->getProperties())
        {
            const auto f = folder.getChildFile (kv.name.toString());
            if (! f.existsAsFile() || f.getSize() != (juce::int64) (double) kv.value.getProperty ("size", -1.0))
                return false;
        }
        return true;
    }

private:
    struct Job
    {
        juce::String id;
        ListFetch    fetch;
        juce::String origin;
    };

    struct Entry
    {
        juce::String name;           // safe relative name
        juce::int64  size = 0;
        juce::String sha256;         // lower case
        juce::String url;            // full https address
    };

    enum class Outcome { ok, cancelled, retry, expired, restart, fatal };

    // ---- worker ----
    void run() override
    {
        while (! threadShouldExit())
        {
            Job job;
            bool have = false;
            {
                const juce::ScopedLock sl (lock);
                if (! queue.isEmpty())
                {
                    job = queue.removeAndReturn (0);
                    currentId = job.id;
                    cancelCurrent = false;
                    have = true;
                }
            }
            if (! have)
            {
                wake.wait (-1);
                continue;
            }

            int fetched = 0;
            const auto error = runJob (job, fetched);
            const bool cancelled = error == "cancelled";

            {
                const juce::ScopedLock sl (lock);
                currentId.clear();
                if (error.isEmpty() || cancelled)
                    live.erase (job.id);
                else
                    live[job.id] = { "error", 0.0, error };
            }
            if (threadShouldExit())
                return;
            changed (job.id);
            if (! cancelled)
                post ([this, id = job.id, error, fetched] { if (onFinished) onFinished (id, error.isEmpty(), error, fetched); });
        }
    }

    bool shouldStop() const { return threadShouldExit() || cancelCurrent.load(); }

    void setLive (const juce::String& id, const juce::String& state, double progress)
    {
        const juce::ScopedLock sl (lock);
        live[id] = { state, progress, {} };
    }

    // Asks the server for the list; "" = fine, else the error code. A 404 is "not for this account".
    static juce::String fetchList (const Job& job, const juce::String& origin, juce::String& version, juce::Array<Entry>& out)
    {
        int status = 0;
        const auto answer = job.fetch (status);
        if (status == 404 || status == 403 || status == 401) return "not_available";
        if (status == 0)                                     return "offline";
        if (status != 200 || ! answer.isObject())            return "server";

        if (! answer.getProperty ("product", {}).toString().equalsIgnoreCase (job.id))
            return "bad_answer";
        version = answer.getProperty ("version", {}).toString().trim().substring (0, 40);

        const auto* files = answer.getProperty ("files", {}).getArray();
        if (files == nullptr || files->size() > 2000)
            return "bad_answer";

        out.clear();
        juce::StringArray seen;
        for (auto& f : *files)
        {
            Entry e;
            e.name   = safeRelativeName (f.getProperty ("name", {}).toString());
            e.size   = (juce::int64) (double) f.getProperty ("size", -1.0);
            e.sha256 = f.getProperty ("sha256", {}).toString().trim().toLowerCase();
            e.url    = fileUrlFor (f.getProperty ("url", {}).toString().trim(), origin);
            // One bad entry refuses the whole answer: a list that is half trusted is not trusted.
            if (e.name.isEmpty() || e.size < 0 || e.size > (juce::int64) 64 * 1024 * 1024 * 1024
                || ! isSha256Hex (e.sha256) || e.url.isEmpty() || seen.contains (e.name, true))
                return "bad_answer";
            seen.add (e.name);
            out.add (e);
        }
        return {};
    }

    // ---- the stamp: { product, version, complete, files: { name: { size, sha256, modified } } } ----
    static juce::var readStamp (const juce::File& folder)
    {
        auto v = juce::JSON::parse (folder.getChildFile (kStampName).loadFileAsString());
        if (! v.isObject())
            v = juce::var (new juce::DynamicObject());
        if (! v.getProperty ("files", {}).isObject())
            v.getDynamicObject()->setProperty ("files", juce::var (new juce::DynamicObject()));
        return v;
    }

    static void writeStamp (const juce::File& folder, const juce::var& stamp)
    {
        folder.getChildFile (kStampName).replaceWithText (juce::JSON::toString (stamp, false));
    }

    static void remember (juce::var& stamp, const Entry& e, const juce::File& f)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("size", (double) f.getSize());
        o->setProperty ("sha256", e.sha256);
        o->setProperty ("modified", (double) f.getLastModificationTime().toMilliseconds());
        stamp.getProperty ("files", {}).getDynamicObject()->setProperty (e.name, juce::var (o));
    }

    // Already in place? The stamp answers without reading the file when size and time are what it saw;
    // otherwise the file is hashed (and the stamp learns it).
    bool alreadyThere (const Entry& e, const juce::File& f, juce::var& stamp)
    {
        if (! f.existsAsFile() || f.getSize() != e.size)
            return false;
        const auto known = stamp.getProperty ("files", {}).getProperty (e.name, {});
        if (known.getProperty ("sha256", {}).toString().equalsIgnoreCase (e.sha256)
            && (juce::int64) (double) known.getProperty ("size", -1.0) == f.getSize()
            && (juce::int64) (double) known.getProperty ("modified", -1.0) == f.getLastModificationTime().toMilliseconds())
            return true;
        if (shouldStop())
            return false;
        juce::FileInputStream in (f);
        if (! in.openedOk() || ! juce::SHA256 (in).toHexString().equalsIgnoreCase (e.sha256))
            return false;
        remember (stamp, e, f);
        return true;
    }

    // One product: "" when everything the server lists is in place, else an error code ("cancelled" too).
    juce::String runJob (const Job& job, int& fetchedCount)
    {
        fetchedCount = 0;
        setLive (job.id, "checking", 0.0);
        changed (job.id);

        juce::String version;
        juce::Array<Entry> entries;
        if (const auto err = fetchList (job, job.origin, version, entries); err.isNotEmpty())
            return err;
        if (shouldStop())
            return "cancelled";

        const auto folder = folderFor (job.id);
        const auto dlDir  = folder.getChildFile (kDownloadDir);
        if (folder.createDirectory().failed() || dlDir.createDirectory().failed())
            return "write";

        auto stamp = readStamp (folder);
        stamp.getDynamicObject()->setProperty ("product", job.id);

        // What is missing or different. Hashing big files takes a moment: still "checking".
        juce::Array<Entry> toFetch;
        for (auto& e : entries)
        {
            if (shouldStop())
                return "cancelled";
            if (! alreadyThere (e, folder.getChildFile (e.name), stamp))
                toFetch.add (e);
        }

        if (toFetch.isEmpty())
        {
            stamp.getDynamicObject()->setProperty ("version", version);
            stamp.getDynamicObject()->setProperty ("complete", true);
            writeStamp (folder, stamp);
            dlDir.deleteRecursively();
            return {};
        }

        juce::int64 total = 0, have = 0;
        for (auto& e : toFetch)
        {
            total += e.size;
            const auto part = partFileFor (dlDir, e);
            if (part.existsAsFile() && part.getSize() <= e.size)
                have += part.getSize();
        }

        // Free space for what is still to come, plus a margin the system needs anyway.
        if (folder.getBytesFreeOnVolume() > 0 && folder.getBytesFreeOnVolume() < (total - have) + (juce::int64) 64 * 1024 * 1024)
            return "disk";

        stamp.getDynamicObject()->setProperty ("complete", false);
        writeStamp (folder, stamp);

        setLive (job.id, "downloading", total > 0 ? (double) have / (double) total : 0.0);
        changed (job.id);

        juce::int64 doneBefore = 0;   // bytes of the files already finished in this run
        int refreshes = 0;            // fresh links asked for (they expire after six hours)
        for (auto& e : toFetch)
        {
            const auto part   = partFileFor (dlDir, e);
            const auto target = folder.getChildFile (e.name);
            part.getParentDirectory().createDirectory();

            Outcome result = Outcome::retry;
            juce::String why;
            bool verifyFailedOnce = false;
            for (int attempt = 1; attempt <= 5 && ! shouldStop(); ++attempt)
            {
                result = fetchOne (job.id, e, part, doneBefore, total, why);

                if (result == Outcome::ok)
                {
                    // The whole file, and the right one: size first, then the hash (the stream closes before
                    // a bad file is deleted - Windows will not delete a file that is open).
                    bool good = false;
                    if (part.getSize() == e.size)
                    {
                        juce::FileInputStream in (part);
                        good = in.openedOk() && juce::SHA256 (in).toHexString().equalsIgnoreCase (e.sha256);
                    }
                    if (good)
                        break;
                    part.deleteFile();
                    why = "verify";
                    if (verifyFailedOnce) { result = Outcome::fatal; break; }
                    verifyFailedOnce = true;     // a corrupted transfer hashes differently each time: once more
                    result = Outcome::retry;
                }
                else if (result == Outcome::expired && refreshes < 3)
                {
                    // The signed link ran out (a slow line, a night in the tray): a fresh list, same files.
                    ++refreshes;
                    juce::String v2;
                    juce::Array<Entry> fresh;
                    if (fetchList (job, job.origin, v2, fresh).isEmpty())
                        for (auto& f : fresh)
                            if (f.name == e.name && f.sha256 == e.sha256)
                                e.url = f.url;
                    result = Outcome::retry;
                }
                else if (result == Outcome::restart)
                {
                    part.deleteFile();           // the server would not resume it: from the start
                    result = Outcome::retry;
                }

                if (result != Outcome::retry)
                    break;

                // A dropped line gets a moment before the next try, in short slices so a cancel lands at once.
                const int waitMs = 2000 * attempt;
                for (int waited = 0; waited < waitMs && ! shouldStop(); waited += 100)
                    juce::Thread::sleep (100);
            }

            if (shouldStop())
                return "cancelled";
            if (result != Outcome::ok)
                return why.isNotEmpty() ? why : juce::String ("offline");

            // Into place. A file the plug-in holds open (Windows) or an antivirus scanning the fresh one lets go
            // in a moment: a few tries, then a copy, as NetworkManager does with its installers.
            target.getParentDirectory().createDirectory();
            bool moved = false;
            for (int i = 0; i < 6 && ! moved; ++i)
            {
                if (i > 0) juce::Thread::sleep (500);
                moved = part.moveFileTo (target);
            }
            if (! moved && part.copyFileTo (target))
            {
                part.deleteFile();
                moved = true;
            }
            if (! moved)
                return "in_use";

            remember (stamp, e, target);
            writeStamp (folder, stamp);
            doneBefore += e.size;
            ++fetchedCount;
        }

        stamp.getDynamicObject()->setProperty ("version", version);
        stamp.getDynamicObject()->setProperty ("complete", true);
        writeStamp (folder, stamp);
        dlDir.deleteRecursively();
        return {};
    }

    static juce::File partFileFor (const juce::File& dlDir, const Entry& e)
    {
        return dlDir.getChildFile (e.name + ".part");
    }

    // Progress of the whole run, throttled to a few ticks a second.
    void tick (const juce::String& id, juce::int64 doneBefore, juce::int64 fileBytes, juce::int64 total)
    {
        const auto now = juce::Time::getMillisecondCounterHiRes();
        if (now - lastTick < 250.0)
            return;
        lastTick = now;
        const double p = total > 0 ? juce::jlimit (0.0, 1.0, (double) (doneBefore + fileBytes) / (double) total) : 0.0;
        {
            const juce::ScopedLock sl (lock);
            live[id] = { "downloading", p, {} };
        }
        post ([this, id, p] { if (onProgress) onProgress (id, p); });
    }

    // One transfer attempt into `part`, resuming what is there. ok = the server sent the rest of the file.
    Outcome fetchOne (const juce::String& id, const Entry& e, const juce::File& part,
                      juce::int64 doneBefore, juce::int64 total, juce::String& why)
    {
        why.clear();
        auto existing = part.existsAsFile() ? part.getSize() : (juce::int64) 0;
        if (existing > e.size)
        {
            part.deleteFile();
            existing = 0;
        }
        if (existing == e.size)
            return Outcome::ok;              // the whole file is already here: only the check is left

       #if JUCE_MAC
        // The same tool NetworkManager uses on the Mac: /usr/bin/curl, https only. -C - picks up after the
        // bytes already in the .part file.
        juce::StringArray args { "/usr/bin/curl", "-L", "-f", "--proto", "=https", "--silent", "--show-error",
                                 "--connect-timeout", "20", "-C", "-", "-o", part.getFullPathName(), e.url };
        juce::ChildProcess curl;
        if (! curl.start (args, juce::ChildProcess::wantStdErr))
        {
            why = "offline";
            return Outcome::retry;
        }
        while (curl.isRunning())
        {
            if (shouldStop())
            {
                curl.kill();
                return Outcome::cancelled;
            }
            tick (id, doneBefore, part.existsAsFile() ? part.getSize() : 0, total);
            juce::Thread::sleep (100);
        }
        const auto err  = curl.readAllProcessOutput().trim();
        const auto code = (int) curl.getExitCode();
        if (code == 0)
            return Outcome::ok;
        if (code == 33)                       // the server does not do ranges: from the start
            return Outcome::restart;
        if (code == 22)
        {
            const int http = err.fromLastOccurrenceOf ("returned error:", false, true).trim()
                                .upToFirstOccurrenceOf (" ", false, false).getIntValue();
            if (http == 416) return Outcome::restart;
            if (http == 401 || http == 403 || http == 404 || http == 410) { why = "expired"; return Outcome::expired; }
            why = "server";
            return http >= 500 ? Outcome::retry : Outcome::fatal;
        }
        if (code == 23)                       // curl could not write: the disk
        {
            why = "write";
            return Outcome::fatal;
        }
        why = "offline";
        return Outcome::retry;
       #else
        int statusCode = 0;
        juce::StringPairArray responseHeaders;
        auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                           .withConnectionTimeoutMs (20000)
                           .withNumRedirectsToFollow (3)
                           .withStatusCode (&statusCode)
                           .withResponseHeaders (&responseHeaders)
                           .withExtraHeaders (existing > 0 ? "Range: bytes=" + juce::String (existing) + "-" : juce::String());
        auto stream = juce::URL (e.url).createInputStream (options);

        if (shouldStop())
            return Outcome::cancelled;
        if (statusCode == 416)
            return Outcome::restart;
        if (statusCode == 401 || statusCode == 403 || statusCode == 404 || statusCode == 410)
        {
            why = "expired";
            return Outcome::expired;
        }
        if (stream == nullptr || statusCode >= 500 || statusCode == 0)
        {
            why = statusCode >= 500 ? "server" : "offline";
            return Outcome::retry;
        }
        if (statusCode != 200 && statusCode != 206)
        {
            why = "server";
            return Outcome::fatal;
        }

        // 206 = the rest after what we have; 200 = the whole file again (the server ignored the Range).
        // A 206 that starts anywhere but at our end would stitch the wrong bytes together: from the start.
        if (statusCode == 206)
        {
            const auto range = responseHeaders["Content-Range"].trim();
            if (existing == 0 || (range.isNotEmpty() && ! range.startsWithIgnoreCase ("bytes " + juce::String (existing) + "-")))
                return Outcome::restart;
        }
        if (statusCode == 200 && existing > 0)
        {
            part.deleteFile();
            existing = 0;
        }

        juce::int64 got = existing;
        bool writeFailed = false;
        {
            juce::FileOutputStream out (part);         // JUCE opens an existing file at its end: an append
            if (! out.openedOk())
            {
                why = "write";
                return Outcome::fatal;
            }
            if (existing == 0)
            {
                out.setPosition (0);
                out.truncate();
            }

            constexpr int bufferSize = 65536;
            juce::HeapBlock<char> buffer (bufferSize);
            while (! shouldStop() && got < e.size)
            {
                // Never past the size the list names: more would only fail the check below.
                const auto n = stream->read (buffer, (int) juce::jmin ((juce::int64) bufferSize, e.size - got));
                if (n <= 0)
                    break;
                if (! out.write (buffer, (size_t) n))
                {
                    writeFailed = true;
                    break;
                }
                got += n;
                tick (id, doneBefore, got, total);
            }
            out.flush();
            writeFailed = writeFailed || out.getStatus().failed();
        }

        if (shouldStop())
            return Outcome::cancelled;
        if (writeFailed)
        {
            why = "write";
            return Outcome::fatal;
        }
        if (got < e.size)
        {
            why = "offline";                  // the line dropped: the .part stays and the next try resumes
            return Outcome::retry;
        }
        return Outcome::ok;
       #endif
    }

    // ---- plumbing ----
    void changed (const juce::String& id)
    {
        post ([this, id] { if (onStateChanged) onStateChanged (id); });
    }

    void post (std::function<void()> fn)
    {
        juce::MessageManager::callAsync ([flag = alive, fn = std::move (fn)]
        {
            if (flag->load())
                fn();
        });
    }

    mutable juce::CriticalSection lock;
    juce::Array<Job>              queue;
    juce::String                  currentId;
    std::map<juce::String, Status> live;
    std::atomic<bool>             cancelCurrent { false };
    juce::WaitableEvent           wake;
    double                        lastTick = 0.0;    // worker thread only
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>> (true);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LibrarySync)
};
