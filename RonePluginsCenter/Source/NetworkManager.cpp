#include "NetworkManager.h"
#include "AutoStart.h"
#include "../../Shared/RemoteLicenseGate.h"
#include "../../Shared/RoneCrashReporter.h"

NetworkManager::NetworkManager()
{
    manifestWorker.startThread();
    downloadWorker.startThread();
}

NetworkManager::~NetworkManager()
{
    alive->store (false);

    cancelCurrent = true;
    manifestWorker.signalThreadShouldExit();
    downloadWorker.signalThreadShouldExit();
    manifestWorker.wake.signal();
    downloadWorker.wake.signal();
    manifestWorker.stopThread (5000);
    downloadWorker.stopThread (5000);
}

void NetworkManager::post (std::function<void()> fn)
{
    juce::MessageManager::callAsync ([flag = alive, fn = std::move (fn)]
    {
        if (flag->load())
            fn();
    });
}

juce::File NetworkManager::getDownloadDir()
{
    return juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("RONE_Downloads");
}

juce::File NetworkManager::installerFileFor (const juce::String& pluginId, const juce::String& url)
{
    // pluginId comes from the remote manifest — never let it shape a path
    const auto safeId = juce::File::createLegalFileName (pluginId);
   #if JUCE_MAC
    // Support #107: the Center's own update comes as a zip (when the catalog has one and
    // this Center may replace itself) or as the disk image - the name says which, and
    // applyCenterUpdate reads it.
    if (pluginId == "__center__")
        return getDownloadDir().getChildFile (safeId + (url.upToFirstOccurrenceOf ("?", false, false).endsWithIgnoreCase (".zip")
                                                            ? "_Installer.zip" : "_Installer.dmg"));
    return getDownloadDir().getChildFile (safeId + "_Installer.pkg");
   #else
    // The Center itself, not its installer (CenterHome.h): the name says which one it is,
    // and applyCenterUpdate reads it. CI names the file RONE_Plugins_Center_App-<run>.exe.
    if (pluginId == "__center__" && url.fromLastOccurrenceOf ("/", false, false).contains ("_App"))
        return getDownloadDir().getChildFile (safeId + "_App.exe");
    return getDownloadDir().getChildFile (safeId + "_Installer.exe");
   #endif
}

juce::File NetworkManager::getManifestCacheFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("RonePluginsCenter").getChildFile ("manifest-cache.json");
}

// ============================================================================
// Manifest
// ============================================================================

void NetworkManager::fetchManifest (bool freshFromOrigin)
{
    {
        const juce::ScopedLock sl (requestLock);
        manifestRequested = true;
        manifestFromOrigin = manifestFromOrigin || freshFromOrigin;
    }
    manifestWorker.wake.signal();
}

void NetworkManager::ManifestWorker::run()
{
    while (! threadShouldExit())
    {
        bool origin = false, requested = false;
        {
            const juce::ScopedLock sl (owner.requestLock);
            requested = owner.manifestRequested;
            origin = owner.manifestFromOrigin;
            owner.manifestRequested = false;
            owner.manifestFromOrigin = false;
        }

        if (requested)
            owner.fetchOnce (origin);
        else
            wake.wait (-1);
    }
}

