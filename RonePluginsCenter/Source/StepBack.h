#pragma once

#include <JuceHeader.h>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#endif

// ============================================================================
// StepBack - the Center makes room for the app it has just opened.
//
// RONE VST MANAGER is a program of its own, with its own window. That window is
// dark, has no Windows frame and opens in the middle of the screen - right on
// top of the Center, so it looked like a page inside it (Liran 21.12.2026: "it
// opened inside the Center's own window; it should open outside"). So once the
// app's window stands over the Center and hides a good part of it, the Center
// goes down to the taskbar and the app stands alone. Beside it, on another
// screen, or as its narrow side strip: the Center stays where it is.
//
// Windows only: on the Mac every window has its own shadow and title bar.
// ============================================================================
class StepBack : private juce::Timer
{
public:
    /** Call right before `exe` is started (or asked to show itself, when it runs already). */
    void whenOver (const juce::File& exe, juce::Component& center)
    {
       #if JUCE_WINDOWS
        AllowSetForegroundWindow (ASFW_ANY);   // a copy that is already running may come to the front
        app    = exe;
        window = center.getTopLevelComponent();
        left   = 80;                           // 8 s: a cold start on a slow disk
        startTimer (100);
       #else
        juce::ignoreUnused (exe, center);
       #endif
    }

    /** True when `front` lies mostly over `back` and hides a good part of it. */
    static bool hides (juce::Rectangle<int> front, juce::Rectangle<int> back)
    {
        const auto area = [] (juce::Rectangle<int> r) { return (double) r.getWidth() * (double) r.getHeight(); };
        const auto over = area (front.getIntersection (back));
        return over > 0.35 * area (front) && over > 0.3 * area (back);
    }

private:
    void timerCallback() override
    {
       #if JUCE_WINDOWS
        auto* w = window.getComponent();
        auto* peer = w != nullptr ? w->getPeer() : nullptr;
        if (peer == nullptr || --left <= 0 || peer->isMinimised())
        {
            stopTimer();
            return;
        }

        Look look { (HWND) peer->getNativeHandle(), app, {}, false };
        RECT r {};
        if (! GetWindowRect (look.center, &r))
            return;
        look.bounds = toRect (r);
        EnumWindows (nextWindow, (LPARAM) &look);

        if (look.found)
        {
            stopTimer();
            peer->setMinimised (true);
        }
       #endif
    }

   #if JUCE_WINDOWS
    struct Look
    {
        HWND center;
        const juce::File& app;
        juce::Rectangle<int> bounds;
        bool found;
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
        if (! IsWindowVisible (hwnd) || IsIconic (hwnd) || ! GetWindowRect (hwnd, &r) || ! hides (toRect (r), look.bounds))
            return TRUE;

        look.found = belongsTo (hwnd, look.app);
        return look.found ? FALSE : TRUE;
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
    int left = 0;
};
