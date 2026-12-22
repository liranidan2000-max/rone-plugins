#pragma once

#include <JuceHeader.h>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <tlhelp32.h>
 #pragma comment (lib, "version.lib")
#endif

// ============================================================================
// PluginInUse - which running programs hold a plugin's files right now: a DAW
// with the VST3 loaded, or the plugin's own standalone.
//
// On Windows a loaded DLL cannot be replaced, and a silent Inno install that
// meets one rolls back with exit code 5. When a plugin's UPDATE button opens
// the Center, that plugin is by definition still loaded, so the Center asks
// this every few seconds and installs only once nothing holds the files.
// A DAW keeps a plugin loaded after its window closes (most until they quit),
// so the user is told which program to close - by its product name.
//
// A full scan reads the module list of every process: ~150 ms of CPU with 420
// processes (Liran's PC, 2026-09-23). The Center does one, then re-checks only
// the processes it found (a few ms every few seconds while the user works in
// the DAW), and scans in full once more before it installs.
//
// Programs running elevated cannot be inspected from the (non-elevated)
// Center and are not listed; their install still reports the lock as before.
//
// 2.1.6 (Yuval via Liran, 2026-10-20: "it says it waits for FL to close, but
// FL is closed, in Task Manager too"). FL Studio hosts plug-ins in helper
// programs as well - ilbridge.exe (bridged plug-ins), ILMinihostBridge64.exe,
// ILPluginScanner64.exe - and after a crash or a stuck shutdown one of them
// can stay alive with the plug-in loaded while FL itself is gone; FL64.exe can
// also linger without a window. Now:
//   * a holder is named for what it is: an FL helper as "FL Studio's plug-in
//     host (ilbridge.exe)", a program with no visible window with its file
//     name and "running in the background", so the user can find it;
//   * an FL helper that holds the files while no FL Studio is running at all is
//     an orphan - nothing can use it - and the Center ends it and installs.
// ============================================================================
namespace PluginInUse
{
    struct Holders
    {
        juce::StringArray hosts;            // other programs with the files loaded (a DAW): "FL Studio"
        bool ownApp = false;                // the standalone itself is running
        juce::Array<juce::uint32> pids;     // every holding process, for the cheap re-check
        juce::Array<juce::uint32> flHelpers;   // the holders that are FL Studio's helper programs

        bool isEmpty() const noexcept { return pids.isEmpty(); }
    };

   #if JUCE_WINDOWS
    // FL Studio's own helper programs, which load plug-ins outside FL64.exe.
    inline bool isFlHelper (const juce::String& exeFileName)
    {
        const auto n = exeFileName.toLowerCase();
        return n == "ilbridge.exe" || n == "ilminihostbridge64.exe" || n == "ilminihostbridge.exe"
            || n == "ilpluginscanner64.exe" || n == "ilpluginscanner.exe";
    }

    inline bool isFlMain (const juce::String& exeFileName)
    {
        const auto n = exeFileName.toLowerCase();
        return n == "fl64.exe" || n == "fl.exe" || n == "fl64 (scaled).exe" || n == "fl (scaled).exe";
    }

    // Has the process a window on screen? A DAW that is closing, or hung after a
    // crash, can stay in the process list without one.
    inline bool hasVisibleWindow (DWORD pid)
    {
        struct Search { DWORD pid; bool found; } s { pid, false };
        EnumWindows ([] (HWND w, LPARAM l) -> BOOL
        {
            auto* s = reinterpret_cast<Search*> (l);
            DWORD owner = 0;
            GetWindowThreadProcessId (w, &owner);
            if (owner == s->pid && IsWindowVisible (w) && GetWindow (w, GW_OWNER) == nullptr)
            {
                s->found = true;
                return FALSE;
            }
            return TRUE;
        }, reinterpret_cast<LPARAM> (&s));
        return s.found;
    }

    // Is any FL Studio itself running (not just a helper)?
    inline bool flStudioRunning()
    {
        HANDLE processes = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
        if (processes == INVALID_HANDLE_VALUE)
            return true;   // cannot tell: assume it is, and end nothing

        PROCESSENTRY32W pe {};
        pe.dwSize = sizeof (pe);
        bool running = false;
        for (BOOL ok = Process32FirstW (processes, &pe); ok && ! running; ok = Process32NextW (processes, &pe))
            running = isFlMain (juce::String (pe.szExeFile));
        CloseHandle (processes);
        return running;
    }