void NetworkManager::fetchOnce (bool fromOrigin)
{
    // raw.githubusercontent serves this with Cache-Control: max-age=300 through a
    // CDN, so for up to five minutes after a release a POP can still hand out the
    // PREVIOUS manifest. The installers, meanwhile, live behind moving "-latest"
    // release tags and change the instant CI publishes. Stale hash + fresh file =
    // "file integrity check failed (SHA256 mismatch)" for anyone who presses
    // Update in that window.
    //
    // A "?t=<now>" query string does NOT get past that cache: the CDN keys on
    // the path alone, and a never-seen query string still came back X-Cache:
    // HIT (measured 2026-09-11, when the Analyzer update looped on it). The
    // cached copy is fine for browsing; when a hash has just failed, the file
    // is read from origin through the API instead, which is never cached but
    // is rate-limited - so only then.
    juce::URL url (fromOrigin ? juce::String (VERSIONS_JSON_ORIGIN_URL) : juce::String (VERSIONS_JSON_URL));

    // The API hands back the file itself only when asked for it this way; its
    // default is a JSON envelope with the content in base64.
    const auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                             .withConnectionTimeoutMs (10000)
                             .withNumRedirectsToFollow (5)
                             .withExtraHeaders (fromOrigin ? "Accept: application/vnd.github.raw\r\n"
                                                             "X-GitHub-Api-Version: 2022-11-28\r\n"
                                                           : "");

    // A build run from a source tree (never the installed copy) can read a local
    // catalog instead: RONE_CENTER_TEST_MANIFEST=<full path of a versions.json>.
    // How a new manifest entry is tried before it reaches main, where a push is a
    // release (the "apps" entry, 29.10.2026). Never written to the cache.
    juce::String body;
    const auto testManifest = AutoStart::isInstalledCopy() ? juce::String()
                            : juce::SystemStats::getEnvironmentVariable ("RONE_CENTER_TEST_MANIFEST", {});
    const bool fromTestFile = juce::File::isAbsolutePath (testManifest) && juce::File (testManifest).existsAsFile();
    if (fromTestFile)
        body = juce::File (testManifest).loadFileAsString();
    else if (auto stream = url.createInputStream (options))
        body = stream->readEntireStreamAsString();

    if (manifestWorker.threadShouldExit())
        return;

    // A real manifest has a "plugins" array. A captive portal's HTML page, an
    // API rate-limit message (valid JSON!) and an empty body all do not - and
    // none of them may reach the licence mode or the cache.
    const auto root = juce::JSON::parse (body);
    const bool isManifest = root.isObject() && root.getProperty ("plugins", {}).isArray();
    auto plugins = isManifest ? parseManifest (body) : juce::Array<PluginInfo>();

    if (! plugins.isEmpty())
    {
        // Propagate the remote kill-switch (license_mode) to the shared cache
        // file every RONE plugin reads, and every product's version for the
        // plugins' own "version X is available" bar (Shared/RoneUpdatePrompt.h).
        RemoteLicenseGate::writeMode (root.getProperty ("license_mode", "enforced").toString(),
                                      root.getProperty ("license_message", "").toString(),
                                      root.getProperty ("signed_licences", "").toString());
        RemoteLicenseGate::writeLatestVersions (root);
        captureManifestWide (root);

        if (! fromTestFile)
        {
            auto cache = getManifestCacheFile();
            cache.getParentDirectory().createDirectory();
            cache.replaceWithText (body);
        }

        lastSuccessMs = juce::Time::currentTimeMillis();
        post ([this, plugins] { listeners.call (&Listener::onManifestReady, plugins, false); });
        return;
    }

    // The origin read exists to verify a download: a cached catalog proves nothing there.
    if (fromOrigin)
    {
        post ([this] { listeners.call (&Listener::onManifestError,
                                       juce::String ("Could not read a fresh manifest from the update server.")); });
        return;
    }

    // Offline (or a portal in the way): the last manifest that did arrive.
    const auto cache = getManifestCacheFile();
    if (cache.existsAsFile())
    {
        const auto cachedBody = cache.loadFileAsString();
        auto cached = parseManifest (cachedBody);
        if (! cached.isEmpty())
        {
            captureManifestWide (juce::JSON::parse (cachedBody));
            post ([this, cached] { listeners.call (&Listener::onManifestReady, cached, true); });
            return;
        }
    }

    post ([this] { listeners.call (&Listener::onManifestError,
                                   juce::String ("Could not reach the update server.")); });
}

void NetworkManager::captureManifestWide (const juce::var& root)
{
    const auto ci = root.getProperty ("center_installer", {});

    auto* x = new juce::DynamicObject();
    x->setProperty ("tips", root.getProperty ("tips", juce::var (juce::Array<juce::var>())));

    const juce::ScopedLock sl (centerInfoLock);
    centerInfo.version   = ci.getProperty ("version",    {}).toString();
    centerInfo.url       = ci.getProperty ("url",        {}).toString();
    centerInfo.sha256    = ci.getProperty ("sha256",     {}).toString();
    centerInfo.urlMac    = ci.getProperty ("url_mac",    {}).toString();
    centerInfo.sha256Mac = ci.getProperty ("sha256_mac", {}).toString();
    centerInfo.urlMacZip    = ci.getProperty ("url_mac_zip",    {}).toString();   // support #107
    centerInfo.sha256MacZip = ci.getProperty ("sha256_mac_zip", {}).toString();
    centerInfo.urlWinApp    = ci.getProperty ("url_win_app",    {}).toString();   // CenterHome.h
    centerInfo.sha256WinApp = ci.getProperty ("sha256_win_app", {}).toString();
    extras = juce::var (x);
}

// ============================================================================
// Downloads
// ============================================================================

juce::String NetworkManager::untrustedInstallerUrlReason (const juce::String& url, bool allowDevFile)
{
    if (! url.startsWithIgnoreCase ("https://"))
        return "not https";

    const auto rest      = url.substring (8);
    const auto authority = rest.upToFirstOccurrenceOf ("/", false, false);
    auto path            = rest.containsChar ('/') ? rest.fromFirstOccurrenceOf ("/", true, false) : juce::String();
    const auto query     = path.fromFirstOccurrenceOf ("?", false, false);
    path = path.upToFirstOccurrenceOf ("?", false, false);

    if (url.containsChar ('#'))
        return "a fragment";
    if (authority.containsAnyOf ("@:\\") || authority.isEmpty())
        return "user info, a port or a backslash in the host";
    if (path.containsChar ('\\') || path.contains ("..") || path.containsIgnoreCase ("%2e")
        || path.containsIgnoreCase ("%2f") || path.containsIgnoreCase ("%5c"))
        return "a dot segment or an encoded separator in the path";

    const auto host = authority.toLowerCase();
    if (host == "github.com")
    {
        const juce::String prefix ("/liranidan2000-max/rone-plugins/releases/download/");
        const auto tail = path.startsWith (prefix) ? path.substring (prefix.length()) : juce::String();
        const auto tag  = tail.upToFirstOccurrenceOf ("/", false, false);
        const auto file = tail.fromFirstOccurrenceOf ("/", false, false);
        const char* const safe = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.-";
        if (tag.isEmpty() || file.isEmpty() || query.isNotEmpty() || ! tag.containsOnly (safe) || ! file.containsOnly (safe))
            return "not a release asset of liranidan2000-max/rone-plugins";
        return {};
    }

    if (allowDevFile && host == "roneaudio.com" && path == "/api/v1/app/dev-file")
        return {};

    return "the host " + host + " is not one the Center downloads from";
}

