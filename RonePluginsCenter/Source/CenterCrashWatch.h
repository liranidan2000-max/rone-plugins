#pragma once

#include <JuceHeader.h>
#include "../../Shared/RoneCrashReporter.h"

// ============================================================================
// CenterCrashWatch - a Windows crash of the Center, said in module+offset.
//
// Support #102 (Center 2.1.64, Windows 10/11, 12-16.12.2026): three crash
// reports said "The application crashed" with a stack of Windows' own names
// only. JUCE's backtrace prints a frame only when it finds a symbol for it, and
// the Center ships without its PDB, so every frame of OUR code was dropped
// (gh:608: RaiseException, then frames 10-20 missing). An uncaught C++ exception
// on Windows reaches JUCE's unhandled-exception filter before std::terminate, so
// RoneCrashReporter's terminate hook never said what was thrown either.
//
// This handler replaces RoneCrashReporter's on Windows only (installed after
// it, in MainComponent): it walks the faulting thread from the exception's own
// context, writes each frame as "RONE Plugins Center.exe+0x1A2B3", reads a C++
// exception's type and what() text, and puts the exe's build id on a
// "build: ... pdb <id>" line. That is the form VST MANAGER's CrashWatch.cpp and
// the plugins' DAW crash guard already send: CI stores the Center's PDB in the
// tracker's "symbols" release, and the Support Center turns such an APP_CRASH
// into functions, files and lines by itself.
//
// A crash with no frame of ours (a graphics driver, gh:602) keeps the code CRASH
// and a message that does not start with a module, so it is never "resolved"
// against our PDB. If anything here fails, the plain report is written as before.
// ============================================================================

