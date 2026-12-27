#pragma once
#include <JuceHeader.h>
#include "VersionChecker.h"

// ============================================================================
// NetworkManager — the manifest and the installer downloads, each on its own
// long-lived thread.
//
// Before Center 2.0 one thread did both, so every manifest fetch (the Refresh
// button, the retry after a hash mismatch) cancelled whatever was downloading
// and emptied the queue - in the middle of "Update All" plugins silently fell
// out of it - and a download queued while the manifest was loading was never
// picked up at all (the card sat at "Downloading 0%"). Now the two never touch
// each other: a fetch never cancels a download, and the download worker sleeps
// on an event, so nothing queued can be missed.
//
// The last good manifest is kept on disk. Offline, the Center shows the
// catalog it last saw (and says it is offline) instead of an empty page; the
// hardcoded fallback catalog is gone - it listed six plugins at 1.0.0 with no
// hashes, so behind a captive portal every installed plugin "had an update"
// that could only fail.
// ============================================================================
class NetworkManager
{
public:
    // ---- Listener interface ------------------------------------------------
    struct Listener
    {
        virtual ~Listener() = default;

        // Message thread. fromCache = the network failed and this is the last
        // manifest that arrived, read back from disk.
        virtual void onManifestReady (const juce::Array<PluginInfo>& plugins, bool fromCache) = 0;

        // Message thread: no manifest at all (offline and nothing cached), or a
        // fresh-from-origin read for a hash retry failed.
        virtual void onManifestError (const juce::String& errorMessage) = 0;

        // Message thread, about ten times a second during a download.
        virtual void onDownloadProgress (const juce::String& pluginId, double progress) = 0;

        // Message thread. The download left the queue and is running now.
        virtual void onDownloadStarted (const juce::String& pluginId) = 0;

        // Message thread, when a download finishes. cancelled = cancelDownload() asked for it.
        // sha256 / version: what the job was queued WITH - the hash the file was
        // verified against and the version it was fetched for (2.1.26). The card's
        // live values may have moved on since (a release or a manifest refresh
        // mid-download), and a file installed under the card's new hash failed its
        // second check as "the installer changed after it was checked" (issue #5).
        virtual void onDownloadComplete (const juce::String& pluginId,
                                         const juce::File& localFile,
                                         bool success,
                                         bool cancelled,
                                         const juce::String& errorMessage,
                                         const juce::String& sha256,
                                         const juce::String& version) = 0;
    };

    // ---- API ---------------------------------------------------------------
    NetworkManager();
    ~NetworkManager();

    void addListener    (Listener* l)  { listeners.add (l); }
    void removeListener (Listener* l)  { listeners.remove (l); }

    // Fetch versions.json (async — results via listener). Never touches the
    // downloads. Requests that arrive while one is running are folded into one
    // more fetch after it. freshFromOrigin skips raw.githubusercontent's
    // five-minute CDN copy and reads the file from GitHub's API instead - only
    // for the retry after a hash mismatch (MainComponent::onDownloadComplete).
    void fetchManifest (bool freshFromOrigin = false);

    // Queue a download (async — progress via listener). The file is verified
    // against sha256, which must be present. version: the catalog version this
    // file is for - it travels with the job and comes back in onDownloadComplete.
    // A prefetch is a background pre-download: the caller keeps the file for the
    // moment the user says Update.
    // isDev: a DEV CHANNEL plug-in, served from roneaudio.com instead of GitHub.
    void downloadInstaller (const juce::String& pluginId,
                            const juce::String& url,
                            const juce::String& sha256,
                            const juce::String& version,
                            bool isPrefetch = false,
                            bool isDev = false);

    // Audit R027 (stage 1 - logged, not enforced): why an installer URL is not one
    // the Center expects, or empty when it is. Expected: https, github.com, a
    // release asset of liranidan2000-max/rone-plugins (<tag>/<file>); for a DEV
    // CHANNEL plug-in also roneaudio.com/api/v1/app/dev-file. No user info, port,
    // fragment, backslash, dot segment or encoded separator in the path.
    static juce::String untrustedInstallerUrlReason (const juce::String& url, bool allowDevFile);

    // Cancel one plugin's download, queued or running.
    void cancelDownload (const juce::String& pluginId);
    void cancelAllDownloads();

    bool isDownloadQueued (const juce::String& pluginId) const;   // queued or running
    bool isPrefetch (const juce::String& pluginId) const;         // ...and only as a background pre-download
    void promoteToInstall (const juce::String& pluginId);         // a pre-download the user now wants installed
    bool hasPendingDownloads() const;                             // anything queued or running

    juce::int64 getLastManifestSuccessMs() const noexcept { return lastSuccessMs.load(); }