void NetworkManager::downloadInstaller (const juce::String& pluginId,
                                         const juce::String& url,
                                         const juce::String& sha256,
                                         const juce::String& version,
                                         bool prefetch,
                                         bool isDev)
{
    {
        const juce::ScopedLock sl (queueLock);

        if (currentJobId == pluginId)
        {
            if (! prefetch) currentIsPrefetch = false;   // the user wants it now: it installs when done
            return;
        }

        for (auto& j : downloadQueue)
            if (j.pluginId == pluginId)
            {
                if (! prefetch) j.prefetch = false;
                return;
            }

        DownloadJob job { pluginId, url, sha256, version, prefetch, isDev };

        // What the user asked for goes before what the Center fetches on its own.
        if (prefetch)
            downloadQueue.add (job);
        else
        {
            int at = 0;
            while (at < downloadQueue.size() && ! downloadQueue.getReference (at).prefetch)
                ++at;
            downloadQueue.insert (at, job);
        }
    }

    downloadWorker.wake.signal();
}

void NetworkManager::cancelDownload (const juce::String& pluginId)
{
    const juce::ScopedLock sl (queueLock);
    for (int i = downloadQueue.size(); --i >= 0;)
        if (downloadQueue.getReference (i).pluginId == pluginId)
            downloadQueue.remove (i);

    if (currentJobId == pluginId)
        cancelCurrent = true;
}

void NetworkManager::cancelAllDownloads()
{
    const juce::ScopedLock sl (queueLock);
    downloadQueue.clear();
    if (currentJobId.isNotEmpty())
        cancelCurrent = true;
}

bool NetworkManager::isDownloadQueued (const juce::String& pluginId) const
{
    const juce::ScopedLock sl (queueLock);
    if (currentJobId == pluginId)
        return true;
    for (auto& j : downloadQueue)
        if (j.pluginId == pluginId)
            return true;
    return false;
}

bool NetworkManager::isPrefetch (const juce::String& pluginId) const
{
    const juce::ScopedLock sl (queueLock);
    if (currentJobId == pluginId)
        return currentIsPrefetch;
    for (auto& j : downloadQueue)
        if (j.pluginId == pluginId)
            return j.prefetch;
    return false;
}

void NetworkManager::promoteToInstall (const juce::String& pluginId)
{
    const juce::ScopedLock sl (queueLock);
    if (currentJobId == pluginId)
        currentIsPrefetch = false;
    for (auto& j : downloadQueue)
        if (j.pluginId == pluginId)
            j.prefetch = false;
}

bool NetworkManager::hasPendingDownloads() const
{
    const juce::ScopedLock sl (queueLock);
    // A background pre-download alone does not hold a batch back.
    if (currentJobId.isNotEmpty() && ! currentIsPrefetch)
        return true;
    for (auto& j : downloadQueue)
        if (! j.prefetch)
            return true;
    return false;
}

bool NetworkManager::shouldAbortDownload() const
{
    return downloadWorker.threadShouldExit() || cancelCurrent.load();
}

void NetworkManager::DownloadWorker::run()
{
    while (! threadShouldExit())
    {
        DownloadJob job;
        bool haveJob = false;
        {
            const juce::ScopedLock sl (owner.queueLock);
            if (! owner.downloadQueue.isEmpty())
            {
                job = owner.downloadQueue.removeAndReturn (0);
                owner.currentJobId = job.pluginId;
                owner.currentIsPrefetch = job.prefetch;
                owner.cancelCurrent = false;
                haveJob = true;
            }
        }

        if (! haveJob)
        {
            wake.wait (-1);
            continue;
        }

        owner.runDownloadJob (job);

        const juce::ScopedLock sl (owner.queueLock);
        owner.currentJobId.clear();
        owner.currentIsPrefetch = false;
    }
}

// ============================================================================
// Single download job (the download thread)
// ============================================================================

namespace
{
    // A real installer is megabytes. Anything under this is an HTML error page
    // (GitHub serves small 404 pages for missing/private release assets).
    constexpr juce::int64 MIN_INSTALLER_SIZE = 1024 * 1024; // 1 MB

    // Most failures reported from the field are a dropped connection, not a bad
    // link, so any attempt that could plausibly succeed next time is retried.
    constexpr int downloadAttempts = 3;
    constexpr int retryBackoffMs   = 1500;

