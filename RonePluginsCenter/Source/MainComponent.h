#pragma once
#include <JuceHeader.h>
#include <map>
#include "NetworkManager.h"
#include "VersionChecker.h"
#include <atomic>
#include "LicenseHandler.h"
#include "AccountClient.h"
#include "CustomTitleBar.h"
#include "InstallBatcher.h"
#include "CenterLinks.h"
#include "BesideCenter.h"

// ============================================================================
// MainComponent — WebView host for the React UI
// ============================================================================
class MainComponent : public juce::Component,
                      public NetworkManager::Listener,
                      private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void resized() override;
    void paint (juce::Graphics&) override;
    void parentHierarchyChanged() override;

    // The page lives only while the window can be seen (MainWindow calls this on
    // show / hide / minimise). Hidden in the tray the Center keeps its backend -
    // manifest, downloads, installs, licence and account checks - but no
    // WebView2: releasing it lets its six msedgewebview2 processes (~240 MB
    // private on 2026-09-23) exit. Showing the window builds a fresh page.
    void setUiVisible (bool shouldBeLive);

    // Behind another app (typically the DAW) the page pauses its endless CSS
    // animations - the sidebar equaliser, pulsing dots, shimmer - so a window
    // left open costs no GPU frames. MainWindow reports the foreground state.
    void setWindowActive (bool isActive);

    // A plugin's UPDATE button launched us with "--update <id>" (or forwarded
    // it to the running Center): update that one plugin, with a fresh manifest
    // first unless it already knows the update.
    void requestUpdate (const juce::String& productId);

    // A ronecenter:// link (CenterLinks.h): install / open a plugin's page / Updates.
    void handleLink (const CenterLinks::Link& link);
    void checkLicenceNow() { accountClient.checkNow(); }   // "--refresh" from a plugin (Main.cpp)

    // Downloads, installs or uninstalls in progress - the tray's Quit asks first.
    bool isWorking();

    // The tray icon shows how many updates wait (Main.cpp wires this up).
    std::function<void (int updates)> onUpdateCountChanged;

    // A line for the tray's notification while the window is hidden (audit R120):
    // a plugin waits for its DAW, or what a batch installed. Windows shows it.
    std::function<void (const juce::String& text)> onTrayNotice;

    // The page has pulled its catalog and drawn it: the launch intro may go (Main.cpp).
    std::function<void()> onPageReady;

    // NetworkManager::Listener
    void onManifestReady  (const juce::Array<PluginInfo>& plugins, bool fromCache) override;
    // The DEV CHANNEL: Liran's plug-ins in development, added after the public catalog (a released
    // plug-in's public entry always wins). Fetched with every catalog refresh and on sign-in / out.
    void applyCatalog (const juce::Array<PluginInfo>& plugins, bool fromCache);
    void refreshDevChannel();
    juce::Array<PluginInfo> withDevChannel (const juce::Array<PluginInfo>& publicPlugins) const;
    juce::Array<PluginInfo> lastPublicPlugins, devPlugins;
    bool lastPublicFromCache = false, devFetchInFlight = false;
    void onManifestError  (const juce::String& errorMessage) override;
    void onDownloadProgress (const juce::String& pluginId, double progress) override;
    void onDownloadStarted (const juce::String& pluginId) override;
    void onDownloadComplete (const juce::String& pluginId,
                             const juce::File& localFile,
                             bool success,
                             bool cancelled,
                             const juce::String& errorMessage,
                             const juce::String& sha256,
                             const juce::String& version) override;

