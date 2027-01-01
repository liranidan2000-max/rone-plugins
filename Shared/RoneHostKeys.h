#pragma once

// ============================================================================
// RoneHostKeys - a key the plug-in has no use for reaches the DAW.
//
// Support 0C03FCC0 (Nikolay, Cubase 15, 30.12.2026, "on any Rone plug in"): after a
// knob was turned the space bar did nothing until the project window was clicked.
//
// Why: a click into the page gives the keyboard to WebView2's own window
// (msedgewebview2.exe), and whatever the page does not use ends there. A native JUCE
// window does better: HWNDComponentPeer posts every key nobody took to the window the
// host gave us (forwardMessageToParent, juce_Windowing_windows.cpp). This does the same
// for the page: what the page leaves alone is posted to that same window.
//
// The page comes first. It keeps:
//   - every key while a text field (or a <select>) has the focus,
//   - every key it used (preventDefault or stopPropagation in its own handlers:
//     arrows on a knob, Ctrl+Z where the plug-in has an undo),
//   - Esc (closes our panels: a host may close the whole window on it), Tab, and
//     anything with Alt or the Windows key,
//   - Delete, Backspace and Ctrl+C / X / V: in the project they delete and paste,
//     and whoever presses them over a plug-in did not mean that,
//   - arrows, Home, End, Page Up / Down on a native slider.
// One thing is taken away from it: Space and Enter on a button that was CLICKED. The
// browser would press that button again, which is never what the space bar is for in a
// DAW. A button reached with Tab still answers to both.
//
// Windows only. On macOS WKWebView is a view inside the host's own window and hands
// unused keys up by itself as far as AppKit does; not measured, not touched.
//
// Part of RoneWebViewGuard::withPaintSignal, so every WebView plug-in has it.
// Test: Shared/tests/host-keys. Plain ES5 (old WebViews).
// ============================================================================

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_gui_basics/juce_gui_basics.h>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#endif