    // 2.1.26: a 5xx from the download server (GitHub's edge returned 504 to four
    // machines inside eight minutes on 5.11, issue #82) is a blip that outlasts
    // 1.5 + 3 s. One more attempt and longer waits - but bounded: this worker is
    // the ONE download thread, and a plugin stuck here would hold every other
    // download, prefetch and the Center's own update behind it. The long wait (two
    // minutes) is MainComponent's, on the message thread, once per plugin.
    constexpr int busyAttempts = 4;
    constexpr int busyBackoffMs[] = { 2000, 5000, 10000 };

    // 404/410 = the file is gone or the link is wrong; 5xx = the server, not the
    // link; anything else = the request was refused.
    juce::String httpFailureText (int statusCode)
    {
        if (statusCode >= 500)
            return "Download failed - the download server is busy right now (HTTP " + juce::String (statusCode)
                 + "). Nothing is wrong with your computer or the installer; try again in a few minutes.";
        if (statusCode == 404 || statusCode == 410)
            return "Download failed - the server returned HTTP " + juce::String (statusCode)
                 + ". This installer may have been moved or removed.";
        return "Download failed - the server rejected the request (HTTP " + juce::String (statusCode) + ").";
    }

    juce::String describeSize (juce::int64 bytes)
    {
        if (bytes < 1024 * 1024)
            return juce::String (bytes / 1024) + " KB";

        return juce::String (bytes / (1024.0 * 1024.0), 1) + " MB";
    }

    // A verified file is kept for its version (background pre-downloads): its
    // hash is remembered beside it so the next run knows whether it is still good.
    juce::File hashStampFor (const juce::File& f) { return f.withFileExtension (f.getFileExtension() + ".sha256"); }
}

void NetworkManager::runDownloadJob (const DownloadJob& job)
{
    const auto dirMade  = getDownloadDir().createDirectory();
    const auto tempFile = installerFileFor (job.pluginId, job.url);
    const auto partFile = tempFile.withFileExtension (tempFile.getFileExtension() + ".part");

    post ([this, id = job.pluginId] { listeners.call (&Listener::onDownloadStarted, id); });

    bool         success = false;
    bool         cancelled = false;
    juce::String errorMsg;

    // Audit R202: a download folder that cannot be made is said as that, with the
    // folder and the reason - it used to surface as a bare temp-file failure.
    if (dirMade.failed())
        errorMsg = "Could not create temp file for download in " + getDownloadDir().getFullPathName()
                 + " (" + dirMade.getErrorMessage().trim() + "). Check antivirus and free disk space,"
                   " or download the installer from roneaudio.com/account.";

    // Audit R027, stage 1: a link the Center does not expect is reported, and - in
    // this release - still downloaded (it is hashed against the manifest as always).
    // Stage 2 refuses it. The query (a signed dev link) never goes into the report.
    if (const auto why = untrustedInstallerUrlReason (job.url, job.dev); why.isNotEmpty())
        RoneCrashReporter::reportError ("RONE Plugins Center", JUCE_APPLICATION_VERSION_STRING, "Center", "CENTER_URL",
                                        "Unexpected installer link for " + job.pluginId + " (" + why + "): "
                                            + job.url.upToFirstOccurrenceOf ("?", false, false));

    // Already here and already verified (a background pre-download, or the same
    // file a cancelled install left): no second transfer.
    if (tempFile.existsAsFile() && hashStampFor (tempFile).loadFileAsString().trim().equalsIgnoreCase (job.sha256)
        && job.sha256.isNotEmpty())
    {
        juce::FileInputStream fis (tempFile);
        success = fis.openedOk() && juce::SHA256 (fis).toHexString().equalsIgnoreCase (job.sha256);
    }

    for (int attempt = 1; ! success && dirMade.wasOk(); ++attempt)
    {
        if (shouldAbortDownload())
            break;

        bool retryable = false;
        int httpStatus = 0;
        success = attemptDownload (job, partFile, errorMsg, retryable, httpStatus);

        // A busy server gets one attempt more and longer waits (see busyAttempts).
        const bool serverBusy = httpStatus >= 500;
        if (success || ! retryable || attempt >= (serverBusy ? busyAttempts : downloadAttempts))
            break;

        // Back off before trying again, in short slices so a cancel still lands quickly.
        const int backoff = serverBusy ? busyBackoffMs[juce::jmin (attempt - 1, juce::numElementsInArray (busyBackoffMs) - 1)]
                                       : retryBackoffMs * attempt;
        for (int waited = 0; waited < backoff && ! shouldAbortDownload(); waited += 100)
            juce::Thread::sleep (100);
    }

    if (! success && shouldAbortDownload())
    {
        cancelled = true;
        errorMsg = "Download cancelled.";
    }

    if (success && partFile.existsAsFile())
    {
        // Support #19 (fix round 15, 26.11.2026): the move from .part to the final
        // name failed on two computers (2.1.9, 2.1.51) with nothing more to go on.
        // An antivirus scanning the fresh .part holds it for a moment, so the move is
        // tried a few times, then a copy (which only needs to READ the .part) before
        // giving up - and the report says which of the usual causes it was.
        bool saved = false;
        for (int attempt = 0; attempt < 6 && ! saved && ! shouldAbortDownload(); ++attempt)
        {
            if (attempt > 0)
                juce::Thread::sleep (500);
            tempFile.deleteFile();
            hashStampFor (tempFile).deleteFile();
            saved = partFile.moveFileTo (tempFile);
        }
        if (! saved && partFile.existsAsFile() && ! tempFile.existsAsFile())
            saved = partFile.copyFileTo (tempFile);

        if (saved)
            hashStampFor (tempFile).replaceWithText (job.sha256.toLowerCase());
        else
        {
            success = false;
            juce::String why;
            if (tempFile.existsAsFile())
                why = "an older installer under that name is in use and could not be replaced";
            else if (! partFile.existsAsFile())
                why = "the downloaded file was taken away before it could be saved, often by an antivirus";
            else if (getDownloadDir().getBytesFreeOnVolume() < partFile.getSize() + 1024 * 1024)
                why = "the disk is full";
            else
                why = "the downloaded file is locked, often by an antivirus";
            errorMsg = "Download failed - the file could not be saved (" + why + "). Check that antivirus is not blocking RONE installers.";
        }
    }

    partFile.deleteFile();
    if (! success)
    {
        tempFile.deleteFile();
        hashStampFor (tempFile).deleteFile();
    }

    if (downloadWorker.threadShouldExit())
        return;

    post ([this, pid = job.pluginId, file = success ? tempFile : juce::File(), success, cancelled, err = errorMsg,
           sha = job.sha256, version = job.version]
    {
        listeners.call (&Listener::onDownloadComplete, pid, file, success, cancelled, err, sha, version);
    });
}

