#pragma once

// ============================================================================
// RoneWebViewPool - one warm browser for every RONE window of a DAW.
//
// Measured 22.12.2026 (Liran: "should feel light, like Serum"): a RONE window
// is a WebView2 page, and until now every plug-in had a browser of its own (one
// profile folder each). The page itself loads in ~35 ms; what the user waits
// for is that browser: its process starts (~310 ms) and its graphics process
// makes a Direct3D device (~320 ms) before the first pixel. Ten open windows
// were ten browsers, sixty processes, 2.7 GB. A window that finds a browser
// already running skips all of that.
//
// So, on Windows, inside ONE host process:
//   - every RONE window joins the same profile folder ("a slot") and with it the
//     same browser. The slots are counted in a small shared-memory table named
//     after the process id, because each plug-in is a DLL of its own;
//   - after a window has painted, an invisible WebView (the "keeper", on a
//     message-only window, about:blank, suspended) holds that browser, so the
//     next window - of any RONE plug-in - comes up at once, also after the last
//     one was closed. Five minutes with no RONE window open and it lets go.
//
// What never happens:
//   - two processes never share a slot (a DAW and a bridge, two DAWs): each slot
//     is claimed with a named mutex that lives as long as its process;
//   - a window never joins a browser that is shutting down (that window would
//     stay blank for good, see RoneWebViewFolder.h): a slot is joined only while
//     a keeper or a window holds it, and an empty one is taken only when no
//     browser runs on it any more. A window holds it from the moment it is built:
//     JUCE makes its WebView2 environment in the constructor, and with that made
//     before the last page closed the browser still serves it, shown or not
//     (measured 22.12.2026: 28 windows built before and shown 0 - 6 s after the
//     others closed, and third ones joining them: every one got its page;
//     run_pool.mjs swap, hidden, third);
//   - a slot whose window did not paint (20 s, or closed white after 4) is not offered again: the next window
//     gets another one, and with none left each plug-in has its own folder, as
//     before;
//   - nothing of ours is left behind in a DLL that unloads: the keeper is a
//     juce::DeletedAtShutdown (gone with the DLL's last instance); if WebView2
//     still owes us an answer at that moment the DLL is pinned instead.
//
// Plug-ins whose page keeps something in the browser's own storage stay on
// their own folder (RoneWebViewFolder::Mode::ownFolder).
//
// Environment (tests, support): RONE_WEBVIEW_POOL=0 = every plug-in on its own
// folder, as before; RONE_WEBVIEW_KEEP_MS = the five minutes;
// RONE_WEBVIEW_TEST_ROOT = where the folders are.
// ============================================================================

#include <memory>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #if __has_include(<WebView2.h>) && __has_include(<WebView2EnvironmentOptions.h>) && JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING
  #define RONE_WEBVIEW_POOL 1
  #pragma warning (push)
  #pragma warning (disable : 4265 4458 5204 6387)
  #include <wrl.h>
  #include <WebView2.h>
  #include <WebView2EnvironmentOptions.h>
  #pragma warning (pop)
 #endif
#endif
#ifndef RONE_WEBVIEW_POOL
 #define RONE_WEBVIEW_POOL 0
#endif

#if RONE_WEBVIEW_POOL
namespace RoneWebViewPool
{
    static constexpr int kSlots = 6;

    // Every window of one folder has to pass WebView2 the same environment options, or it is refused and stays blank.
    // A release that changes them (or the table below) takes the next generation: other names, so it never meets an
    // older plug-in's browser in the same DAW.
    static constexpr int kGeneration = 1;

    // One page of memory per process, the same for every RONE DLL in it. alive = its keeper has its WebView: the
    // browser stays, whoever closes.
    struct Table
    {
        struct Slot { volatile LONG claimed, windows, keepers, alive, bad; };
        volatile LONG spin;
        LONG pad[3];
        Slot slot[kSlots];
    };

    inline Table* table()
    {
        static Table* t = []() -> Table*
        {
            if (juce::SystemStats::getEnvironmentVariable ("RONE_WEBVIEW_POOL", {}) == "0")
                return nullptr;
            const auto name = juce::String ("Local\\RoneWebViewPool") + juce::String (kGeneration) + "-" + juce::String ((juce::int64) GetCurrentProcessId());
            // The handle and the view stay for the life of the process, on purpose: the table has to outlive
            // the plug-in that made it (another one still counts its windows in it).
            const auto h = CreateFileMappingW (INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof (Table), name.toWideCharPointer());
            return h != nullptr ? (Table*) MapViewOfFile (h, FILE_MAP_ALL_ACCESS, 0, 0, sizeof (Table)) : nullptr;
        }();
        return t;
    }