#if JUCE_WINDOWS
 #include <windows.h>
 #include <cstring>

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace CenterCrashWatch
{
namespace detail
{
    constexpr DWORD cppExceptionCode = 0xE06D7363;   // what MSVC's throw raises
    constexpr int   maxFrames = 48;

    struct Frames { int n = 0; DWORD64 pc[maxFrames] {}; };

    struct Job
    {
        CONTEXT context {};
        DWORD64 low = 0, high = 0;
        DWORD code = 0;
        ULONG_PTR params[EXCEPTION_MAXIMUM_PARAMETERS] {};
        DWORD numParams = 0;
    };

    inline Job& job() { static Job j; return j; }
    inline const BYTE*& moduleStart() { static const BYTE* p = nullptr; return p; }
    inline const BYTE*& moduleEnd()   { static const BYTE* p = nullptr; return p; }
    inline juce::String& moduleName() { static juce::String s; return s; }
    inline juce::String& buildLine()  { static juce::String s; return s; }
    inline juce::String& homePath()   { static juce::String s; return s; }   // said as "~" in a report
    inline bool& written()            { static bool b = false; return b; }

    inline bool inModule (DWORD64 pc)
    {
        const auto* p = reinterpret_cast<const BYTE*> (pc);
        return p >= moduleStart() && p < moduleEnd();
    }

    // Unwind data where there is some, raw return addresses where there is none, never
    // outside the thread's own stack (the walk of Shared/RoneDawCrashGuard.cpp). Plain data
    // only: a __try function may hold no C++ objects.
    inline void walk (const CONTEXT& start, DWORD64 low, DWORD64 high, Frames& out)
    {
        CONTEXT c = start;
        out.n = 0;
        __try
        {
            while (out.n < maxFrames && (c.Rip != 0 || out.n == 0))
            {
                const DWORD64 pc = c.Rip;
                out.pc[out.n++] = pc;
                if (c.Rsp < low || c.Rsp + 8 > high)
                    break;

                DWORD64 imageBase = 0;
                if (auto* fn = RtlLookupFunctionEntry (pc, &imageBase, nullptr))
                {
                    PVOID data = nullptr;
                    DWORD64 frame = 0;
                    RtlVirtualUnwind (UNW_FLAG_NHANDLER, imageBase, pc, fn, &c, &data, &frame, nullptr);
                }
                else
                {
                    c.Rip = *reinterpret_cast<const DWORD64*> (c.Rsp);
                    c.Rsp += 8;
                }
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    // The thrown object's decorated type and its what() text when it is a std::exception,
    // from the ThrowInfo the throw carried (x64: offsets from the thrower's image base).
    inline bool readThrow (ULONG_PTR object, ULONG_PTR info, ULONG_PTR imageBase,
                           char* type, size_t typeSize, char* what, size_t whatSize)
    {
        type[0] = what[0] = 0;
        __try
        {
            const auto* base = reinterpret_cast<const BYTE*> (imageBase);
            const auto* throwInfo = reinterpret_cast<const int*> (info);
            const auto* catchable = reinterpret_cast<const int*> (base + throwInfo[3]);
            const int count = catchable[0];
            for (int i = 0; i < count && i < 64; ++i)
            {
                const auto* ct = reinterpret_cast<const int*> (base + catchable[1 + i]);
                const auto* name = reinterpret_cast<const char*> (base + ct[1] + 2 * sizeof (void*));
                if (i == 0)
                    strncpy_s (type, typeSize, name, _TRUNCATE);
                if (std::strcmp (name, ".?AVexception@std@@") == 0 && ct[3] == -1)
                {
                    const auto* e = reinterpret_cast<const std::exception*> (reinterpret_cast<const BYTE*> (object) + ct[2]);
                    if (const char* text = e->what())
                        strncpy_s (what, whatSize, text, _TRUNCATE);
                }
            }
            return type[0] != 0;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    // ".?AVruntime_error@std@@" -> "std::runtime_error"; templates stay as they are.
    inline juce::String readableType (const char* decorated)
    {
        juce::String d (decorated);
        const auto inner = d.substring (4, d.length() - 2);
        if (! (d.startsWith (".?AV") || d.startsWith (".?AU")) || ! d.endsWith ("@@") || inner.containsAnyOf ("?$"))
            return d;
        auto parts = juce::StringArray::fromTokens (inner, "@", {});
        parts.removeEmptyStrings();
        juce::StringArray reversed;
        for (int i = parts.size(); --i >= 0;)
            reversed.add (parts[i]);
        return reversed.joinIntoString ("::");
    }

    inline juce::String describe (DWORD64 pc)
    {
        if (inModule (pc))
            return moduleName() + "+0x" + juce::String::toHexString ((juce::int64) (pc - reinterpret_cast<DWORD64> (moduleStart()))).toUpperCase();

        HMODULE other = nullptr;
        wchar_t path[MAX_PATH];
        if (GetModuleHandleExW (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                reinterpret_cast<LPCWSTR> (pc), &other)
            && GetModuleFileNameW (other, path, MAX_PATH) != 0)
            return juce::File (juce::String (path)).getFileName() + "+0x"
                 + juce::String::toHexString ((juce::int64) (pc - reinterpret_cast<DWORD64> (other))).toUpperCase();

        return "0x" + juce::String::toHexString ((juce::int64) pc).toUpperCase();
    }

    inline const char* exceptionWords (DWORD code)
    {
        switch (code)
        {
            case EXCEPTION_ACCESS_VIOLATION:    return "access violation";
            case EXCEPTION_IN_PAGE_ERROR:       return "page error";
            case EXCEPTION_ILLEGAL_INSTRUCTION: return "illegal instruction";
            case EXCEPTION_PRIV_INSTRUCTION:    return "privileged instruction";
            case EXCEPTION_INT_DIVIDE_BY_ZERO:  return "divide by zero";
            case EXCEPTION_STACK_OVERFLOW:      return "stack overflow";
            case cppExceptionCode:              return "uncaught C++ exception";
            default:                            return "exception";
        }
    }

    // On a thread of its own: after a stack overflow the crashing thread has no stack left.
    inline DWORD WINAPI writeOnItsThread (void*)
    {
        auto& j = job();
        Frames f;
        walk (j.context, j.low, j.high, f);

        // A C++ throw is RaiseException, then the runtime's _CxxThrowException - inside our exe, since
        // the CRT is linked in (/MT) - and only then the code that threw. Named by that third frame,
        // or every uncaught exception would be one issue at _CxxThrowException's offset.
        int ours = j.code == cppExceptionCode && f.n > 2 ? 2 : 0;
        while (ours < f.n && ! inModule (f.pc[ours])) ++ours;
        const bool hasOurs = ours < f.n;

        juce::String what (exceptionWords (j.code));
        if (j.code == EXCEPTION_ACCESS_VIOLATION && j.numParams >= 2)
            what << (j.params[0] == 0 ? " reading 0x" : j.params[0] == 1 ? " writing 0x" : " running 0x")
                 << juce::String::toHexString ((juce::int64) j.params[1]).toUpperCase();
        if (j.code == cppExceptionCode && j.numParams >= 4)
        {
            char type[256], text[512];
            if (readThrow (j.params[1], j.params[2], j.params[3], type, sizeof (type), text, sizeof (text)))
            {
                what << " " << readableType (type);
                if (text[0] != 0)
                    what << ": " << juce::String::fromUTF8 (text).substring (0, 300).replace (homePath(), "~");
            }
        }

        juce::String stack;
        for (int i = 0; i < f.n; ++i)
            stack << describe (f.pc[i]) << "\n";

        juce::String details;
        details << "exception: 0x" << juce::String::toHexString ((int) j.code).toUpperCase() << " " << what << "\n"
                << "crashed at: " << (f.n > 0 ? describe (f.pc[0]) : juce::String ("?")) << "\n"
                << "build: " << buildLine();

        // The message starts with our module only when a frame is ours: the Support Center
        // resolves the stack against our PDB by that module name (engine/symbols.mjs).
        if (hasOurs)
            RoneCrashReporter::writeReport ("crash", "RONE Plugins Center", JUCE_APPLICATION_VERSION_STRING, "Center",
                                            "APP_CRASH", describe (f.pc[ours]) + " " + what, details, stack);
        else
            RoneCrashReporter::writeReport ("crash", "RONE Plugins Center", JUCE_APPLICATION_VERSION_STRING, "Center",
                                            // the module's name only: an offset or an address here would
                                            // split one driver's crash into an issue per report
                                            "CRASH", "The application crashed (" + juce::String (exceptionWords (j.code)) + " in "
                                                     + (f.n > 0 ? describe (f.pc[0]).upToFirstOccurrenceOf ("+0x", false, false)
                                                                : juce::String ("?")) + ")",
                                            details, stack);
        written() = true;
        return 0;
    }

    inline void handler (void* arg)
    {
        static bool once = false;
        if (once) return;
        once = true;

        if (auto* info = static_cast<EXCEPTION_POINTERS*> (arg); info != nullptr && info->ExceptionRecord != nullptr
                                                                 && info->ContextRecord != nullptr)
        {
            auto& j = job();
            j.context = *info->ContextRecord;
            const auto* tib = reinterpret_cast<const NT_TIB*> (NtCurrentTeb());
            j.low  = reinterpret_cast<DWORD64> (tib->StackLimit);
            j.high = reinterpret_cast<DWORD64> (tib->StackBase);
            j.code = info->ExceptionRecord->ExceptionCode;
            j.numParams = juce::jmin ((DWORD) EXCEPTION_MAXIMUM_PARAMETERS, info->ExceptionRecord->NumberParameters);
            for (DWORD i = 0; i < j.numParams; ++i)
                j.params[i] = info->ExceptionRecord->ExceptionInformation[i];

            if (const HANDLE writer = CreateThread (nullptr, 512 * 1024, writeOnItsThread, nullptr,
                                                    STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr))
            {
                WaitForSingleObject (writer, 5000);
                CloseHandle (writer);
            }
        }

        if (! written())
            RoneCrashReporter::detail::crashHandler (arg);   // the plain report, as before
    }

    // "<link stamp> pdb <GUID><age>", the id the Support Center fetches this build's PDB by.
    inline juce::String readBuildLine()
    {
        const auto* base = reinterpret_cast<const BYTE*> (&__ImageBase);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*> (base + __ImageBase.e_lfanew);
        moduleStart() = base;
        moduleEnd() = base + nt->OptionalHeader.SizeOfImage;

        auto hex = [] (juce::uint64 v, int digits) { return juce::String::toHexString ((juce::int64) v).toUpperCase().paddedLeft ('0', digits); };
        juce::String line = hex (nt->FileHeader.TimeDateStamp, 8);

        const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DEBUG];
        const auto* entries = reinterpret_cast<const IMAGE_DEBUG_DIRECTORY*> (base + dir.VirtualAddress);
        for (DWORD i = 0; i < dir.Size / sizeof (IMAGE_DEBUG_DIRECTORY); ++i)
        {
            if (entries[i].Type != IMAGE_DEBUG_TYPE_CODEVIEW || entries[i].AddressOfRawData == 0)
                continue;
            struct Rsds { DWORD signature; GUID guid; DWORD age; };
            const auto* cv = reinterpret_cast<const Rsds*> (base + entries[i].AddressOfRawData);
            if (cv->signature != 0x53445352)    // "RSDS"
                continue;
            line << " pdb " << hex (cv->guid.Data1, 8) << hex (cv->guid.Data2, 4) << hex (cv->guid.Data3, 4);
            for (auto b : cv->guid.Data4)
                line << hex (b, 2);
            line << "-" << juce::String::toHexString ((int) cv->age).toUpperCase();
            break;
        }
        return line;
    }
}

// After RoneCrashReporter::installCrashHandler: takes JUCE's crash handler over on Windows.
inline void install()
{
    static bool done = false;
    if (done) return;
    done = true;

    detail::buildLine() = detail::readBuildLine();
    detail::homePath() = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName();
    detail::moduleName() = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFileName();
    juce::SystemStats::setApplicationCrashHandler (detail::handler);
}
}
#else
namespace CenterCrashWatch { inline void install() {} }
#endif
