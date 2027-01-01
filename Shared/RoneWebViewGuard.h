#pragma once

// ============================================================================
// RoneWebViewGuard - a plug-in's WebView2 never takes clicks meant for the DAW.
// Rides along with RoneUpdatePrompt (addTo / attachBrowser), so every RONE
// WebView plug-in has it and no editor or page changes.
//
// Found 2026-10-28 (Liran in Stucker, Lutra in Iron, FL Studio): with a plug-in
// window minimised, closed to the background or behind the mixer, the area
// where its page sits still takes the mouse - the cursor acts as if over the
// plug-in and FL's own controls there cannot be clicked.
//
// Why: current WebView2 runtimes put an invisible top-level window of their
// own (msedgewebview2.exe, Chrome_WidgetWin_1, layered, alpha 0, NOT
// WS_EX_TRANSPARENT, so it still hit-tests) over the page's area. It is not a
// child of the plug-in window, so it neither hides with it nor sits behind
// what covers it. It goes away only when the controller is told IsVisible =
// false, and JUCE 8.0.4 says that only when the WebBrowserComponent itself is
// hidden - never when the host hides, minimises or covers the window around
// it. Same window, same cause: MicrosoftEdge/WebView2Feedback #5668,
// egoist/mygo #830 (fixed there by hiding the WebView with its window).
//
// So: 30 times a second this looks at the plug-in's real window and hides the
// WebView (JUCE setVisible -> put_IsVisible(false), the page stays loaded) when
//   - the window is hidden, minimised or entirely off every screen, or
//   - the mouse is over the plug-in's area, another window is on top there
//     (the mixer, the browser, another program) and the rest of the plug-in is
//     covered too: nothing of it can be seen, that click is not the plug-in's.
// and shows it again as soon as neither holds. Nothing changes while a mouse
// button is held (a knob drag that slides over the mixer keeps going), and
// nothing happens on macOS (WKWebView is a real child view there).
//
// A plug-in only PARTLY covered stays on screen (Liran 2026-11-04, FL, seen in
// nearly every plug-in, measured with two Stutter windows): hiding it there
// blacked the whole window while the mouse crossed whatever overlapped it. The
// page keeps showing; only the invisible overlays over it let clicks through
// (WS_EX_TRANSPARENT) for as long as the mouse is on the window above.
//
// The WebView also starts on the RONE dark instead of WebView2's white, which
// showed before the page's first paint and at every show.
// ============================================================================

#include <map>
#include <set>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "RoneHostKeys.h"

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#endif

class RoneWebViewGuard : private juce::Timer
{
public:
    RoneWebViewGuard() = default;
    ~RoneWebViewGuard() override { detach(); }

    // Hiding the WebView must not unload the page (JUCE's default sends a hidden
    // browser to about:blank and the page would reload on every show).
    static juce::WebBrowserComponent::Options addTo (juce::WebBrowserComponent::Options options)
    {
        const auto winOptions = options.getWinWebView2BackendOptions()
                                       .withBackgroundColour (juce::Colour (0xff0d0d12));
        return options.withKeepPageLoadedWhenBrowserIsHidden()
                      .withWinWebView2Options (winOptions);
    }

    void attach (juce::WebBrowserComponent& b)
    {
        detach();
        browser = &b;
       #if JUCE_WINDOWS
        // Support #60 (Test Bench, every plug-in, 0.4-1.8 s of white at each open):
        // JUCE 8.0.4 paints a WebView2 browser plain white (fallbackPaint,
        // juce_WebBrowserComponent_windows.cpp) until the WebView2 window is up,
        // and neither the background colour above nor
        // WEBVIEW2_DEFAULT_BACKGROUND_COLOR reaches that paint - measured, both
        // still white from the first frame. A dark, click-through child over the
        // browser hides it; once the WebView2 window is up it sits above all of
        // JUCE's painting, so the cover is never seen again.
        coveredBrowser = &b;
        b.addAndMakeVisible (cover);
        cover.setBounds (b.getLocalBounds());
        b.addComponentListener (&coverSizer);

        // Part 2: the WebView2 window itself shows white for its first frames
        // (bench: ~150 ms, from ~300 ms) - that is no JUCE painting, so only a real
        // window above it hides it. nativeCover is one, raised over the WebView2
        // window until the page says it has painted (withPaintSignal), 2.5 s at
        // most. Ticks every 10 ms meanwhile so a new WebView2 window is covered at
        // once; then back to 30 Hz.
        nativeCoverDone = false;
        coverStartMs = 0;
        startTimer (10);
        coverSizer.onNewWindow = [this] { coverBeforeShown(); };
        coverBeforeShown();

        noJuceUia (b);   // support #162, below: again whenever the browser moves to a new window
        safeTabOut (b);  // support #186, below: again whenever the browser moves to a new window
       #else
        juce::ignoreUnused (pagePainted);
       #endif
    }