//==============================================================================
/** One transfer attempt. Returns true when tempFile holds a verified installer.
    On failure `errorMessage` explains what went wrong and `retryable` says
    whether trying again could plausibly help (a dropped or throttled connection)
    as opposed to a genuinely wrong link or a bad asset.
*/
bool NetworkManager::attemptDownload (const DownloadJob& job,
                                      const juce::File& tempFile,
                                      juce::String& errorMessage,
                                      bool& retryable,
                                      int& httpStatus)
{
    retryable = false;
    httpStatus = 0;
    errorMessage.clear();

    if (tempFile.existsAsFile())
        tempFile.deleteFile();

    // Only https: the manifest is fetched over TLS, and so is everything it points at.
    if (! job.url.startsWithIgnoreCase ("https://"))
    {
        errorMessage = "Download refused - the download link is not a secure (https) address.";
        return false;
    }

    juce::int64 totalBytes = 0;   // Content-Length; 0 when the server will not say
    juce::int64 downloaded = 0;

#if JUCE_MAC
    // On macOS, juce::URL with JUCE_USE_CURL=0 (CFNetwork) does not reliably
    // follow GitHub's cross-domain 302 redirect from github.com to the signed
    // release-assets.githubusercontent.com URL. Shell out to /usr/bin/curl
    // (preinstalled on every macOS) which handles redirects correctly.
    // HEAD request to learn the final Content-Length for progress reporting.
    {
        juce::ChildProcess head;
        juce::StringArray headArgs { "/usr/bin/curl", "-sIL", "--proto", "=https", job.url };
        if (head.start (headArgs))
        {
            auto headers = head.readAllProcessOutput();
            head.waitForProcessToFinish (5000);
            for (auto& line : juce::StringArray::fromLines (headers))
            {
                auto trimmed = line.trim();
                if (trimmed.startsWithIgnoreCase ("content-length:"))
                    totalBytes = trimmed.fromFirstOccurrenceOf (":", false, true)
                                         .trim().getLargeIntValue();
            }
        }
    }

    juce::StringArray dlArgs { "/usr/bin/curl",
                               "-L",                  // follow redirects
                               "-f",                  // fail on HTTP error
                               "--proto", "=https",   // never anything but https, redirects included
                               "--silent",
                               "--show-error",
                               "-o", tempFile.getFullPathName(),
                               job.url };

    juce::ChildProcess curl;
    if (! curl.start (dlArgs, juce::ChildProcess::wantStdErr))
    {
        errorMessage = "Failed to start download process.";
        return false;
    }

    auto lastProgressTime = juce::Time::getMillisecondCounterHiRes();
    while (curl.isRunning())
    {
        if (shouldAbortDownload())
        {
            curl.kill();
            tempFile.deleteFile();
            errorMessage = "Download cancelled.";
            return false;
        }

        if (totalBytes > 0 && tempFile.existsAsFile())
        {
            auto now = juce::Time::getMillisecondCounterHiRes();
            if (now - lastProgressTime >= 100.0)
            {
                lastProgressTime = now;
                double progress = juce::jlimit (0.0, 1.0,
                                    (double) tempFile.getSize() / (double) totalBytes);
                post ([this, pid = job.pluginId, progress]
                {
                    listeners.call (&Listener::onDownloadProgress, pid, progress);
                });
            }
        }

        juce::Thread::sleep (50);
    }

    auto curlStderr = curl.readAllProcessOutput();
    auto exitCode   = curl.getExitCode();

    if (exitCode != 0)
    {
        tempFile.deleteFile();
        auto detail = curlStderr.trim();

        // curl exit 22 is "-f" firing on an HTTP >= 400. Its stderr names the
        // status ("curl: (22) The requested URL returned error: 504"): a 5xx is the
        // server, not the link, and worth another go (2.1.26, issue #82); 404/410
        // means the asset is gone and retrying will not change that. Everything
        // else here is a transport failure worth another go.
        if (exitCode == 22)
        {
            httpStatus = detail.fromLastOccurrenceOf ("returned error:", false, true).trim()
                               .upToFirstOccurrenceOf (" ", false, false).getIntValue();
            retryable = httpStatus >= 500;
            errorMessage = httpStatus >= 400 ? httpFailureText (httpStatus)
                                             : juce::String ("Download failed - the server rejected the request. "
                                                             "This installer may have been moved or removed.");
            return false;
        }

        retryable = true;
        errorMessage = juce::String ("Download interrupted - ")
                     + (detail.isNotEmpty() ? detail : juce::String ("the connection dropped."))
                     + " Check your internet connection and try again.";
        return false;
    }

    downloaded = tempFile.existsAsFile() ? tempFile.getSize() : 0;
#else
    int statusCode = 0;

    juce::URL url (job.url);
    auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                       .withConnectionTimeoutMs (15000)
                       .withNumRedirectsToFollow (5)
                       .withStatusCode (&statusCode);

    auto stream = url.createInputStream (options);

    if (shouldAbortDownload())
    {
        errorMessage = "Download cancelled.";
        return false;
    }

    if (stream == nullptr)
    {
        // No stream at all: either we never reached the server, or the backend
        // refused to hand us the body of an error response.
        if (statusCode >= 400)
        {
            httpStatus = statusCode;
            errorMessage = httpFailureText (statusCode);
            retryable = (statusCode >= 500);
        }
        else
        {
            errorMessage = "Could not reach the download server. "
                           "Check your internet connection and try again.";
            retryable = true;
        }

        return false;
    }

    // An HTTP error still carries a body (GitHub's 404 page), and writing that
    // to disk is exactly how a "corrupt 0 KB installer" used to be born.
    if (statusCode != 0 && (statusCode < 200 || statusCode >= 300))
    {
        httpStatus = statusCode;
        errorMessage = httpFailureText (statusCode);
        retryable = (statusCode >= 500);
        return false;
    }

    totalBytes = juce::jmax ((juce::int64) 0, stream->getTotalLength());

    bool writeFailed = false;
    juce::String writeError;
    {
        juce::FileOutputStream output (tempFile);
        if (! output.openedOk())
        {
            // Audit R202: where, and what Windows said - and one more try, since an
            // antivirus scan or a sync tool holding the old .part lets go in seconds.
            errorMessage = "Could not create temp file for download in " + tempFile.getParentDirectory().getFullPathName()
                         + " (" + output.getStatus().getErrorMessage().trim() + "). Check antivirus and free disk space,"
                           " or download the installer from roneaudio.com/account.";
            retryable = true;
            return false;
        }

        constexpr int bufferSize = 32768;
        juce::HeapBlock<char> buffer (bufferSize);
        auto lastProgressTime = juce::Time::getMillisecondCounterHiRes();

        while (! shouldAbortDownload())
        {
            auto bytesRead = stream->read (buffer, bufferSize);
            if (bytesRead <= 0)
                break;

            // Audit R284: a write that fails (a full disk) used to go unnoticed, and
            // the short file was then reported as a SHA256 mismatch - which made the
            // Center re-read the manifest and file a false error report.
            if (! output.write (buffer, (size_t) bytesRead))
            {
                writeFailed = true;
                break;
            }
            downloaded += bytesRead;

            if (totalBytes > 0)
            {
                auto now = juce::Time::getMillisecondCounterHiRes();
                // Throttle progress events to ~10/sec to avoid flooding the message queue
                if (now - lastProgressTime >= 100.0 || downloaded >= totalBytes)
                {
                    lastProgressTime = now;
                    double progress = juce::jlimit (0.0, 1.0, (double) downloaded / (double) totalBytes);
                    post ([this, pid = job.pluginId, progress]
                    {
                        listeners.call (&Listener::onDownloadProgress, pid, progress);
                    });
                }
            }
        }

        output.flush();
        writeFailed = writeFailed || output.getStatus().failed();
        if (writeFailed)
            writeError = output.getStatus().getErrorMessage().trim();
    }

    if (shouldAbortDownload())
    {
        tempFile.deleteFile();
        errorMessage = "Download cancelled.";
        return false;
    }

    if (writeFailed)
    {
        tempFile.deleteFile();
        errorMessage = "Download failed - could not write to " + tempFile.getParentDirectory().getFullPathName()
                     + (writeError.isNotEmpty() ? " (" + writeError + ")" : juce::String())
                     + ". Free some disk space or check antivirus.";
        retryable = false;
        return false;
    }
#endif

    // --- Did we actually receive everything the server promised? ------------
    // read() returning 0 means "no more bytes", which a dropped connection
    // looks exactly like. Without this the truncated file sails on to the size
    // and SHA checks and gets reported as a corrupt or tampered installer.
    if (totalBytes > 0 && downloaded < totalBytes)
    {
        tempFile.deleteFile();
        retryable    = true;
        errorMessage = "Download interrupted - only " + describeSize (downloaded)
                     + " of " + describeSize (totalBytes)
                     + " arrived. Check your internet connection and try again.";
        return false;
    }

    if (! tempFile.existsAsFile())
    {
        // The bytes went somewhere and the file is gone: on Windows this is
        // usually antivirus quarantining an unsigned installer mid-write.
        retryable    = true;
        errorMessage = "Download failed - the file was not saved. "
                       "Check that antivirus is not blocking RONE installers.";
        return false;
    }

    const auto fileSize = tempFile.getSize();

    if (fileSize < MIN_INSTALLER_SIZE)
    {
        tempFile.deleteFile();

        // A complete-but-tiny response is an error page, not a transfer fault;
        // only retry when the server never told us how big the file should be.
        retryable    = (totalBytes <= 0);
        errorMessage = "Download failed - the server sent " + describeSize (fileSize)
                     + " instead of an installer. The download link may be invalid.";
        return false;
    }

    // SHA256 verification.
    //
    // This is the gate that decides whether a file downloaded off the internet
    // is about to be EXECUTED on a customer's machine, so every way past it has
    // to be a deliberate pass. An entry without a hash is exactly the case the
    // manifest writes when a build leg did not run, which is when an unverified
    // binary is MOST likely to be the wrong one. Refusing costs a customer one
    // retry; the other way costs them whatever the file turns out to be. (The
    // file is hashed once more right before it runs - InstallBatcher.)
    if (job.sha256.isEmpty())
    {
        tempFile.deleteFile();
        retryable    = false;      // nothing about retrying produces a hash
        errorMessage = "Download refused - this release has no integrity hash to check it against. "
                       "Try again once the release finishes publishing.";
        return false;
    }

    juce::FileInputStream fis (tempFile);
    if (! fis.openedOk())
    {
        tempFile.deleteFile();
        // Usually anti-virus holding the fresh file open; the next attempt
        // often gets it.
        retryable    = true;
        errorMessage = "Download failed - the file could not be read back to verify it.";
        return false;
    }

    juce::SHA256 hash (fis);
    const auto computed = hash.toHexString();

    if (computed.compareIgnoreCase (job.sha256) != 0)
    {
        DBG ("[Download] SHA256 mismatch! Expected: " + job.sha256 + " Got: " + computed);

        tempFile.deleteFile();
        // A silently corrupted transfer hashes differently every time, so one
        // more attempt is worth it before blaming the release.
        retryable    = true;
        errorMessage = "Download failed - file integrity check failed (SHA256 mismatch).";
        return false;
    }

    DBG ("[Download] SHA256 verified OK: " + computed);
    return true;
}

