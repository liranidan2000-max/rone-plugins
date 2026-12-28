# Fixes to the JUCE a product fetches, applied to the fetched sources at configure time.
# Shared/RoneBuildHooks.cmake calls rone_apply_juce_fixes() at the end of the configure of
# every macOS release build, so no plugin's own CMakeLists changes. Each fix is idempotent
# (a marker line), does nothing on a JUCE that already carries it, and fails the configure
# when JUCE's code no longer matches - a JUCE bump can never silently drop a fix. (Same way
# as RoneStucker/cmake/JuceCoreAudioCombinerFix.cmake.)
#
# ---------------------------------------------------------------------------------------
# 1. macOS: a WebView plugin no longer takes the DAW down when its window closes while the
#    page is still asking for a file (support #133: RONE Clipper 1.0.12 in FL Studio,
#    macOS 26, EXC_CRASH SIGABRT; resolved to std::__throw_bad_function_call inside
#    JUCE's webView:startURLSchemeTask:).
#
#    JUCE 8.0.4: the WKWebView's delegate holds a raw pointer to the DelegateConnector that
#    lives in WKWebViewImpl. The delegate is also the page's script-message handler and its
#    juce:// scheme handler, both retained by the WKWebViewConfiguration, so it outlives
#    the impl - and ~WKWebViewImpl never clears the pointer. A resource request (or a
#    message) that WebKit delivers after the editor died calls through the dead connector:
#    a destroyed std::function, std::bad_function_call, nothing catches it, abort() in the
#    host. Every RONE plugin on JUCE 8.0.4 has it; the Center, the Analyzer, the Flanger
#    and VST MANAGER are on 8.0.12, where JUCE fixed it the same way: the destructor
#    clears the pointer and the handlers check it.
# ---------------------------------------------------------------------------------------