    // The page's "I have painted" (part 2 above): two animation frames after its
    // DOM is ready, on the RONE page only (not about:blank).
    juce::WebBrowserComponent::Options withPaintSignal (juce::WebBrowserComponent::Options options)
    {
       #if JUCE_WINDOWS
        // and the keys the page has no use for go on to the DAW (RoneHostKeys.h)
        options = options.withUserScript (RoneHostKeys::script())
                         .withEventListener ("roneHostKey", [this] (const juce::var& key) { RoneHostKeys::toHost (browser, key); });
       #endif
        return options.withUserScript (
                          "(function(){if(location.protocol==='about:')return;function go(){requestAnimationFrame(function(){"
                          "requestAnimationFrame(function(){try{window.__JUCE__.backend.emitEvent('roneWebViewPainted',{});}catch(e){}});});}"
                          "if(document.readyState==='loading')document.addEventListener('DOMContentLoaded',go);else go();})();")
                      .withEventListener ("roneWebViewPainted", [this] (const juce::var&) { pagePainted = true; if (onPainted) onPainted(); });
    }

    std::function<void()> onShown,      // the window is on screen: its page is on the way
                          onPainted;    // and there it is

private:
    void detach()
    {
        stopTimer();
       #if JUCE_WINDOWS
        releaseOverlays();
        if (auto* b = coveredBrowser.getComponent())   // the browser may already be gone
        {
            b->removeComponentListener (&coverSizer);
            b->removeChildComponent (&cover);
        }
        coverSizer.onNewWindow = nullptr;
        coveredBrowser = nullptr;
        destroyNativeCover();
       #endif
        if (browser != nullptr && hiding)
            browser->setVisible (true);
        hiding = false;
        browser = nullptr;
    }