    // "FL Studio" rather than "FL64": the program's own FileDescription, else its file name.
    inline juce::String productName (const juce::String& exePath)
    {
        const auto* path = exePath.toWideCharPointer();
        DWORD unused = 0;
        const DWORD size = GetFileVersionInfoSizeW (path, &unused);

        if (size > 0)
        {
            juce::HeapBlock<char> data (size);
            struct LangCodePage { WORD language, codePage; };
            LangCodePage* translations = nullptr;
            UINT bytes = 0;

            if (GetFileVersionInfoW (path, 0, size, data.getData())
                && VerQueryValueW (data.getData(), L"\\VarFileInfo\\Translation", (LPVOID*) &translations, &bytes)
                && bytes >= sizeof (LangCodePage))
            {
                wchar_t key[64] = {};
                swprintf_s (key, L"\\StringFileInfo\\%04x%04x\\FileDescription",
                            translations[0].language, translations[0].codePage);
                wchar_t* text = nullptr;
                UINT chars = 0;
                if (VerQueryValueW (data.getData(), key, (LPVOID*) &text, &chars) && chars > 1)
                {
                    const auto description = juce::String (text).trim();
                    if (description.isNotEmpty())
                        return description;
                }
            }
        }

        return juce::File (exePath).getFileNameWithoutExtension();
    }