// ============================================================================
// JSON parsing
// ============================================================================

static juce::StringArray stringList (const juce::var& v)
{
    juce::StringArray out;
    if (auto* arr = v.getArray())
        for (auto& x : *arr)
            if (x.toString().trim().isNotEmpty())
                out.add (x.toString().trim());
    return out;
}

juce::Array<PluginInfo> NetworkManager::parseDevChannel (const juce::String& jsonBody)
{
    const auto root = juce::JSON::parse (jsonBody);
    if (! root.isObject() || ! (bool) root.getProperty ("ok", false) || ! root.getProperty ("plugins", {}).isArray())
        return {};
    auto list = parseManifest (jsonBody);
    // Only the builds THIS computer can install (27.10.2026): a dev build is usually Windows-only, and withDevChannel
    // merges every entry by id - on Liran's Mac 2.1.13 put the Windows-only Throw 1.9.0.1 over the public card, and the
    // click ended in "Download refused - not a secure (https) address" (an empty Mac URL). The Worker drops them too
    // (the device row knows its platform); this keeps an older Worker, or a cached answer, from doing it again.
    for (int i = list.size(); --i >= 0;)
    {
       #if JUCE_MAC
        const bool installable = list.getReference (i).downloadUrlMac.isNotEmpty();
       #else
        const bool installable = list.getReference (i).downloadUrl.isNotEmpty();
       #endif
        if (! installable) list.remove (i);
    }
    for (auto& p : list) p.dev = true;
    return list;
}