    // Where downloads land, and where the background pre-downloads wait.
    static juce::File getDownloadDir();
    // `url` names the file type only where one id comes in two (the Center's Mac
    // update: a zip or a disk image).
    static juce::File installerFileFor (const juce::String& pluginId, const juce::String& url = {});

    // ---- Center self-update ------------------------------------------------
    struct CenterInstallerInfo
    {
        juce::String version, url, sha256, urlMac, sha256Mac;

        // Support #107 (14.12.2026): the same Mac app as a zip, so the self-update needs
        // no disk image mounted - "hdiutil attach" hung on ten Macs and the Center was
        // quit while it waited. A catalog without it (or an older Center) uses the .dmg.
        juce::String urlMacZip, sha256MacZip;
        bool hasMacZip() const { return urlMacZip.isNotEmpty() && sha256MacZip.length() == 64; }

        // The Windows Center itself, one signed file with no installer around it: the
        // update that needs no permission (CenterHome.h, 27.12.2026). A catalog without
        // it, and every older Center, uses the installer.
        juce::String urlWinApp, sha256WinApp;
        bool hasWinApp() const { return urlWinApp.isNotEmpty() && sha256WinApp.length() == 64; }

        bool isValid() const
        {
           #if JUCE_MAC
            return version.isNotEmpty() && urlMac.isNotEmpty() && sha256Mac.isNotEmpty();
           #else
            return version.isNotEmpty() && url.isNotEmpty();
           #endif
        }
    };

    // Snapshot of the manifest's center_installer block, captured by the last
    // successful fetch (empty until then). Safe to call from any thread.
    CenterInstallerInfo getCenterInstallerInfo() const
    {
        const juce::ScopedLock sl (centerInfoLock);
        return centerInfo;
    }

    // Manifest-wide extras for the page (tips of the week), as parsed JSON.
    juce::var getManifestExtras() const
    {
        const juce::ScopedLock sl (centerInfoLock);
        return extras;
    }

private:
    struct DownloadJob
    {
        juce::String pluginId;
        juce::String url;
        juce::String sha256;
        juce::String version;      // the catalog version the file is for (2.1.26)
        bool prefetch = false;
        bool dev = false;
    };

    // ---- the two workers -----------------------------------------------------
    struct ManifestWorker : public juce::Thread
    {
        explicit ManifestWorker (NetworkManager& o) : juce::Thread ("RONE-Manifest"), owner (o) {}
        void run() override;
        NetworkManager& owner;
        juce::WaitableEvent wake;
    };

    struct DownloadWorker : public juce::Thread
    {
        explicit DownloadWorker (NetworkManager& o) : juce::Thread ("RONE-Download"), owner (o) {}
        void run() override;
        NetworkManager& owner;
        juce::WaitableEvent wake;
    };

    void fetchOnce (bool fromOrigin);                    // manifest thread
    void runDownloadJob (const DownloadJob& job);        // download thread
    // httpStatus: the server's answer when it was one (5xx = busy, retried with a
    // longer back-off), 0 when the failure was not an HTTP status.
    bool attemptDownload (const DownloadJob& job, const juce::File& tempFile,
                          juce::String& errorMessage, bool& retryable, int& httpStatus);
    bool shouldAbortDownload() const;

    // Parse the raw JSON body into PluginInfo structs.
    juce::Array<PluginInfo> parseManifest (const juce::String& jsonBody);
public:
    /** The DEV CHANNEL's answer (/api/v1/app/dev, same entry shape as versions.json) as cards marked dev.
        Message thread or any thread: it only parses and reads the install state. */
    juce::Array<PluginInfo> parseDevChannel (const juce::String& jsonBody);
private:
    void captureManifestWide (const juce::var& root);

    static juce::File getManifestCacheFile();

    // Runs fn on the message thread unless this manager has been destroyed by then.
    void post (std::function<void()> fn);

    ManifestWorker manifestWorker { *this };
    DownloadWorker downloadWorker { *this };

    juce::CriticalSection   requestLock;            // the manifest request flags
    bool                    manifestRequested = false;
    bool                    manifestFromOrigin = false;

    mutable juce::CriticalSection queueLock;        // the download queue + the job in flight
    juce::Array<DownloadJob>      downloadQueue;    // FIFO
    juce::String                  currentJobId;     // running now, empty when idle
    bool                          currentIsPrefetch = false;
    std::atomic<bool>             cancelCurrent { false };

    std::atomic<juce::int64>      lastSuccessMs { 0 };

    mutable juce::CriticalSection centerInfoLock;
    CenterInstallerInfo           centerInfo;
    juce::var                     extras;

    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>> (true);
    juce::ListenerList<Listener>  listeners;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NetworkManager)
};
