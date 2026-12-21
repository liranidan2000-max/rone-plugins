#pragma once

#include <JuceHeader.h>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#endif

// ============================================================================
// BesideCenter - an app opened from the Center stands beside it, not on it.
//
// RONE VST MANAGER is a program of its own, but its window is dark, has no
// Windows frame, is almost the Center's size and opens in the middle of the
// screen - exactly over the Center. So it read as a page of the Center (Liran
// 21.12.2026, twice: "it still opens in the same window; it should open as
// another program"). Sending the Center to the taskbar made it worse: one
// window went, the other came in its place.
//
// Now both stay open: once the app's window stands over the Center, it moves
// next to it, and the Center makes room only as far as it must. A screen too
// narrow for both: the Center on the left edge, the app on the right edge and
// lower, so both title bars are in sight.
//
// Windows only: another program's window cannot be moved on a Mac, and there
// the menu bar and the Dock name the app in front.
// ============================================================================
class BesideCenter : private juce::Timer
{
public:
    struct Places { juce::Rectangle<int> center, app; };

    /** Where the two windows go inside `work` (one screen without its taskbar). Sizes never change. */
    static Places place (juce::Rectangle<int> center, juce::Rectangle<int> app, juce::Rectangle<int> work, int gap)
    {
        const auto inside = [&work] (juce::Rectangle<int> r)
        {
            r.setX (juce::jmax (work.getX(), juce::jmin (r.getX(), work.getRight()  - r.getWidth())));
            r.setY (juce::jmax (work.getY(), juce::jmin (r.getY(), work.getBottom() - r.getHeight())));
            return r;
        };

        const bool fits = center.getWidth() + gap + app.getWidth() <= work.getWidth();
        if (fits)
        {
            const auto level = app.withY (center.getCentreY() - app.getHeight() / 2);
            if (work.getRight() - center.getRight() - gap >= app.getWidth())
                return { center, inside (level.withX (center.getRight() + gap)) };
            if (center.getX() - work.getX() - gap >= app.getWidth())
                return { center, inside (level.withRightX (center.getX() - gap)) };

            // The app at the right edge, the Center just clear of it.
            const auto right = inside (level.withRightX (work.getRight()));
            return { inside (center.withRightX (right.getX() - gap)), right };
        }

        return { inside (center.withPosition (work.getPosition())),
                 inside (app.withRightX (work.getRight()).withY (work.getY() + 2 * gap)) };
    }

    /** True when `front` stands on a part of `back` that matters (not an edge, not the narrow side strip beside it). */
    static bool covers (juce::Rectangle<int> front, juce::Rectangle<int> back)
    {
        const auto area = [] (juce::Rectangle<int> r) { return (double) r.getWidth() * (double) r.getHeight(); };
        return area (front) > 0.35 * area (back) && area (front.getIntersection (back)) > 0.08 * area (back);
    }

    /** Call right before `exe` is started (or asked to show itself, when it runs already). */
    void whenOver (const juce::File& exe, juce::Component& center)
    {
       #if JUCE_WINDOWS
        AllowSetForegroundWindow (ASFW_ANY);   // a copy that is already running may come to the front
        app    = exe;
        window = center.getTopLevelComponent();
        until  = juce::Time::getMillisecondCounter() + 20000;   // a cold start, with the app's own intro
        startTimer (25);
       #else
        juce::ignoreUnused (exe, center);
       #endif
    }

private:
    void timerCallback() override
    {
       #if JUCE_WINDOWS
        auto* w = window.getComponent();
        auto* peer = w != nullptr ? w->getPeer() : nullptr;
        if (peer == nullptr || juce::Time::getMillisecondCounter() > until || peer->isMinimised())
        {
            stopTimer();
            return;
        }

        Look look { (HWND) peer->getNativeHandle(), app, {}, nullptr, {} };
        RECT r {};
        if (! GetWindowRect (look.center, &r))
            return;
        look.bounds = toRect (r);
        EnumWindows (nextWindow, (LPARAM) &look);
        if (look.found == nullptr)
            return;

        stopTimer();

        // A Center that fills the screen goes back to its own size first: over a full screen
        // any window looks like a part of it.
        if (IsZoomed (look.center))
        {
            ShowWindow (look.center, SW_SHOWNOACTIVATE);
            if (GetWindowRect (look.center, &r))
                look.bounds = toRect (r);
        }

        MONITORINFO screen {};
        screen.cbSize = sizeof (screen);
        if (! GetMonitorInfoW (MonitorFromWindow (look.center, MONITOR_DEFAULTTONEAREST), &screen))
            return;

        // Real pixels all the way: the two windows may count in different scales.
        const int gap = juce::roundToInt (20.0 * peer->getPlatformScaleFactor());
        const auto to = place (look.bounds, look.foundBounds, toRect (screen.rcWork), gap);
        const auto move = [] (HWND hwnd, juce::Rectangle<int> r2)
        {
            SetWindowPos (hwnd, nullptr, r2.getX(), r2.getY(), 0, 0,
                          SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS);
        };
        move (look.found, to.app);
        if (to.center != look.bounds)
            move (look.center, to.center);
       #endif
    }

   #if JUCE_WINDOWS
    struct Look
    {
        HWND center;
        const juce::File& app;
        juce::Rectangle<int> bounds;
        HWND found;
        juce::Rectangle<int> foundBounds;
    };

    static juce::Rectangle<int> toRect (const RECT& r)
    {
        return juce::Rectangle<int>::leftTopRightBottom (r.left, r.top, r.right, r.bottom);
    }

    /** From the top window down, until the Center itself: only what stands over it counts. */
    static BOOL CALLBACK nextWindow (HWND hwnd, LPARAM data)
    {
        auto& look = *(Look*) data;
        if (hwnd == look.center)
            return FALSE;

        RECT r {};
        if (! IsWindowVisible (hwnd) || IsIconic (hwnd) || ! GetWindowRect (hwnd, &r)
             || ! covers (toRect (r), look.bounds) || ! belongsTo (hwnd, look.app))
            return TRUE;

        look.found = hwnd;
        look.foundBounds = toRect (r);
        return FALSE;
    }

    static bool belongsTo (HWND hwnd, const juce::File& exe)
    {
        DWORD pid = 0;
        GetWindowThreadProcessId (hwnd, &pid);
        HANDLE process = pid != 0 ? OpenProcess (PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid) : nullptr;
        if (process == nullptr)
            return false;

        wchar_t path[1024] {};
        DWORD length = 1024;
        const bool ok = QueryFullProcessImageNameW (process, 0, path, &length) != 0;
        CloseHandle (process);
        return ok && juce::String (path).equalsIgnoreCase (exe.getFullPathName());
    }
   #endif

    juce::File app;
    juce::Component::SafePointer<juce::Component> window;
    juce::uint32 until = 0;
};