namespace RoneHostKeys
{
    inline const char* script()
    {
        return R"RONEKEYS(
(function () {
  if (window.__roneHostKeys || location.protocol === 'about:') return;
  window.__roneHostKeys = true;
  var held = {};                     // the keys the DAW was told are down, by code
  var last = null;                   // the listener that waits for the end of the current key
  var NOT_TYPED = / (range|checkbox|radio|button|submit|reset|color|file|image) /;

  function typing(el) {
    if (!el || !el.tagName) return false;
    if (el.isContentEditable || el.tagName === 'TEXTAREA' || el.tagName === 'SELECT') return true;
    return el.tagName === 'INPUT' && !el.readOnly && !el.disabled && !NOT_TYPED.test(' ' + el.type + ' ');
  }
  function pages(e) {                // never the DAW's
    var k = e.keyCode;
    return e.isComposing || !k || k === 229 || e.altKey || e.metaKey
        || k === 27 || k === 9                            // Esc, Tab
        || (k >= 16 && k <= 18) || k === 20 || k === 91 || k === 92 || k === 93 || k === 144 || k === 145
        || k === 8 || k === 46                            // Backspace, Delete: would delete what is selected in the project
        || (e.ctrlKey && (k === 67 || k === 86 || k === 88))    // copy, paste, cut (RONE Hook pastes chords)
        || (k >= 33 && k <= 40 && e.target && e.target.type === 'range');
  }
  function send(e, down) {
    var far = /^(Arrow|Home|End|Insert|PageUp|PageDown|NumpadEnter|NumpadDivide)/.test(e.code);
    try { window.__JUCE__.backend.emitEvent('roneHostKey', { vk: e.keyCode, far: far, down: down, again: !!e.repeat, ctrl: !!e.ctrlKey, shift: !!e.shiftKey }); } catch (x) {}
  }
  function give(e) {
    e.preventDefault();              // and the browser does nothing of its own with it (scroll, reload, find, zoom)
    held[e.code] = e.keyCode;
    send(e, true);
  }
  // How the focus got where it is: the mouse or Tab. Not :focus-visible, which answers by the last
  // key pressed anywhere and called a clicked button a Tab one (the test found it).
  var byTab = false;
  window.addEventListener('pointerdown', function () { byTab = false; }, true);
  function clicked(el) { return !byTab && !!el && el !== document.body && el !== document.documentElement; }

  window.addEventListener('keydown', function (e) {
    if (last) { window.removeEventListener('keydown', last); last = null; }
    if (!e.isTrusted) return;
    if (e.keyCode === 9) byTab = true;
    if (typing(e.target) || pages(e)) return;

    if ((e.keyCode === 32 || e.keyCode === 13) && clicked(e.target)) {
      // asked again without the button: a page with a Space of its own (RONE Reel's play) still gets it
      e.stopImmediatePropagation();
      var bare = new KeyboardEvent('keydown', { key: e.key, code: e.code, location: e.location, repeat: e.repeat,
                                                ctrlKey: e.ctrlKey, shiftKey: e.shiftKey, bubbles: true, cancelable: true });
      if (document.body.dispatchEvent(bare)) give(e); else e.preventDefault();
      return;
    }

    // on a button reached with Tab the browser presses it: that is a use, though nobody says so
    if ((e.keyCode === 32 || e.keyCode === 13) && e.target !== document.body && e.target !== document.documentElement) return;

    // Added now, so it runs after every listener of the page, those on window too. A page that
    // stops the event keeps the key: this never runs, and the next key removes it.
    last = function (ev) {
      window.removeEventListener('keydown', last); last = null;
      if (ev === e && !ev.defaultPrevented) give(ev);
    };
    window.addEventListener('keydown', last);
  }, true);

  window.addEventListener('keyup', function (e) {
    if (!(e.code in held)) return;
    delete held[e.code];
    e.preventDefault();              // no click on a focused button
    send(e, false);
  }, true);

  // the keyboard went elsewhere with a key down: the DAW must not keep it held
  window.addEventListener('blur', function () {
    for (var c in held) send({ keyCode: held[c], code: c }, false);
    held = {};
  });
})();
)RONEKEYS";
    }

    // The message a key press has in Windows: repeat count, scan code, the far-key bit,
    // was down / is going up.
    inline juce::int64 messageBits (int scanCode, bool farKey, bool down, bool again)
    {
        return (juce::int64) (1u | ((juce::uint32) (scanCode & 0xff) << 16)
                                 | (farKey ? 1u << 24 : 0u)
                                 | (again || ! down ? 1u << 30 : 0u)
                                 | (down ? 0u : 1u << 31));
    }

    // To the window the host gave us, exactly where JUCE sends the keys of a native window.
    inline void toHost (juce::Component* browser, const juce::var& key)
    {
       #if JUCE_WINDOWS
        if (browser == nullptr || juce::JUCEApplicationBase::isStandaloneApp())
            return;

        auto* peer = browser->getPeer();
        const int vk = (int) key.getProperty ("vk", 0);
        if (peer == nullptr || vk < 8 || vk > 254)
            return;

        const auto hwnd = (HWND) peer->getNativeHandle();
        if ((GetWindowLongPtrW (hwnd, GWL_STYLE) & WS_CHILD) == 0)
            return;                                     // a window of our own: GetParent would be its owner

        auto host = GetParent (hwnd);

        // FL Studio: the panel it gives a plug-in takes no keys, the window around it does
        // (measured in FL Studio 2026 on 01.01.2027: Space to the panel = nothing, to this form = play).
        const auto outer = GetAncestor (hwnd, GA_ROOT);
        wchar_t name[32] = {};
        if (outer != nullptr && GetClassNameW (outer, name, 32) > 0 && wcscmp (name, L"TPluginForm") == 0)
            host = outer;

        if (host != nullptr)
        {
            const bool down = (bool) key.getProperty ("down", false);

            // The DAW reads Ctrl and Shift by itself when the key reaches it. Already let go by now
            // (a busy moment): Ctrl+S would arrive as S and solo a track. Better no key than another one.
            const auto isDown = [] (int k) { return (GetKeyState (k) & 0x8000) != 0; };
            if (down && (isDown (VK_CONTROL) != (bool) key.getProperty ("ctrl", false)
                         || isDown (VK_SHIFT) != (bool) key.getProperty ("shift", false)))
                return;

            const auto bits = messageBits ((int) MapVirtualKeyW ((UINT) vk, MAPVK_VK_TO_VSC),
                                           (bool) key.getProperty ("far", false), down,
                                           (bool) key.getProperty ("again", false));
            PostMessageW (host, down ? WM_KEYDOWN : WM_KEYUP, (WPARAM) vk, (LPARAM) bits);
        }
       #else
        juce::ignoreUnused (browser, key);
       #endif
    }
}