    // Does this process have one of the bundles or the exe loaded? Adds it to `result` if so.
    // bundlePaths: full paths, lower-case (a module inside the bundle folder counts).
    inline void check (DWORD pid, const juce::StringArray& bundlePaths, const juce::String& exePath, Holders& result)
    {
        HANDLE modules = CreateToolhelp32Snapshot (TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
        if (modules == INVALID_HANDLE_VALUE)
            return;   // gone, elevated, or a protected system process

        MODULEENTRY32W me {};
        me.dwSize = sizeof (me);
        juce::String mainModule;   // the first module of a snapshot is the program itself
        bool holds = false;

        for (BOOL m = Module32FirstW (modules, &me); m && ! holds; m = Module32NextW (modules, &me))
        {
            const juce::String path (me.szExePath);
            if (mainModule.isEmpty())
                mainModule = path;

            const auto lower = path.toLowerCase();
            holds = exePath.isNotEmpty() && lower == exePath;
            for (int b = 0; b < bundlePaths.size() && ! holds; ++b)
                holds = lower == bundlePaths[b] || lower.startsWith (bundlePaths[b] + "\\");
        }

        CloseHandle (modules);

        if (! holds)
            return;

        result.pids.addIfNotAlreadyThere ((juce::uint32) pid);
        const auto fileName = juce::File (mainModule).getFileName();

        if (exePath.isNotEmpty() && mainModule.toLowerCase() == exePath)
            result.ownApp = true;
        else if (isFlHelper (fileName))
        {
            result.flHelpers.addIfNotAlreadyThere ((juce::uint32) pid);
            result.hosts.addIfNotAlreadyThere ("FL Studio's plug-in host (" + fileName + ")");
        }
        else if (! hasVisibleWindow (pid))
            result.hosts.addIfNotAlreadyThere (productName (mainModule) + " (" + fileName + ", still running in the background)");
        else
            result.hosts.addIfNotAlreadyThere (productName (mainModule));
    }

    // Support #160 (one Windows 11 PC, Center 2.1.31 on 13.11 and 2.1.38 on 19.11.2026): the VST MANAGER
    // update failed twice on "DeleteFile failed; code 5" for RONE VST MANAGER.exe while find() saw no
    // program holding it, so the Center neither closed it nor named it. find() reads each process's
    // modules, which Windows refuses for a program running as administrator or for another Windows user:
    // those never show up there. The process list still has every program's file name, and
    // PROCESS_QUERY_LIMITED_INFORMATION reads its full path across elevation. Says how `exe` is still
    // running where find() cannot see it ("running as administrator", "open for another Windows user");
    // empty when it is not running at all.
    inline juce::String hiddenRunOf (const juce::File& exe)
    {
        if (exe == juce::File())
            return {};

        HANDLE processes = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
        if (processes == INVALID_HANDLE_VALUE)
            return {};

        DWORD mySession = 0;
        ProcessIdToSessionId (GetCurrentProcessId(), &mySession);
        const auto wanted = exe.getFileName();
        juce::String how;

        PROCESSENTRY32W pe {};
        pe.dwSize = sizeof (pe);
        for (BOOL ok = Process32FirstW (processes, &pe); ok && how.isEmpty(); ok = Process32NextW (processes, &pe))
        {
            if (pe.th32ProcessID == 0 || ! juce::String (pe.szExeFile).equalsIgnoreCase (wanted))
                continue;

            DWORD session = 0;
            if (ProcessIdToSessionId (pe.th32ProcessID, &session) && session != mySession)
            {
                how = "open for another Windows user";
                continue;
            }

            HANDLE process = OpenProcess (PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
            if (process == nullptr)
            {
                how = "running as administrator";   // same name, and Windows will not even say where it runs from
                continue;
            }

            wchar_t path[MAX_PATH] = {};
            DWORD length = MAX_PATH;
            const bool same = QueryFullProcessImageNameW (process, 0, path, &length)
                              && juce::File (juce::String (path)) == exe;

            bool elevated = true;   // a token we may not read belongs to an elevated program
            HANDLE token = nullptr;
            if (OpenProcessToken (process, TOKEN_QUERY, &token))
            {
                TOKEN_ELEVATION te {};
                DWORD size = 0;
                if (GetTokenInformation (token, TokenElevation, &te, sizeof (te), &size))
                    elevated = te.TokenIsElevated != 0;
                CloseHandle (token);
            }
            CloseHandle (process);

            if (same)
                how = elevated ? "running as administrator" : "still running";
        }

        CloseHandle (processes);
        return how;
    }

    // Support #198 / #199 (22.11.2026, one Windows 10 PC, two plugins five minutes apart): Inno could not
    // delete a VST3 ("DeleteFile failed; code 5") and find() named nobody, though the elevated copy asked.
    // find() reads each process's module list, which Windows refuses for a protected program (an antivirus,
    // audiodg). The Restart Manager answers the same question from the file's side, without opening the
    // program: what holds `file` right now. Read-only (RmShutdown is never called). The first four names;
    // empty = nothing holds it, so the file was refused, not in use (an antivirus's folder guard).
    inline juce::StringArray namesHolding (const juce::File& file)
    {
        juce::StringArray names;
        if (! file.existsAsFile())
            return names;

        HMODULE rm = LoadLibraryExW (L"rstrtmgr.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (rm == nullptr)
            return names;

        // restartmanager.h's own layouts, declared here so no import library is needed.
        struct UniqueProcess { DWORD pid; FILETIME start; };
        struct ProcessInfo   { UniqueProcess process; WCHAR appName[256]; WCHAR service[64]; int type; ULONG status; DWORD session; BOOL restartable; };
        using Start    = DWORD (WINAPI*) (DWORD*, DWORD, WCHAR*);
        using Register = DWORD (WINAPI*) (DWORD, UINT, LPCWSTR*, UINT, UniqueProcess*, UINT, LPCWSTR*);
        using GetList  = DWORD (WINAPI*) (DWORD, UINT*, UINT*, ProcessInfo*, DWORD*);
        using End      = DWORD (WINAPI*) (DWORD);
        const auto start = (Start)    (void*) GetProcAddress (rm, "RmStartSession");
        const auto reg   = (Register) (void*) GetProcAddress (rm, "RmRegisterResources");
        const auto list  = (GetList)  (void*) GetProcAddress (rm, "RmGetList");
        const auto end   = (End)      (void*) GetProcAddress (rm, "RmEndSession");

        DWORD session = 0;
        WCHAR key[33] = {};
        if (start != nullptr && reg != nullptr && list != nullptr && end != nullptr
            && start (&session, 0, key) == ERROR_SUCCESS)
        {
            const auto path = file.getFullPathName();
            LPCWSTR paths[] = { path.toWideCharPointer() };
            if (reg (session, 1, paths, 0, nullptr, 0, nullptr) == ERROR_SUCCESS)
            {
                ProcessInfo found[16] {};
                UINT needed = 0, count = 16;
                DWORD reasons = 0;
                const auto answer = list (session, &needed, &count, found, &reasons);
                if (answer == ERROR_SUCCESS)
                    for (UINT i = 0; i < count && names.size() < 4; ++i)
                        if (found[i].process.pid != GetCurrentProcessId())
                        {
                            const auto app = juce::String (found[i].appName).trim();
                            names.addIfNotAlreadyThere (app.isNotEmpty() ? app : "process " + juce::String ((int) found[i].process.pid));
                        }
                if (answer == ERROR_MORE_DATA)   // more than sixteen: counted only
                    names.add (juce::String ((int) needed) + " programs");
            }
            end (session);
        }
        FreeLibrary (rm);
        return names;
    }
   #endif

    // Every process when `onlyThese` is null, else just those processes (the cheap re-check).
    // Several bundles at once (2.1.26): the Analyzer ships a Bridge and a Channel
    // VST3, and a DAW may hold either.
    inline Holders find (const juce::Array<juce::File>& vst3Bundles, const juce::File& standaloneExe,
                         const juce::Array<juce::uint32>* onlyThese = nullptr)
    {
        Holders result;

       #if JUCE_WINDOWS
        juce::StringArray bundlePaths;
        for (const auto& b : vst3Bundles)
            if (b != juce::File())
                bundlePaths.add (b.getFullPathName().toLowerCase());
        const auto exePath = standaloneExe == juce::File() ? juce::String()
                                                           : standaloneExe.getFullPathName().toLowerCase();
        if (bundlePaths.isEmpty() && exePath.isEmpty())
            return result;

        if (onlyThese != nullptr)
        {
            for (auto pid : *onlyThese)
                check ((DWORD) pid, bundlePaths, exePath, result);
            return result;
        }

        HANDLE processes = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
        if (processes == INVALID_HANDLE_VALUE)
            return result;

        const DWORD self = GetCurrentProcessId();
        PROCESSENTRY32W pe {};
        pe.dwSize = sizeof (pe);

        for (BOOL ok = Process32FirstW (processes, &pe); ok; ok = Process32NextW (processes, &pe))
            if (pe.th32ProcessID != 0 && pe.th32ProcessID != self)
                check (pe.th32ProcessID, bundlePaths, exePath, result);

        CloseHandle (processes);
       #else
        juce::ignoreUnused (vst3Bundles, standaloneExe, onlyThese);
       #endif

        return result;
    }

    // One bundle (OldVersionCleaner, and anything that has exactly one file to ask about).
    inline Holders find (const juce::File& vst3Bundle, const juce::File& standaloneExe,
                         const juce::Array<juce::uint32>* onlyThese = nullptr)
    {
        juce::Array<juce::File> bundles;
        if (vst3Bundle != juce::File())
            bundles.add (vst3Bundle);
        return find (bundles, standaloneExe, onlyThese);
    }

    /** The dock's "Close FL Studio" key (Liran, 21.12.2026). Asks the programs that hold the files to
        close, exactly like a click on their own X: a DAW with an unsaved project asks "save?" itself and
        the user may still say no. NOTHING is ended by force here, ever - it may be someone's unsaved song.
        Message thread, right after the click: only then may the Center hand the front to the other
        program, so its "save?" question does not open behind this window.
        `asked` = got the request; `blocked` = has a question of its own open, only brought to the front;
        `noWindow` = running with nothing on screen to close. */
    struct CloseAnswer { int asked = 0, blocked = 0, noWindow = 0; };

    inline CloseAnswer askToClose (const Holders& holders)
    {
        CloseAnswer answer;
       #if JUCE_WINDOWS
        juce::Array<DWORD> pids;
        for (auto pid : holders.pids)
            if (! holders.flHelpers.contains (pid))
                pids.addIfNotAlreadyThere ((DWORD) pid);

        // A bridged plug-in lives in FL's helper: the program to close is FL Studio itself.
        if (! holders.flHelpers.isEmpty())
        {
            HANDLE processes = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
            if (processes != INVALID_HANDLE_VALUE)
            {
                PROCESSENTRY32W pe {};
                pe.dwSize = sizeof (pe);
                for (BOOL ok = Process32FirstW (processes, &pe); ok; ok = Process32NextW (processes, &pe))
                    if (isFlMain (juce::String (pe.szExeFile)))
                        pids.addIfNotAlreadyThere (pe.th32ProcessID);
                CloseHandle (processes);
            }
        }

        for (auto pid : pids)
        {
            // The program's main window: the largest one on screen that no other window owns (floating
            // plug-in windows and tool palettes are smaller or owned). Its size when restored, so a
            // minimised DAW counts too.
            struct Search { DWORD pid; HWND best; juce::int64 area; } s { pid, nullptr, -1 };
            EnumWindows ([] (HWND w, LPARAM l) -> BOOL
            {
                auto* s = reinterpret_cast<Search*> (l);
                DWORD owner = 0;
                GetWindowThreadProcessId (w, &owner);
                if (owner != s->pid || ! IsWindowVisible (w) || GetWindow (w, GW_OWNER) != nullptr)
                    return TRUE;
                WINDOWPLACEMENT wp {};
                wp.length = sizeof (wp);
                GetWindowPlacement (w, &wp);
                const auto& r = wp.rcNormalPosition;
                const auto area = (juce::int64) (r.right - r.left) * (r.bottom - r.top);
                if (area > s->area) { s->area = area; s->best = w; }
                return TRUE;
            }, reinterpret_cast<LPARAM> (&s));

            if (s.best == nullptr) { ++answer.noWindow; continue; }

            AllowSetForegroundWindow (pid);
            if (IsIconic (s.best))
                ShowWindowAsync (s.best, SW_RESTORE);
            SetForegroundWindow (GetLastActivePopup (s.best));

            // A main window that is switched off has a question of its own open ("save changes?", an open
            // dialog). Closing underneath it can break a program, so it only comes to the front.
            if (! IsWindowEnabled (s.best))                       ++answer.blocked;
            else if (PostMessageW (s.best, WM_CLOSE, 0, 0))       ++answer.asked;
            else                                                  ++answer.noWindow;
        }
       #else
        juce::ignoreUnused (holders);
       #endif
        return answer;
    }

    /** Ends FL Studio helper programs that hold the files while no FL Studio is
        running: orphans left by a crash or a stuck shutdown. Returns how many
        it ended. Anything else is left alone. */
    /** Ends the processes of our own app that hold its files (the app and its
        helper copies), only when no other program does. Returns how many. */
    inline int endOwnApp (const Holders& holders, const juce::File& exe)
    {
        int ended = 0;
       #if JUCE_WINDOWS
        if (! holders.ownApp || ! holders.hosts.isEmpty() || ! exe.existsAsFile())
            return 0;

        for (auto pid : holders.pids)
        {
            HANDLE process = OpenProcess (PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, (DWORD) pid);
            if (process == nullptr)
                continue;

            // Still that program: a pid can be reused.
            wchar_t path[MAX_PATH] = {};
            DWORD length = MAX_PATH;
            if (QueryFullProcessImageNameW (process, 0, path, &length)
                && juce::File (juce::String (path)) == exe
                && TerminateProcess (process, 0))
            {
                WaitForSingleObject (process, 3000);
                ++ended;
            }
            CloseHandle (process);
        }
       #else
        juce::ignoreUnused (holders, exe);
       #endif
        return ended;
    }

    inline int endOrphanedFlHelpers (const Holders& holders)
    {
        int ended = 0;
       #if JUCE_WINDOWS
        if (holders.flHelpers.isEmpty() || flStudioRunning())
            return 0;

        for (auto pid : holders.flHelpers)
        {
            HANDLE process = OpenProcess (PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, (DWORD) pid);
            if (process == nullptr)
                continue;

            // Still the same program: a pid can be reused.
            wchar_t path[MAX_PATH] = {};
            DWORD length = MAX_PATH;
            if (QueryFullProcessImageNameW (process, 0, path, &length)
                && isFlHelper (juce::File (juce::String (path)).getFileName())
                && TerminateProcess (process, 1))
            {
                WaitForSingleObject (process, 3000);
                ++ended;
            }
            CloseHandle (process);
        }
       #else
        juce::ignoreUnused (holders);
       #endif
        return ended;
    }
}