    struct Lock
    {
        explicit Lock (Table& tableToLock) : t (tableToLock)
        {
            for (int i = 0; i < 400 && ! got; ++i)
            {
                got = InterlockedCompareExchange (&t.spin, 1, 0) == 0;
                if (! got) Sleep (i < 50 ? 0 : 1);
            }
        }
        ~Lock() { if (got) InterlockedExchange (&t.spin, 0); }
        Table& t;
        bool got = false;
    };

    inline juce::File folderOf (int slot)
    {
        const auto testRoot = juce::SystemStats::getEnvironmentVariable ("RONE_WEBVIEW_TEST_ROOT", {});
        const auto root = testRoot.isNotEmpty() ? juce::File (testRoot)
                                                : juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("RonePlugins");
        return root.getChildFile ("Windows_WebView2" + (kGeneration == 1 ? juce::String() : "_g" + juce::String (kGeneration)) + (slot == 0 ? juce::String() : "-" + juce::String (slot + 1)));
    }

    // This process owns the slot from now until it ends (the mutex handle is the process's, not the DLL's).
    inline bool claim (Table& t, int slot)
    {
        if (t.slot[slot].claimed != 0)
            return true;
        const auto name = juce::String ("Local\\RoneWebViewSlot1-") + juce::String::toHexString (folderOf (slot).getFullPathName().toLowerCase().hashCode64());
        const auto h = CreateMutexW (nullptr, FALSE, name.toWideCharPointer());
        if (h == nullptr)
            return false;                       // another user level's: taken
        if (GetLastError() == ERROR_ALREADY_EXISTS)
        {
            CloseHandle (h);
            return false;                       // another process's
        }
        InterlockedExchange (&t.slot[slot].claimed, 1);
        return true;
    }

    // -1 = no slot: the window uses its plug-in's own folder. A slot is counted as taken on return.
    template <typename InUse>
    int join (InUse&& inUse)
    {
        auto* t = table();
        if (t == nullptr)
            return -1;
        const Lock lock (*t);
        if (! lock.got)
            return -1;

        for (const bool kept : { true, false }) // 1. the browser this process already runs: the kept one first
            for (int i = 0; i < kSlots; ++i)
                if (auto& s = t->slot[i]; s.claimed != 0 && s.bad == 0 && (kept ? s.alive != 0 : s.windows + s.keepers > 0))
                    return InterlockedIncrement (&s.windows), i;

        for (int i = 0; i < kSlots; ++i)        // 2. a folder nobody holds
            if (auto& s = t->slot[i]; s.windows + s.keepers == 0 && claim (*t, i) && ! inUse (folderOf (i)))
            {
                InterlockedExchange (&s.bad, 0);
                return InterlockedIncrement (&s.windows), i;
            }

        return -1;
    }

    inline void leave (int slot)    { if (auto* t = table(); t != nullptr && slot >= 0) InterlockedDecrement (&t->slot[slot].windows); }
    inline void markBad (int slot)  { if (auto* t = table(); t != nullptr && slot >= 0) InterlockedExchange (&t->slot[slot].bad, 1); }