private:
    // ---- Resource provider ----
    std::optional<juce::WebBrowserComponent::Resource>
        getResource (const juce::String& url);
    static juce::String getMimeForExtension (const juce::String& ext);

    // ---- Serialisation helpers ----
    juce::var pluginInfoToVar (const PluginInfo& info);
    juce::var allPluginsToVar();
    juce::String statusToString (PluginStatus s);

    // ---- Native function handlers (JS → C++) ----
    using NativeArgs       = const juce::Array<juce::var>&;
    using NativeCompletion = juce::WebBrowserComponent::NativeFunctionCompletion;

    juce::WebBrowserComponent::Options makeWebOptions();

    // A completion that settles only the page that asked. JUCE's own completion
    // points into the WebBrowserComponent that made the call; once the window is
    // hidden that component is gone, and a late answer (a Google sign-in that
    // finishes after the window closed) would otherwise write into freed memory.
    NativeCompletion guarded (NativeCompletion complete);

    // Every event to the page goes through here: dropped while there is no page
    // (the page asks for fresh state when it loads), marshalled to the message
    // thread when a background thread sends it.
    void emitToPage (const juce::Identifier& eventId, const juce::var& payload);

    // Starts the download (then the install) of one plugin; false + error text otherwise.
    bool startInstall (const juce::String& pluginId, juce::String& error);
    void servePendingUpdate();
    bool anyPluginBusy();

    void handleGetPlugins      (NativeArgs args, NativeCompletion complete);
    void handleInstallPlugin   (NativeArgs args, NativeCompletion complete);
    void handleOpenPlugin      (NativeArgs args, NativeCompletion complete);
    void handleOpenManual      (NativeArgs args, NativeCompletion complete);
    void handleOpenFolder      (NativeArgs args, NativeCompletion complete);
    void handleOpenInstallFolder (NativeArgs args, NativeCompletion complete);
    void handleRefreshPlugins  (NativeArgs args, NativeCompletion complete);
    void handleActivateLicense (NativeArgs args, NativeCompletion complete);
    void handleDeactivateLicense (NativeArgs args, NativeCompletion complete);
    void handleGetLicenseStatus(NativeArgs args, NativeCompletion complete);

    // Account sign-in (roneaudio.com); the license-key handlers above stay for
    // customers who bought before accounts existed.
    void handleAccountSignIn (NativeArgs args, NativeCompletion complete);
    void handleAccountSignOut (NativeArgs args, NativeCompletion complete);
    void handleAccountGoogleSignIn (NativeArgs args, NativeCompletion complete);
    void handleAccountGoogleCancel (NativeArgs args, NativeCompletion complete);
    void handleGetAccountStatus (NativeArgs args, NativeCompletion complete);
    juce::var accountStatusVar() const;
    void handleGetAppVersion   (NativeArgs args, NativeCompletion complete);

    // The site's popups (roneaudio.com/api/v1/popup): a new plugin, a free one, a
    // deal - the same list the website shows, so one place (the admin console)
    // runs both. Fetched here because the endpoint sends no CORS headers.
    void handleGetAnnouncements (NativeArgs args, NativeCompletion complete);
    void handleGetUpsell (NativeArgs args, NativeCompletion complete);
    void handleOptin (NativeArgs args, NativeCompletion complete, bool write);
    void handleCustomerCall (std::function<juce::var()> job, NativeCompletion complete);
    void handleSendSupport (NativeArgs args, NativeCompletion complete);
    void handleGetAutoStart    (NativeArgs args, NativeCompletion complete);

    // Settings > DELETE OLD VERSIONS (OldVersionCleaner.h): list, then delete.
    void handleScanOldVersions   (NativeArgs args, NativeCompletion complete);
    void handleDeleteOldVersions (NativeArgs args, NativeCompletion complete);
    void handleScanUserFolderMove (NativeArgs args, NativeCompletion complete);
    void handleMoveToUserFolders  (NativeArgs args, NativeCompletion complete);

    // UNINSTALL in a card's menu (PluginUninstaller.h)
    void handleUninstallPlugin   (NativeArgs args, NativeCompletion complete);
    void handleSetAutoStart    (NativeArgs args, NativeCompletion complete);

    // Center 2.0
    void handleCloseHosts        (NativeArgs args, NativeCompletion complete);   // ask the DAW a waiting install waits for to close
    void handleCancelInstall     (NativeArgs args, NativeCompletion complete);   // one plugin, or all with no id
    void handleGetDaws           (NativeArgs args, NativeCompletion complete);
    void handleGetCenterSettings (NativeArgs args, NativeCompletion complete);
    void handleSetCenterSetting  (NativeArgs args, NativeCompletion complete);

    // ---- Window controls ----
    bool beginNativeWindowDrag();

    // ---- Center self-update ----
public:
    // Reads the version the installer stamped for the Center itself; empty on
    // installs older than the self-update feature. Public: the version-compare
    // helper lives at file scope in the .cpp.
    static juce::String readInstalledCenterVersion();

    // True while this Center's own installer is running a self-update started in the last
    // 20 minutes (support #193): a Center launched then must not start, so the installer is
    // not left waiting for it. Always false on macOS.
    static bool centerSelfUpdateRunning();

    // The window was opened in the second the Center restarted into its unseen update:
    // the new one then opens it, although it was started for the tray.
    static bool centerUpdateWantsWindow();

    // Support #107: true when a quit was just held because the Mac self-update is
    // putting the new app in place - the Center then closes by itself when that is
    // done. Asked again, it is false and the quit goes through. Always false on Windows.
    bool holdQuitForCenterUpdate();