function(rone_fix_juce_webview_teardown juce_src_dir)
    set(_file "${juce_src_dir}/modules/juce_gui_extra/native/juce_WebBrowserComponent_mac.mm")
    if(NOT EXISTS "${_file}")
        message(STATUS "RoneJuceFixes: no ${_file} - nothing to fix")
        return()
    endif()

    file(READ "${_file}" _src)

    set(_marker "RONE: the delegate lets go of the connector")
    string(FIND "${_src}" "${_marker}" _done)
    if(NOT _done EQUAL -1)
        return()
    endif()

    # JUCE's own fix (8.0.12 has it)
    string(FIND "${_src}" "WebViewDelegateClass::setConnector (webViewDelegate.get(), nullptr)" _upstream)
    if(NOT _upstream EQUAL -1)
        message(STATUS "RoneJuceFixes: this JUCE already clears the WebView delegate's connector")
        return()
    endif()

    set(_old_destructor [=[
    ~WKWebViewImpl() override
    {
        setView (nil);
]=])
    set(_new_destructor [=[
    ~WKWebViewImpl() override
    {
        // RONE: the delegate lets go of the connector (support #133). WebKit keeps the
        // delegate alive as the page's message and juce:// handler, and it called
        // through this object after it was gone. As in JUCE 8.0.12.
        WebViewDelegateClass::setConnector (webViewDelegate.get(), nullptr);

        setView (nil);
]=])

    set(_old_message [=[
                   [] (id self, SEL, id, id message)
                   {
                       const auto object = fromObject ([message body]);
]=])
    set(_new_message [=[
                   [] (id self, SEL, id, id message)
                   {
                       if (getConnector (self) == nullptr)   // RONE: the editor is gone (support #133)
                           return;

                       const auto object = fromObject ([message body]);
]=])

    set(_old_resource [=[
                   [] (id self, SEL, id, id urlSchemeTask)
                   {
                       const auto request = [urlSchemeTask request];
]=])
    set(_new_resource [=[
                   [] (id self, SEL, id, id urlSchemeTask)
                   {
                       if (getConnector (self) == nullptr)   // RONE: the editor is gone (support #133)
                       {
                           [urlSchemeTask didFailWithError: [NSError errorWithDomain: NSURLErrorDomain
                                                                                code: NSURLErrorCancelled
                                                                            userInfo: nil]];
                           return;
                       }

                       const auto request = [urlSchemeTask request];
]=])

    # JUCE keeps this file with CRLF; compare and write with LF only
    string(REPLACE "\r\n" "\n" _src "${_src}")

    foreach(_part destructor message resource)
        string(REPLACE "\r\n" "\n" _old_${_part} "${_old_${_part}}")
        string(REPLACE "\r\n" "\n" _new_${_part} "${_new_${_part}}")

        string(FIND "${_src}" "${_old_${_part}}" _at)
        string(FIND "${_src}" "${_old_${_part}}" _last REVERSE)
        if(_at EQUAL -1 OR NOT _at EQUAL _last)
            message(FATAL_ERROR "RoneJuceFixes: JUCE's WKWebView code changed (the ${_part} part matches "
                                "no place, or more than one) - re-check the fix for support #133 in ${_file}")
        endif()
        string(REPLACE "${_old_${_part}}" "${_new_${_part}}" _src "${_src}")
    endforeach()

    file(WRITE "${_file}" "${_src}")
    message(STATUS "RoneJuceFixes: patched ${_file} (WebView teardown, support #133)")
endfunction()

# ---------------------------------------------------------------------------------------
# 2. macOS standalone: an audio device change (headphones in/out, AirPods) no longer crashes
#    the app (Stucker #142, Sidechain #203, Clipper #207: three reports of one JUCE race).
#    CoreAudio's HAL thread runs AudioIODeviceCombiner::restartAsync, which closed the devices
#    right there while the message thread was inside start() / close(): with #207 it called
#    audioDeviceStopped() on start()'s own stack object. Now it only starts a timer; the close
#    and the reopen run on the message thread. The same text as RoneStucker / RoneSidechain /
#    RoneClipper cmake/JuceCoreAudioCombinerFix.cmake (the marker keeps it from running twice).
#    JUCE 8.0.12 has the same code; JUCE 9 rewrote it.
# ---------------------------------------------------------------------------------------

function(rone_fix_juce_coreaudio_combiner juce_src_dir)
    set(_file "${juce_src_dir}/modules/juce_audio_devices/native/juce_CoreAudio_mac.cpp")
    if(NOT EXISTS "${_file}")
        message(STATUS "RoneJuceFixes: no ${_file} - nothing to fix")
        return()
    endif()

    file(READ "${_file}" _src)

    set(_marker "RONE: combiner restart runs on the message thread")
    string(FIND "${_src}" "${_marker}" _done)
    if(NOT _done EQUAL -1)
        return()
    endif()

    set(_old_restart [=[
    void restartAsync() override
    {
        {
            const ScopedLock sl (closeLock);

            if (active)
            {
                if (callback != nullptr)
                    previousCallback = callback;

                close();
            }
        }

        startTimer (100);
    }
]=])
    set(_new_restart [=[
    // RONE: combiner restart runs on the message thread (crash report #142).
    // CoreAudio calls this on its HAL thread; closing the devices here raced the
    // message thread closing them for a device-list change.
    void restartAsync() override
    {
        startTimer (100);
    }
]=])

    set(_old_timer [=[
    void timerCallback() override
    {
        stopTimer();

        restart (previousCallback);
    }
]=])
    set(_new_timer [=[
    void timerCallback() override
    {
        stopTimer();

        {
            const ScopedLock sl (closeLock);

            if (active)
            {
                if (callback != nullptr)
                    previousCallback = callback;

                close();
            }
        }

        restart (previousCallback);
    }
]=])

    # Git may check out JUCE or this file with CRLF - compare with LF only
    string(REPLACE "\r\n" "\n" _src "${_src}")

    foreach(_part restart timer)
        string(REPLACE "\r\n" "\n" _old_${_part} "${_old_${_part}}")
        string(REPLACE "\r\n" "\n" _new_${_part} "${_new_${_part}}")
        string(FIND "${_src}" "${_old_${_part}}" _at)
        if(_at EQUAL -1)
            message(FATAL_ERROR "RoneJuceFixes: JUCE's AudioIODeviceCombiner changed "
                                "(no match for ${_part}) - re-check the fix for crash report #142 in ${_file}")
        endif()
        string(REPLACE "${_old_${_part}}" "${_new_${_part}}" _src "${_src}")
    endforeach()

    file(WRITE "${_file}" "${_src}")
    message(STATUS "RoneJuceFixes: patched ${_file} (CoreAudio combiner, support #207)")
endfunction()

# ---------------------------------------------------------------------------------------
# 3. macOS AU in Ableton Live: a key pressed while the plugin window is in front no longer
#    takes Live down.
#    - support #210: RONE Sidechain 1.2.5 AU, Live 12.4.16, build 451, arm64:
#      JuceAU::EditorCompHolder::keyPressed + 0xc8 = [hostWindow makeFirstResponder: view]
#      on Live's window, read BEFORE Live got the key and freed by it.
#    - support #223: the same plugin, Live 12.4.6, build 461 (which had the #210 fix):
#      keyPressed + 0xc0 = [view superview] AFTER keyDown - now our own view was freed.
#
#    For Live only, JUCE passes every key on to Live's own view (so the space bar still
#    plays). When the key makes Live close or rebuild the plugin window, Live's keyDown
#    deletes this editor, and our view and Live's window go with it; every message to
#    them after keyDown is a message to a freed object, which traps in libobjc. JUCE
#    8.0.12 only re-reads Live's window (= the #210 fix), so it still has the #223 crash.
#    Now: our view is kept alive until the event is done, and nothing more is touched
#    when the editor is gone. Applied to 8.0.4, to 8.0.4 with the #210 fix, and to 8.0.12.
# ---------------------------------------------------------------------------------------

function(rone_fix_juce_au_live_keys juce_src_dir)
    set(_file "${juce_src_dir}/modules/juce_audio_plugin_client/juce_audio_plugin_client_AU_1.mm")
    if(NOT EXISTS "${_file}")
        message(STATUS "RoneJuceFixes: no ${_file} - nothing to fix")
        return()
    endif()

    file(READ "${_file}" _src)

    set(_marker "RONE: Live's keyDown may delete this editor")
    string(FIND "${_src}" "${_marker}" _done)
    if(NOT _done EQUAL -1)
        return()
    endif()

    # JUCE 8.0.4 as it comes
    set(_old_juce804 [=[
                        auto* view = (NSView*) getWindowHandle();
                        auto* hostView = [view superview];
                        auto* hostWindow = [hostView window];

                        [hostWindow makeFirstResponder: hostView];
                        [hostView keyDown: currentEvent];
                        [hostWindow makeFirstResponder: view];
]=])
    # JUCE 8.0.4 with the #210 fix (a JUCE folder this function patched before #223)
    set(_old_rone210 [=[
                        auto* view = (NSView*) getWindowHandle();
                        auto* hostView = [view superview];

                        [[hostView window] makeFirstResponder: hostView];
                        [hostView keyDown: currentEvent];

                        // RONE: Live may close the window on that key (support #210). Read it
                        // again, as JUCE 8.0.12 does: the one read before keyDown can be freed.
                        if ((hostView = [view superview]))
                            if (auto* hostWindow = [hostView window])
                                [hostWindow makeFirstResponder: view];
]=])
    # JUCE 8.0.12
    set(_old_juce8012 [=[
                        auto* view = (NSView*) getWindowHandle();
                        auto* hostView = [view superview];

                        [[hostView window] makeFirstResponder: hostView];
                        [hostView keyDown: currentEvent];

                        if ((hostView = [view superview]))
                            if (auto* hostWindow = [hostView window])
                                [hostWindow makeFirstResponder: view];
]=])
    set(_new_keys [=[
                        auto* view = (NSView*) getWindowHandle();
                        auto* hostView = [view superview];

                        // RONE: Live's keyDown may delete this editor (support #210, #223): when
                        // the key closes or rebuilds the plugin window, our view and Live's
                        // window are freed inside keyDown. Keep our view alive until this event
                        // is done, and touch nothing more when the editor is gone.
                        [[view retain] autorelease];
                        const Component::SafePointer<Component> editorStillThere (this);

                        [[hostView window] makeFirstResponder: hostView];
                        [hostView keyDown: currentEvent];

                        if (editorStillThere != nullptr)
                            if ((hostView = [view superview]))
                                if (auto* hostWindow = [hostView window])
                                    [hostWindow makeFirstResponder: view];
]=])

    string(REPLACE "\r\n" "\n" _src "${_src}")
    string(REPLACE "\r\n" "\n" _new_keys "${_new_keys}")
    set(_hits 0)
    foreach(_v juce804 rone210 juce8012)
        string(REPLACE "\r\n" "\n" _old "${_old_${_v}}")
        string(FIND "${_src}" "${_old}" _at)
        if(NOT _at EQUAL -1)
            string(FIND "${_src}" "${_old}" _last REVERSE)
            if(NOT _at EQUAL _last)
                message(FATAL_ERROR "RoneJuceFixes: JUCE's AU keyPressed for Live is there twice "
                                    "- re-check the fix for support #223 in ${_file}")
            endif()
            string(REPLACE "${_old}" "${_new_keys}" _src "${_src}")
            math(EXPR _hits "${_hits} + 1")
            set(_which "${_v}")
        endif()
    endforeach()
    if(NOT _hits EQUAL 1)
        message(FATAL_ERROR "RoneJuceFixes: JUCE's AU keyPressed for Live changed "
                            "- re-check the fix for support #210 / #223 in ${_file}")
    endif()

    file(WRITE "${_file}" "${_src}")
    message(STATUS "RoneJuceFixes: patched ${_file} (AU keys in Live, support #210 + #223, was ${_which})")
endfunction()

# ---------------------------------------------------------------------------------------
# 4. Windows: FL Studio no longer dies when a plugin window is clicked (support #247 Reverb,
#    #248 + #249 Stutter, #250 Rise: stack overflow 0xC00000FD in FL64, the stack a loop of
#    HWNDComponentPeer::windowProc <-> peerWindowProc through IMM32).
#
#    JUCE 8.0.4 takes keyboard focus on mouse down; Windows sends the window
#    WM_IME_SETCONTEXT and JUCE answers with ImmIsUIMessage (h, ...), which sends the same
#    message to the same window. Under FL Studio nothing breaks the loop and the stack runs
#    out (Shared/tests/crash-guard/fl-test/README.md). JUCE 8.0.12 has `break` there: the
#    message then goes on to DefWindowProc with the composition window bit cleared. Same here.
# ---------------------------------------------------------------------------------------

function(rone_fix_juce_ime_setcontext juce_src_dir)
    set(_file "${juce_src_dir}/modules/juce_gui_basics/native/juce_Windowing_windows.cpp")
    if(NOT EXISTS "${_file}")
        message(STATUS "RoneJuceFixes: no ${_file} - nothing to fix")
        return()
    endif()

    file(READ "${_file}" _src)

    set(_marker "RONE: no IME message back to this window")
    string(FIND "${_src}" "${_marker}" _done)
    if(NOT _done EQUAL -1)
        return()
    endif()

    string(REPLACE "
" "
" _src "${_src}")

    set(_old [=[
                lParam &= ~(LPARAM) ISC_SHOWUICOMPOSITIONWINDOW;
                return ImmIsUIMessage (h, message, wParam, lParam);
]=])
    set(_new [=[
                lParam &= ~(LPARAM) ISC_SHOWUICOMPOSITIONWINDOW;
                break;   // RONE: no IME message back to this window (support #247-#250), as in JUCE 8.0.12
]=])

    string(FIND "${_src}" "${_old}" _at)
    if(_at EQUAL -1)
        # JUCE's own fix (8.0.12 has it)
        string(REGEX MATCH "ISC_SHOWUICOMPOSITIONWINDOW;[ 	
]*break;" _upstream "${_src}")
        if(NOT _upstream STREQUAL "")
            message(STATUS "RoneJuceFixes: this JUCE already ends WM_IME_SETCONTEXT with break")
            return()
        endif()
        message(FATAL_ERROR "RoneJuceFixes: JUCE's WM_IME_SETCONTEXT code changed - re-check the fix "
                            "for support #247-#250 in ${_file}")
    endif()
    string(FIND "${_src}" "${_old}" _last REVERSE)
    if(NOT _at EQUAL _last)
        message(FATAL_ERROR "RoneJuceFixes: WM_IME_SETCONTEXT matches more than one place in ${_file}")
    endif()

    string(REPLACE "${_old}" "${_new}" _src "${_src}")
    file(WRITE "${_file}" "${_src}")
    message(STATUS "RoneJuceFixes: patched ${_file} (IME loop in FL Studio, support #247-#250)")
endfunction()

# ---------------------------------------------------------------------------------------
# 5. Windows: a page closed from inside WebView2's own call no longer takes the DAW down
#    (found 28.12.2026 by the night test in the real Ableton Live 12, Stutter 3.5.2 and one
#    more: access violation in EmbeddedBrowserWebView.dll, none of our code on the stack).
#
#    When the first page is ready WebView2 shows its window (SetFocus, ShowWindow). Windows
#    lets messages SENT by other threads in during that. Live runs its own tick from such a
#    message, and whatever the tick does happens there: a control surface or a script that
#    closes the plugin's window deletes the editor, JUCE closes the controller, and WebView2
#    comes back from ShowWindow to its own freed memory. A click on the window's X is a
#    posted message and never lands there. JUCE 8.0.12 closes in the same way.
#    So a close that comes inside a sent message only lets go of the page; the page itself is
#    closed by a timer, on a turn of the message loop that nobody else is in the middle of.
#    Any other close is as it was.
# ---------------------------------------------------------------------------------------

function(rone_fix_juce_webview2_close_inside juce_src_dir)
    set(_file "${juce_src_dir}/modules/juce_gui_extra/native/juce_WebBrowserComponent_windows.cpp")
    if(NOT EXISTS "${_file}")
        message(STATUS "RoneJuceFixes: no ${_file} - nothing to fix")
        return()
    endif()

    file(READ "${_file}" _src)

    set(_marker "RONE: never close a page from inside WebView2's own call")
    string(FIND "${_src}" "${_marker}" _done)
    if(NOT _done EQUAL -1)
        return()
    endif()

    string(REPLACE "\r\n" "\n" _src "${_src}")

    set(_old_1 [=[
            webViewController->Close();
]=])
    set(_new_1 [=[
            if (! roneCloseLater())
                webViewController->Close();

]=])
    set(_old_2 [=[
    void closeWebView()
    {
]=])
    set(_new_2 [=[
    // RONE: never close a page from inside WebView2's own call. While it shows its window, Windows
    // lets in messages sent by other threads, and Ableton Live closes plugin windows from one.
    // Close() there frees what WebView2 is still using, so the page waits for a clean turn.
    struct RoneOpenPage
    {
        ComSmartPtr<ICoreWebView2Controller> controller;
        ComSmartPtr<ICoreWebView2> view;
    };

    static std::map<UINT_PTR, RoneOpenPage>& ronePagesToClose()
    {
        static auto* pages = new std::map<UINT_PTR, RoneOpenPage>();   // never destroyed: no COM calls while the process ends
        return *pages;
    }

    static void CALLBACK roneCloseNow (HWND, UINT, UINT_PTR timer, DWORD)
    {
        if (InSendMessageEx (nullptr) != ISMEX_NOSEND)
            return;                                                    // still inside one: the timer comes again

        KillTimer (nullptr, timer);
        auto& pages = ronePagesToClose();

        if (const auto it = pages.find (timer); it != pages.end())
        {
            const auto page = it->second;
            pages.erase (it);
            page.controller->Close();
        }
    }

    bool roneCloseLater()
    {
        if (InSendMessageEx (nullptr) == ISMEX_NOSEND)
            return false;

        // The timer calls into this module: it may not be unloaded with the last plugin.
        HMODULE self = nullptr;
        if (! GetModuleHandleExW (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                                  reinterpret_cast<LPCWSTR> (&roneCloseNow), &self))
            return false;

        const auto timer = SetTimer (nullptr, 0, USER_TIMER_MINIMUM, &roneCloseNow);
        if (timer == 0)
            return false;

        ronePagesToClose()[timer] = { webViewController, webView };
        return true;
    }

    void closeWebView()
    {
]=])

    foreach(_i RANGE 1 2)
        string(FIND "${_src}" "${_old_${_i}}" _at)
        string(FIND "${_src}" "${_old_${_i}}" _last REVERSE)
        if(_at EQUAL -1 OR NOT _at EQUAL _last)
            message(FATAL_ERROR "RoneJuceFixes: JUCE's WebView2 code changed (place ${_i}) - re-check the fix "
                                "for a page closed from inside WebView2's own call in ${_file}")
        endif()
        string(REPLACE "${_old_${_i}}" "${_new_${_i}}" _src "${_src}")
    endforeach()

    file(WRITE "${_file}" "${_src}")
    message(STATUS "RoneJuceFixes: patched ${_file} (no page is closed from inside WebView2's own call)")
endfunction()

# Every fix, on whichever JUCE this project brought in (FetchContent or its own folder).
function(rone_apply_juce_fixes)
    set(_dir "")
    if(DEFINED JUCE_SOURCE_DIR AND EXISTS "${JUCE_SOURCE_DIR}/modules")          # set by JUCE's own project()
        set(_dir "${JUCE_SOURCE_DIR}")
    elseif(DEFINED juce_SOURCE_DIR AND EXISTS "${juce_SOURCE_DIR}/modules")      # FetchContent_MakeAvailable(JUCE)
        set(_dir "${juce_SOURCE_DIR}")
    endif()
    if(_dir STREQUAL "")
        message(STATUS "RoneJuceFixes: this project has no JUCE - nothing to fix")
        return()
    endif()

    if(WIN32)
        rone_fix_juce_ime_setcontext("${_dir}")
        rone_fix_juce_webview2_close_inside("${_dir}")
        return()
    endif()

    rone_fix_juce_webview_teardown("${_dir}")
    rone_fix_juce_coreaudio_combiner("${_dir}")
    rone_fix_juce_au_live_keys("${_dir}")
endfunction()