    // The invisible WebView that holds the browser of one slot. One per process is enough (the next windows all go
    // there), made by whichever plug-in finds none; if that plug-in goes, another one's window makes the next.
    class Keeper : private juce::DeletedAtShutdown,
                   private juce::Timer
    {
    public:
        static void ensure (int slot)
        {
            auto* t = table();
            if (t == nullptr || slot < 0 || instance() != nullptr)
                return;
            for (auto& other : t->slot)
                if (other.keepers != 0 && other.bad == 0)
                    return;
            auto& s = t->slot[slot];
            if (s.bad == 0 && InterlockedCompareExchange (&s.keepers, 1, 0) == 0)
                instance() = new Keeper (slot);
        }

        ~Keeper() override
        {
            stopTimer();
            instance() = nullptr;
            if (job->pending)                   // WebView2 will still call into this DLL: it must stay loaded
            {
                HMODULE self = nullptr;
                GetModuleHandleExW (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                                    (LPCWSTR) (void*) &Keeper::ensure, &self);
            }
            setAlive (slot, false);             // first: nobody joins from here on
            job->drop();
            if (auto* t = table())
                InterlockedExchange (&t->slot[slot].keepers, 0);
        }

    private:
        struct Job
        {
            bool pending = false, dead = false, lost = false;   // WebView2 owes us a call; dropped; its browser died
            Microsoft::WRL::ComPtr<ICoreWebView2Environment> environment;
            Microsoft::WRL::ComPtr<ICoreWebView2Controller> controller;
            Microsoft::WRL::ComPtr<ICoreWebView2> view;
            EventRegistrationToken failed {};

            void drop()
            {
                dead = true;
                if (view != nullptr)
                    view->remove_ProcessFailed (failed);    // that handler is code of this DLL, which may be about to unload
                view.Reset();
                if (controller != nullptr)
                    controller->Close();
                controller.Reset();
                environment.Reset();
            }
        };

        static void setAlive (int slot, bool on)
        {
            if (auto* t = table())
                InterlockedExchange (&t->slot[slot].alive, on ? 1 : 0);
        }

        explicit Keeper (int s) : slot (s), job (std::make_shared<Job>())
        {
            lastWindow = juce::Time::getMillisecondCounter();
            start();
            startTimer (2000);
        }

        void start()
        {
            using namespace Microsoft::WRL;
            // The same options JUCE passes for the windows themselves: a different set on a folder in use is refused.
            const auto options = Make<CoreWebView2EnvironmentOptions>();
            const auto folder = folderOf (slot).getFullPathName();
            job->pending = true;
            auto keep = job;
            const int mine = slot;
            const auto hr = CreateCoreWebView2EnvironmentWithOptions (nullptr, folder.toWideCharPointer(), options.Get(),
                Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler> (
                    [keep, mine] (HRESULT, ICoreWebView2Environment* env) -> HRESULT
                    {
                        keep->pending = false;
                        if (env == nullptr || keep->dead)
                            return S_OK;
                        keep->environment = env;
                        keep->pending = true;
                        const auto made = env->CreateCoreWebView2Controller (HWND_MESSAGE,
                            Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler> (
                                [keep, mine] (HRESULT, ICoreWebView2Controller* c) -> HRESULT
                                {
                                    keep->pending = false;
                                    if (c == nullptr)
                                        return S_OK;
                                    if (keep->dead)
                                        return c->Close(), S_OK;
                                    keep->controller = c;
                                    c->put_IsVisible (FALSE);
                                    ComPtr<ICoreWebView2> view;
                                    ComPtr<ICoreWebView2_3> view3;
                                    if (FAILED (c->get_CoreWebView2 (&view)) || view == nullptr)
                                        return S_OK;
                                    std::weak_ptr<Job> weak (keep);
                                    view->add_ProcessFailed (Callback<ICoreWebView2ProcessFailedEventHandler> (
                                        [weak, mine] (ICoreWebView2*, ICoreWebView2ProcessFailedEventArgs* e) -> HRESULT
                                        {
                                            COREWEBVIEW2_PROCESS_FAILED_KIND kind {};
                                            if (auto j = weak.lock(); j != nullptr && e != nullptr && SUCCEEDED (e->get_ProcessFailedKind (&kind))
                                                                       && kind == COREWEBVIEW2_PROCESS_FAILED_KIND_BROWSER_PROCESS_EXITED)
                                            {
                                                j->lost = true;
                                                setAlive (mine, false);
                                            }
                                            return S_OK;
                                        }).Get(), &keep->failed);
                                    keep->view = view;
                                    setAlive (mine, true);      // from now on this browser does not go away under a window
                                    keep->pending = true;
                                    if (FAILED (view.As (&view3)) || FAILED (view3->TrySuspend (
                                            Callback<ICoreWebView2TrySuspendCompletedHandler> (
                                                [keep] (HRESULT, BOOL) -> HRESULT { keep->pending = false; return S_OK; }).Get())))
                                        keep->pending = false;
                                    return S_OK;
                                }).Get());
                        if (FAILED (made))
                            keep->pending = false;
                        return S_OK;
                    }).Get());
            if (FAILED (hr))
                job->pending = false;
        }

        void timerCallback() override
        {
            auto* t = table();
            const auto now = juce::Time::getMillisecondCounter();
            if (t == nullptr)
                return;
            if (t->slot[slot].windows > 0)
                lastWindow = now;

            const bool failed = job->lost || (! job->pending && job->controller == nullptr);
            if (failed || t->slot[slot].bad != 0 || now - lastWindow > keepMs())
                delete this;                    // lets the browser go
        }

        static juce::uint32 keepMs()
        {
            static const auto ms = [] { const auto v = juce::SystemStats::getEnvironmentVariable ("RONE_WEBVIEW_KEEP_MS", {}).getIntValue();
                                        return (juce::uint32) (v > 0 ? v : 5 * 60 * 1000); }();
            return ms;
        }

        static Keeper*& instance() { static Keeper* k = nullptr; return k; }   // one per DLL

        const int slot;
        std::shared_ptr<Job> job;
        juce::uint32 lastWindow = 0;
    };
}
#endif