private:
    void checkForCenterUpdate();                       // call after each manifest fetch
    void handleApplyCenterUpdate (NativeArgs args, NativeCompletion complete);
    void applyCenterUpdate (const juce::File& installerFile, const juce::String& fileVersion = {});
    void applyCenterUpdateWhenIdle();                  // never in the middle of an install
    void sayWhatTheCenterWaitsFor();                   // names the plugin and the program to close (CenterWait.h)
    void quietCenterUpdate();                          // from the tray, unseen: no window, no permission, no DAW open
    bool canUpdateQuietly() const;                     // this copy can be replaced without asking anybody anything
   #if JUCE_WINDOWS
    void applyCenterUserCopy (const juce::File& newExe, const juce::String& version);   // CenterHome.h
   #endif
    void reportCenterUpdateOutcome();                  // after a restart: did the update land?

    // ---- Installs ----
    // verifiedSha / version: the identity the file was downloaded and verified
    // with (the job's, never the live card's - 2.1.26, issue #5).
    // Taken BY VALUE: callers pass entries of prefetched, which this erases (#102).
    void handBatcher (juce::String pluginId, juce::File installer,
                      juce::String verifiedSha, juce::String version);
    void onBatchStatus (const juce::String& id, PluginStatus status, const juce::String& waitingFor);
    void onBatchResult (const InstallBatcher::Result& result);
    void setStatus (const juce::String& id, PluginStatus status, const juce::String& waitingFor = {});
    void restoreIdleState (const juce::String& id);    // after a cancel: whatever is on disk now
    void startBackgroundDownloads();                   // pre-download the updates the user owns
    int  countUpdates();
    bool isRoneCustomer();                             // the gift apps' gate: a signed licence that says "paid"
    bool mayUse (const PluginInfo& p);                 // install / open / update: the one licence question per card
    void publishUpdateCount();

    // ---- Periodic checks (juce::Timer, once a minute) ----
    void timerCallback() override;
    void fetchManifestNow();

    // ---- Emit helper ----
    void emitPluginsUpdated();
    // `code` + `params` let the page say it in the user's language; `text` is the
    // English it falls back to (and what an error report carries). `details` goes
    // into the error report only (2.1.26): the installer's log, exit code, the
    // machine's state - never shown on the page.
    void emitStatusMessage (const juce::String& text, const juce::String& type,
                            const juce::String& code = {}, const juce::var& params = {},
                            const juce::String& details = {});
    juce::var manifestStateVar() const;

    // ---- Members ----
    CustomTitleBar            titleBar;
    std::unique_ptr<juce::WebBrowserComponent> webView;   // only while the window is shown
    juce::uint32              webGeneration = 0;           // bumped each time a page is made or released
    NetworkManager            networkManager;
    LicenseHandler            licenseHandler;
    AccountClient             accountClient;
    juce::int64               lastAccountCheckMs = 0;   // setWindowActive's own throttle on /app/refresh
    juce::Array<PluginInfo>   pluginData;
    juce::CriticalSection     pluginDataLock;  // guards pluginData access across threads
    juce::String              pendingUpdateId;  // from --update, served once the manifest is in

    // The plugin whose download failed its hash check and is waiting on a fresh
    // manifest to try once more. See onDownloadComplete: the installers live
    // behind moving "-latest" tags, so a Center left open across a release ends
    // up checking a NEW file against the hash it read hours ago. Empty when no
    // retry is pending. Once the retry download is running its id moves to
    // staleHashRetryInFlight, and a second failure of THAT download is final -
    // the first version cleared the id before the retry ran, so every failure
    // looked like a first one and the Analyzer update looped on 2026-09-11.
    juce::String              staleHashRetryId;
    juce::String              staleHashRetryInFlight;

    // ---- Center 2.0 state (message thread only) ----
    InstallBatcher            batcher;
    BesideCenter              besideCenter;

    // Background pre-downloads that finished: the verified installer, kept with
    // the hash it was verified against and the version it was fetched for, so
    // Update goes straight to installing. Keyed by the HASH everywhere (2.1.26):
    // a same-version build with a new hash (a dev re-upload, a hand-edited
    // manifest) must not pass as "downloaded".
    struct Prefetched { juce::String version, sha256; juce::File file; };
    std::map<juce::String, Prefetched> prefetched;

    // 2.1.26, one-shot guards per plugin id: a download handed to the batch whose
    // card moved to a newer build meanwhile is re-queued once for that build
    // (handBatcher); a download that met a busy server (5xx) is retried once by
    // itself two minutes later (onDownloadComplete).
    juce::StringArray          handoffRequeued, busyRetried;

    bool                      manifestFromCache = false;   // offline: showing the last manifest that arrived
    bool                      manifestEverLoaded = false;
    juce::int64               lastManifestAttemptMs = 0;
    int                       offlineRetries = 0;
    int                       lastPublishedUpdates = -1;
    bool                      centerUpdateWanted = false;  // asked for while something was installing
    juce::File                heldCenterInstaller;         // downloaded while the Center was not in front (Windows)
    juce::String              heldCenterVersion;           // ...runs when its window comes to the front
    bool                      centerReplacing = false;     // the new Center is being put in place right now (Windows)
    bool                      centerUpdateByHand = false;  // the quiet update could not start: the next try opens the installer (Windows)
    CenterLinks::Link         pendingLink;                 // waits for the manifest / the account check
    juce::String              pendingNavigation;           // "plugin:RoneIron" / "updates" for the page
    bool                      pageReady = false;           // the live page has pulled getPlugins
    bool                      offlineSeen = false;         // "offline" was said; "back online" is owed
    juce::Array<juce::var>    pendingMessages;             // said before the page was up (start-up)
    juce::Array<juce::var>    pendingInstalled;            // "installed" while there was no page: one summary if many (R120)
    juce::StringArray         trayInstalled, trayFailed;   // results while hidden, told by the tray once the batch is done
    std::atomic<double>       centerDownloadProgress { 0.0 };  // 0..1 of the Center's own download
    juce::String              centerUpdateExpectedSha;     // the hash the Center update was asked for with (R025)
    int                       timerTicks = 0;

    void flushTrayNotice();
    void forgetVersionsOfRemovedCopies (const juce::var& moveResult);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