juce::Array<PluginInfo> NetworkManager::parseManifest (const juce::String& jsonBody)
{
    juce::Array<PluginInfo> result;

    auto root = juce::JSON::parse (jsonBody);
    if (! root.isObject())
        return result;

    auto* pluginsArray = root.getProperty ("plugins", {}).getArray();
    if (pluginsArray == nullptr)
        return result;

    // "apps" (29.10.2026): RONE's own apps that every customer gets as a gift -
    // RONE VST MANAGER first. Their own array, so a Center older than this one
    // never shows them as a locked plug-in card. Same fields as a plug-in.
    juce::Array<juce::var> entries (*pluginsArray);
    const int firstApp = entries.size();
    if (auto* appsArray = root.getProperty ("apps", {}).getArray())
        entries.addArray (*appsArray);

    for (int n = 0; n < entries.size(); ++n)
    {
        const auto& entry = entries.getReference (n);

        // "platforms" (2.1.32, 15.11.2026): a product built for some platforms only is not shown where it
        // cannot be installed - RONE Hook is Windows-only for now. No field = every platform, as before.
        if (const auto* platforms = entry.getProperty ("platforms", {}).getArray())
        {
           #if JUCE_MAC
            const juce::var here ("mac");
           #else
            const juce::var here ("windows");
           #endif
            if (! platforms->contains (here))
                continue;
        }

        PluginInfo info;
        info.app           = n >= firstApp;
        info.id            = entry.getProperty ("id",           {}).toString();
        info.name          = entry.getProperty ("name",         {}).toString();
        info.remoteVersion = entry.getProperty ("version",      {}).toString();
       #if JUCE_MAC
        // Windows goes out first (CI, 2026-10-26): 'version' moves with the Windows
        // installer, and the Mac build carries its own number until Apple is done.
        if (const auto macVersion = entry.getProperty ("version_mac", {}).toString(); macVersion.isNotEmpty())
            info.remoteVersion = macVersion;
       #endif
        info.description   = entry.getProperty ("description",  {}).toString();
        info.whatsNew      = entry.getProperty ("whats_new",    {}).toString();
        info.downloadUrl    = entry.getProperty ("download_url",     {}).toString();
        info.downloadUrlMac = entry.getProperty ("download_url_mac", {}).toString();
        info.sha256         = entry.getProperty ("sha256",           {}).toString();
        info.sha256Mac      = entry.getProperty ("sha256_mac",       {}).toString();
        info.standaloneExe  = entry.getProperty ("standalone_exe",   {}).toString();
       #if JUCE_MAC
        // A Windows sub-folder ("RONE VST MANAGER\RONE VST MANAGER.exe") means nothing
        // here: the .app is looked for by its name in the Applications folders.
        info.standaloneExe  = info.standaloneExe.fromLastOccurrenceOf ("\\", false, false);
       #endif
        info.vst3Bundle     = entry.getProperty ("vst3_bundle",      {}).toString();
        info.auBundle       = entry.getProperty ("au_bundle",        {}).toString();
        info.manualPdf      = entry.getProperty ("manual",           {}).toString();
        info.videoUrl       = entry.getProperty ("video",            {}).toString();
        info.registryKey    = entry.getProperty ("registry_key",     {}).toString();
        info.type          = entry.getProperty ("type",         {}).toString();

        if (info.id.isEmpty())
            continue;

        // Only the plugins sold on their own carry these. Left as raw vars so a
        // manifest without them (an ALL-ACCESS-only plugin, or a cached older
        // catalog) stays distinguishable from one priced at nothing.
        info.price       = entry.getProperty ("price",        {});
        info.launchPrice = entry.getProperty ("launch_price", {});
        info.storeUrl    = entry.getProperty ("store_url",    {}).toString();

        // Center 2.0 catalog fields
        info.free       = (bool) entry.getProperty ("free", false);
        info.giftMinPaid = (int) entry.getProperty ("gift_min_paid", 0);
        info.categories = stringList (entry.getProperty ("category", {}));
        info.tags       = stringList (entry.getProperty ("tags", {}));
        info.accent     = entry.getProperty ("accent",   {}).toString().trim();
        info.released   = entry.getProperty ("released", {}).toString().trim();
        const auto preview = entry.getProperty ("preview", {});
        info.previewDry = preview.getProperty ("dry", {}).toString().trim();
        info.previewWet = preview.getProperty ("wet", {}).toString().trim();
        info.innoAppId  = entry.getProperty ("inno_app_id", {}).toString().trim();
        info.i18n       = entry.getProperty ("i18n", {});
        info.about      = entry.getProperty ("about", {});
       #if JUCE_MAC
        info.sizeBytes  = (juce::int64) (double) entry.getProperty ("size_mac", 0.0);
       #else
        info.sizeBytes  = (juce::int64) (double) entry.getProperty ("size", 0.0);
       #endif

        if (info.innoAppId.isNotEmpty())
            VersionChecker::registerInnoAppId (info.registryKey, info.innoAppId);

        auto* fmts = entry.getProperty ("formats", {}).getArray();
        if (fmts != nullptr)
            for (auto& f : *fmts)
                info.formats.add (f.toString());   // 2.1.45: the Mac pkgs carry the AAX too (Pro Tools only)

        // Determine installed status
        VersionChecker::refreshInstallState (info);

        result.add (std::move (info));
    }

    return result;
}