   #if JUCE_WINDOWS
    struct DarkCover : juce::Component
    {
        DarkCover()
        {
            setInterceptsMouseClicks (false, false);
            setOpaque (true);
            setWantsKeyboardFocus (false);
            setAccessible (false);
            setEnabled (false);   // never a focus target: see safeTabOut (support #186)
        }
        void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff0d0d12)); }
    };

    struct CoverSizer : juce::ComponentListener
    {
        explicit CoverSizer (juce::Component& c) : coverRef (c) {}
        void componentMovedOrResized (juce::Component& b, bool, bool wasResized) override
        {
            if (wasResized)
                coverRef.setBounds (b.getLocalBounds());
        }
        void componentParentHierarchyChanged (juce::Component& b) override
        {
            if (onNewWindow) onNewWindow();
            noJuceUia (b);
            safeTabOut (b);
        }
        juce::Component& coverRef;
        std::function<void()> onNewWindow;
    };

    // Support #186 (Ableton Live 12, Clipper 1.1.2, Windows 10, 19.11.2026): Tab inside the page
    // crashed the DAW (reproduced: the first Tab after a click into the page, same addresses).
    // When Tab or Shift+Tab leaves the page, WebView2 raises MoveFocusRequested and JUCE's handler
    // (juce_WebBrowserComponent_windows.cpp, 8.0.4 and still 8.0.12) asks a focus traverser for the
    // Component after JUCE's WebView2 child (Tab) or before the browser (Shift+Tab), then calls
    // comp->getAccessibilityHandler()->grabFocus() with no null check. That handler is null for every
    // Component that is not accessible: the DarkCover above (it sits right after the WebView2 child)
    // and, since #162, every Component of a plug-in window. So the traverser must find nothing on
    // either side; JUCE then only gives the keyboard focus away:
    //   Tab:       each browser is a focus container and the cover is disabled (out of every focus
    //              list), so JUCE's WebView2 child is alone in it - nothing comes after it;
    //   Shift+Tab: each browser's parent is a focus container and the browser comes first in it
    //              (explicit focus order 1) - nothing comes before it.
    // Every WebBrowserComponent of the window gets it (the RONE Control rack has its own).
    // Only the accessibility focus order changes; keyboard focus containers are left as they are.
    static void safeTabOut (juce::Component& c)
    {
        auto* top = c.getTopLevelComponent();
        if (top == nullptr)
            return;

        std::function<void (juce::Component&)> walk = [&] (juce::Component& comp)
        {
            if (dynamic_cast<juce::WebBrowserComponent*> (&comp) != nullptr)
            {
                if (! comp.isFocusContainer())
                    comp.setFocusContainerType (juce::Component::FocusContainerType::focusContainer);
                if (comp.getExplicitFocusOrder() != 1)
                    comp.setExplicitFocusOrder (1);
                if (auto* p = comp.getParentComponent(); p != nullptr && ! p->isFocusContainer())
                    p->setFocusContainerType (juce::Component::FocusContainerType::focusContainer);
            }
            for (auto* child : comp.getChildren())
                walk (*child);
        };
        walk (*top);
    }

    // Support #162 (FL Studio, Sidechain 1.2.3, 14.11.2026): FL crashed inside uiautomationcore.dll while
    // the last RONE Sidechain instance unloaded. JUCE 8.0.4 answers Windows UI Automation for a plug-in's
    // window through a singleton (WindowsUIAWrapper) that it deletes with the DLL's last instance
    // (DeletedAtShutdown), and that destructor calls UiaDisconnectAllProviders: process-wide, every UIA
    // object of every program inside the DAW, pumping COM messages while it waits. With a UIA client
    // running (a screen reader, Voice Access, a password manager, a tablet keyboard) an incoming call
    // there read freed memory. JUCE itself makes that call only in a standalone app everywhere else
    // (AccessibilityNativeImpl), and the destructor is still unconditional in JUCE's master.
    // The singleton is made only when a UIA client asks the plug-in's window for JUCE's tree
    // (WM_GETOBJECT -> getAccessibilityHandler). Our windows are a WebView whose page WebView2 serves
    // to UIA from its own window, so JUCE's tree adds only the empty frame around it: switched off on the
    // window's top component, the question falls through to Windows, the singleton is never made, and
    // nothing is torn down at unload. A standalone app keeps it (it exits with its process).
    static void noJuceUia (juce::Component& c)
    {
        if (juce::JUCEApplicationBase::isStandaloneApp())
            return;
        if (auto* top = c.getTopLevelComponent(); top != nullptr && top->isAccessible())
            top->setAccessible (false);
    }

    // A plain child window of the plug-in's window, dark, on top. Its class uses
    // DefWindowProcW, never a function of this DLL, so a class left registered by
    // an unloaded copy of the plug-in can never call into freed code.
    static const wchar_t* nativeCoverClass()
    {
        static const bool registered = []
        {
            WNDCLASSEXW wc {};
            wc.cbSize        = sizeof (wc);
            wc.lpfnWndProc   = DefWindowProcW;
            wc.hInstance     = GetModuleHandleW (nullptr);
            wc.hbrBackground = CreateSolidBrush (RGB (0x0d, 0x0d, 0x12));
            wc.lpszClassName = L"RoneWebViewCover1";
            return RegisterClassExW (&wc) != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
        }();
        return registered ? L"RoneWebViewCover1" : nullptr;
    }

    void ensureNativeCover (HWND parent)
    {
        if (nativeCover != nullptr && (! IsWindow (nativeCover) || GetParent (nativeCover) != parent))
            destroyNativeCover();

        if (nativeCover == nullptr)
            if (const auto* cls = nativeCoverClass())
                nativeCover = CreateWindowExW (WS_EX_NOACTIVATE, cls, L"", WS_CHILD | WS_CLIPSIBLINGS,
                                               0, 0, 0, 0, parent, nullptr, GetModuleHandleW (nullptr), nullptr);
    }

    // Part 3 (27.12.2026, Test Bench: the first frame of a new window white or black in about 1 opening of 4).
    // JUCE shows the plug-in's window before it has drawn anything in it and answers WM_ERASEBKGND with
    // "done" without erasing, so until its first paint - after the host's own opening code has returned - the
    // window shows whatever its surface was made with. The timer's first tick is just as late. So the cover is
    // made here, when JUCE has made the window and not shown it yet: Windows fills it in the same call that
    // shows the plug-in's window. Larger than any plug-in (the parent clips it), because the host may still
    // size the window; the timer fits it later. The 2.5 s limit still starts at the first tick.
    void coverBeforeShown()
    {
        if (nativeCoverDone || browser == nullptr)
            return;

        if (auto* peer = browser->getPeer())
        {
            ensureNativeCover ((HWND) peer->getNativeHandle());
            if (nativeCover != nullptr)
                SetWindowPos (nativeCover, HWND_TOP, 0, 0, 8192, 8192, SWP_NOACTIVATE | SWP_SHOWWINDOW);
        }
    }

    void updateNativeCover (HWND parent)
    {
        const auto now = juce::Time::getMillisecondCounter();
        if (coverStartMs == 0)
        {
            coverStartMs = now;
            if (onShown) onShown();
        }

        if (pagePainted || now - coverStartMs > 2500)
        {
            destroyNativeCover();
            nativeCoverDone = true;
            startTimerHz (30);
            return;
        }

        ensureNativeCover (parent);

        RECT rc {};
        if (nativeCover != nullptr && GetClientRect (parent, &rc))
            SetWindowPos (nativeCover, HWND_TOP, 0, 0, rc.right, rc.bottom, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }

    void destroyNativeCover()
    {
        if (nativeCover != nullptr && IsWindow (nativeCover))
            DestroyWindow (nativeCover);
        nativeCover = nullptr;
    }

    DarkCover cover;
    CoverSizer coverSizer { cover };
    juce::Component::SafePointer<juce::Component> coveredBrowser;
    HWND nativeCover = nullptr;
    bool nativeCoverDone = true;
    juce::uint32 coverStartMs = 0;
    juce::uint32 tabOutTicks = 0;
   #endif
    bool pagePainted = false;

    void timerCallback() override
    {
       #if JUCE_WINDOWS
        if (browser == nullptr)
            return;

        auto* peer = browser->getPeer();
        if (peer == nullptr)
            return;

        const auto hwnd = (HWND) peer->getNativeHandle();
        if (! nativeCoverDone)   // also while a button is held: the cover is there from the start and must go when the page is
        {
            noJuceUia (peer->getComponent());   // the window's own component, whatever the wrapper (#162)
            updateNativeCover (hwnd);
        }

        // a held button: a drag in progress - the plug-in's or the host's - is left alone
        if ((GetAsyncKeyState (VK_LBUTTON) | GetAsyncKeyState (VK_RBUTTON) | GetAsyncKeyState (VK_MBUTTON)) & 0x8000)
            return;

        if (++tabOutTicks % 30 == 1)   // a browser added to the window later (the rack's) is covered too (#186)
            safeTabOut (peer->getComponent());

        const bool covered = coveredUnderMouse (hwnd);
        const bool hide = ! reallyShown (hwnd) || (covered && entirelyCovered (hwnd));

        if (covered && ! hide)
            passOverlays (hwnd);
        else
            releaseOverlays();

        if (hide != hiding)
        {
            hiding = hide;
            browser->setVisible (! hide);
        }
       #endif
    }

   #if JUCE_WINDOWS
    // Visible (with every ancestor), not minimised, and on some screen.
    static bool reallyShown (HWND hwnd)
    {
        if (hwnd == nullptr || ! IsWindow (hwnd) || ! IsWindowVisible (hwnd))
            return false;

        if (IsIconic (GetAncestor (hwnd, GA_ROOT)))
            return false;

        RECT r {};
        if (! GetWindowRect (hwnd, &r) || r.right <= r.left || r.bottom <= r.top)
            return false;

        return MonitorFromRect (&r, MONITOR_DEFAULTTONULL) != nullptr;
    }

    // The mouse is inside the plug-in window, but a window above it in z-order
    // (inside the host, or any other program's) holds that point.
    bool coveredUnderMouse (HWND hwnd)
    {
        POINT pt {};
        RECT mine {};
        if (! GetCursorPos (&pt) || ! GetWindowRect (hwnd, &mine) || ! PtInRect (&mine, pt))
            return false;

        return coveredAt (hwnd, pt);
    }

    // Nothing of the window shows: a grid of points over it, each under another window.
    bool entirelyCovered (HWND hwnd)
    {
        RECT r {};
        if (! GetWindowRect (hwnd, &r))
            return false;

        for (int y = 0; y < 3; ++y)
            for (int x = 0; x < 3; ++x)
                if (! coveredAt (hwnd, { r.left + 4 + (r.right - r.left - 9) * x / 2,
                                         r.top + 4 + (r.bottom - r.top - 9) * y / 2 }))
                    return false;

        return true;
    }

    bool coveredAt (HWND hwnd, POINT pt)
    {
        for (HWND level = hwnd; level != nullptr; )
        {
            for (HWND above = GetWindow (level, GW_HWNDPREV); above != nullptr; above = GetWindow (above, GW_HWNDPREV))
                if (holdsPoint (above, pt))
                    return true;

            if ((GetWindowLongPtrW (level, GWL_STYLE) & WS_CHILD) == 0)
                break;                              // the top level's siblings were the last to check

            level = GetAncestor (level, GA_PARENT);
        }

        return false;
    }

    // Clicks go through the invisible overlays over this window while it stays on
    // screen under another one. Looked up again now and then: they come and go.
    void passOverlays (HWND hwnd)
    {
        if (overlayLookup++ % 10 != 0)
            return;

        struct Search { RoneWebViewGuard* self; RECT mine; };
        Search search { this, {} };
        if (! GetWindowRect (hwnd, &search.mine))
            return;

        EnumWindows ([] (HWND w, LPARAM arg) -> BOOL
        {
            auto& s = *reinterpret_cast<Search*> (arg);
            RECT r {}, overlap {};
            const auto ex = GetWindowLongPtrW (w, GWL_EXSTYLE);
            if ((ex & WS_EX_LAYERED) != 0 && (ex & WS_EX_TRANSPARENT) == 0 && IsWindowVisible (w)
                && GetWindowRect (w, &r) && IntersectRect (&overlap, &r, &s.mine)
                && s.self->isWebView2Window (w))
            {
                SetWindowLongPtrW (w, GWL_EXSTYLE, ex | WS_EX_TRANSPARENT);
                s.self->passingOverlays.insert (w);
            }
            return TRUE;
        }, (LPARAM) &search);
    }

    void releaseOverlays()
    {
        overlayLookup = 0;
        for (auto w : passingOverlays)
            if (IsWindow (w))
                SetWindowLongPtrW (w, GWL_EXSTYLE, GetWindowLongPtrW (w, GWL_EXSTYLE) & ~(LONG_PTR) WS_EX_TRANSPARENT);
        passingOverlays.clear();
    }

    // A window that really is on screen at pt and would take a click there.
    bool holdsPoint (HWND w, POINT pt)
    {
        if (! IsWindowVisible (w))
            return false;

        RECT r {};
        if (! GetWindowRect (w, &r) || ! PtInRect (&r, pt))
            return false;

        const auto ex = GetWindowLongPtrW (w, GWL_EXSTYLE);
        if ((ex & WS_EX_LAYERED) != 0 && (ex & WS_EX_TRANSPARENT) != 0)
            return false;                           // click-through overlays

        if ((GetWindowLongPtrW (w, GWL_STYLE) & WS_CHILD) == 0)
        {
            if (IsIconic (w) || isCloaked (w))
                return false;                       // minimised, or on another virtual desktop

            if ((ex & WS_EX_TOPMOST) != 0)
                return false;                       // menus, tooltips, the taskbar: above the overlay, they take their own clicks

            if (isWebView2Window (w))
                return false;                       // the invisible overlays themselves (ours or another plug-in's)

            if (isDropOverlay (w))
                return false;                       // the plug-in's own file-drop layer, part of the page

            if ((ex & WS_EX_LAYERED) != 0 && ! layeredAndSeen (w))
                return false;                       // a screen-wide overlay (NVIDIA, Discord, Steam): clicks go through it
        }

        // a window with a region (rounded / shaped) only holds what its region holds
        HRGN rgn = CreateRectRgn (0, 0, 0, 0);
        const int kind = GetWindowRgn (w, rgn);
        bool inside = true;
        if (kind == SIMPLEREGION || kind == COMPLEXREGION)
            inside = PtInRegion (rgn, pt.x - r.left, pt.y - r.top) != 0;
        DeleteObject (rgn);
        return inside;
    }

    // The sample plug-ins (Iron, Stutter, Reverse Reverb) lay a window of their
    // own over the page to take file drops and the drag-out: a top-level popup
    // in this process, class "<Plugin>DropOverlay", alpha 1, passing every click
    // on to the WebView. It is the plug-in, not something covering it - counting
    // it hid the page the moment the mouse came over it, and the window went
    // black (Alex 2026-10-28, Live 12 and Studio One, 1.0.12 / 1.7.2 / 1.2.8).
    static bool isDropOverlay (HWND w)
    {
        DWORD pid = 0;
        GetWindowThreadProcessId (w, &pid);
        if (pid != GetCurrentProcessId())
            return false;

        wchar_t cls[128] = {};
        if (GetClassNameW (w, cls, 128) <= 0)
            return false;

        return juce::String (cls).endsWith ("DropOverlay");
    }

    // A layered window of another program only covers us when it is drawn with
    // one visible opacity (SetLayeredWindowAttributes, LWA_ALPHA above 0). The
    // screen-wide overlays of the GPU driver, Discord, Steam or the game bar draw
    // per pixel (UpdateLayeredWindow): Windows hands the mouse through wherever
    // they are clear, which is almost everywhere. Counting them blacked out the
    // page on any machine running one (found beside the DropOverlay case, NVIDIA
    // Overlay over the whole desktop). A layered window can't be asked for its
    // pixel under the mouse, so per-pixel ones are left out; a real app window
    // that draws per pixel is rare, and missing it only means the old FL catch.
    static bool layeredAndSeen (HWND w)
    {
        BYTE alpha = 0;
        DWORD flags = 0;
        if (! GetLayeredWindowAttributes (w, nullptr, &alpha, &flags))
            return false;                           // per pixel (UpdateLayeredWindow)

        return (flags & LWA_ALPHA) == 0 || alpha > 0;
    }

    static bool isCloaked (HWND w)
    {
        using Fn = HRESULT (WINAPI*) (HWND, DWORD, PVOID, DWORD);
        static const auto fn = []
        {
            const auto dwm = LoadLibraryW (L"dwmapi.dll");
            return dwm != nullptr ? (Fn) (void*) GetProcAddress (dwm, "DwmGetWindowAttribute") : (Fn) nullptr;
        }();

        DWORD cloaked = 0;
        return fn != nullptr && SUCCEEDED (fn (w, 14 /* DWMWA_CLOAKED */, &cloaked, sizeof (cloaked))) && cloaked != 0;
    }

    // Belongs to a WebView2 browser process (msedgewebview2.exe). Cached per process id.
    bool isWebView2Window (HWND w)
    {
        DWORD pid = 0;
        GetWindowThreadProcessId (w, &pid);
        if (pid == 0 || pid == GetCurrentProcessId())
            return false;

        if (processCache.size() > 256)
            processCache.clear();

        if (const auto it = processCache.find (pid); it != processCache.end())
            return it->second;

        bool isWebView = false;
        if (const auto proc = OpenProcess (PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid))
        {
            wchar_t path[MAX_PATH] = {};
            DWORD len = MAX_PATH;
            if (QueryFullProcessImageNameW (proc, 0, path, &len))
                isWebView = juce::String (path).endsWithIgnoreCase ("msedgewebview2.exe");
            CloseHandle (proc);
        }

        processCache[pid] = isWebView;
        return isWebView;
    }

    std::map<DWORD, bool> processCache;
    std::set<HWND> passingOverlays;
    int overlayLookup = 0;
   #endif

    // A SafePointer, not a plain pointer: the guard is declared before the WebView it
    // watches, so the WebView dies first, and detach() at the guard's own end must not
    // call setVisible (true) on it when the window was hidden at that moment (a
    // minimised or background window whose plug-in is removed or whose project closes).
    juce::Component::SafePointer<juce::WebBrowserComponent> browser;
    bool hiding = false;

    JUCE_DECLARE_NON_COPYABLE (RoneWebViewGuard)
};
