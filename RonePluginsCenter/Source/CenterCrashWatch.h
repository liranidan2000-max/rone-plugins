#pragma once

#include <JuceHeader.h>
#include "../../Shared/RoneCrashReporter.h"
#include "CenterTrail.h"

// ============================================================================
// CenterCrashWatch - a crash of the Center, said in module+offset.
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
//
// On a Mac the system does it better than we can: its own report (.ips) has every
// thread, the build's uuid and the place an exception was thrown, and OsCrashScanner
// reads it at the next start. JUCE's handler ended the process with SIGKILL before the
// system could write one, so from macOS 12 on, where that report is JSON, it is not
// installed, and only the type of an uncaught exception is written down here. The
// customer then sees the system's own "quit unexpectedly" window.
// ============================================================================

#if JUCE_WINDOWS
 #include <windows.h>
 #include <csignal>
 #include <cstdlib>
 #include <cstring>

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace CenterCrashWatch
{
namespace detail
{
    constexpr DWORD cppExceptionCode = 0xE06D7363;   // what MSVC's throw raises
    constexpr DWORD abortCode = 0xC0000409;          // what Windows writes down for abort()
    constexpr int   maxFrames = 48;

    struct Frames { int n = 0; DWORD64 pc[maxFrames] {}, sp[maxFrames] {}; };

    struct Job
    {
        CONTEXT context {};
        DWORD64 low = 0, high = 0;
        DWORD code = 0;
        ULONG_PTR params[EXCEPTION_MAXIMUM_PARAMETERS] {};
        DWORD numParams = 0;
        Frames walked;                      // already known (an abort): `context` is not used
        int from = 0;                       // the first of them that is not the abort's own
    };

    // The C++ exception this thread threw last, kept at the throw. One that leaves a std::thread or a noexcept function
    // ends in abort(), which Windows never brings to an exception filter: before 2.1.83 such a crash left no report of ours.
    struct LastThrow { bool busy = false; ULONG_PTR params[4] {}; Frames frames; };
    inline LastThrow& lastThrow() { thread_local LastThrow t; return t; }

    inline Job& job() { static Job j; return j; }
    inline const BYTE*& moduleStart() { static const BYTE* p = nullptr; return p; }
    inline const BYTE*& moduleEnd()   { static const BYTE* p = nullptr; return p; }
    inline juce::String& moduleName() { static juce::String s; return s; }
    inline juce::String& buildLine()  { static juce::String s; return s; }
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
                out.sp[out.n] = c.Rsp;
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
            case abortCode:                     return "abort()";
            default:                            return "exception";
        }
    }

    // On a thread of its own: after a stack overflow the crashing thread has no stack left.
    inline DWORD WINAPI writeOnItsThread (void*)
    {
        auto& j = job();
        Frames f;
        if (j.walked.n > 0)
            for (int i = j.from; i < j.walked.n; ++i) f.pc[f.n++] = j.walked.pc[i];
        else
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
                for (const auto* known : CenterTrail::thrownTexts)      // any other text can hold a file's name, and stays here
                    if (juce::String::fromUTF8 (text).equalsIgnoreCase (known))
                        what << ": " << known;
            }
        }

        juce::String stack;
        for (int i = 0; i < f.n; ++i)
            stack << describe (f.pc[i]) << "\n";

        juce::String details;
        details << "exception: 0x" << juce::String::toHexString ((int) j.code).toUpperCase() << " " << what << "\n"
                << "crashed at: " << (f.n > 0 ? describe (f.pc[0]) : juce::String ("?")) << "\n"
                << "build: " << buildLine();
        if (const auto steps = CenterTrail::text(); steps.isNotEmpty())
            details << "\n" << steps;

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

    inline std::atomic<bool>& started() { static std::atomic<bool> b { false }; return b; }

    /** `here`: this thread still has a stack, and can write by itself when there is no other. */
    inline void writeNow (bool here)
    {
        if (const HANDLE writer = CreateThread (nullptr, 512 * 1024, writeOnItsThread, nullptr, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr))
        {
            WaitForSingleObject (writer, 5000);
            CloseHandle (writer);
        }
        else if (here)
            writeOnItsThread (nullptr);
    }

    inline void handler (void* arg)
    {
        if (started().exchange (true)) return;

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

            writeNow (false);
        }

        if (! written())
            RoneCrashReporter::detail::crashHandler (arg);   // the plain report, as before
    }

    // First chance of a C++ throw of our own code (the runtime is inside the exe, so a throw of the browser or of a driver
    // carries another image): remembered, nothing is handled. `throw;` carries nothing at all: its place, without a type.
    inline LONG CALLBACK onThrow (EXCEPTION_POINTERS* info)
    {
        const auto* r = info->ExceptionRecord;
        if (r->ExceptionCode != cppExceptionCode || r->NumberParameters < 4 || started().load()
            || (r->ExceptionInformation[2] != 0 && r->ExceptionInformation[3] != reinterpret_cast<ULONG_PTR> (moduleStart())))
            return EXCEPTION_CONTINUE_SEARCH;

        ULONG_PTR low = 0, high = 0;
        GetCurrentThreadStackLimits (&low, &high);
        auto& t = lastThrow();
        if (t.busy || info->ContextRecord->Rsp < low + 32 * 1024)     // never the thing that uses up the stack
            return EXCEPTION_CONTINUE_SEARCH;

        t.busy = true;
        for (int i = 0; i < 4; ++i) t.params[i] = r->ExceptionInformation[i];
        const auto* tib = reinterpret_cast<const NT_TIB*> (NtCurrentTeb());
        walk (*info->ContextRecord, reinterpret_cast<DWORD64> (tib->StackLimit), reinterpret_cast<DWORD64> (tib->StackBase), t.frames);
        t.busy = false;
        return EXCEPTION_CONTINUE_SEARCH;
    }

    // Is that exception the one that is ending the process? While it is on its way its throw is still further down on this
    // very stack. One that was caught and done with is not, and its object is gone: it is neither read nor blamed.
    inline bool onItsWay (const LastThrow& t, const Frames& now)
    {
        for (int i = 0; t.frames.n > 0 && i < now.n; ++i)
            if (now.pc[i] == t.frames.pc[0] && now.sp[i] == t.frames.sp[0])
                return true;
        return false;
    }

    inline DWORD64 functionStart (DWORD64 pc)
    {
        DWORD64 imageBase = 0;
        const auto* fn = RtlLookupFunctionEntry (pc, &imageBase, nullptr);
        for (int i = 0; fn != nullptr && i < 8; ++i)        // a function in several pieces: the piece it starts with
        {
            const auto* info = reinterpret_cast<const BYTE*> (imageBase + fn->UnwindData);
            if (((info[0] >> 3) & UNW_FLAG_CHAININFO) == 0) break;
            fn = reinterpret_cast<const RUNTIME_FUNCTION*> (info + 4 + 2 * ((info[2] + 1) & ~1));
        }
        return fn != nullptr ? imageBase + fn->BeginAddress : 0;
    }

    // std::terminate, a broken noexcept, a pure virtual call. The runtime is inside the exe (/MT), so what lands here is ours.
    inline void __cdecl onAbort (int)
    {
        if (started().exchange (true))
            return;

        auto& j = job();
        auto& here = j.walked;
        CONTEXT c;
        RtlCaptureContext (&c);
        const auto* tib = reinterpret_cast<const NT_TIB*> (NtCurrentTeb());
        walk (c, reinterpret_cast<DWORD64> (tib->StackLimit), reinterpret_cast<DWORD64> (tib->StackBase), here);

        if (const auto& t = lastThrow(); onItsWay (t, here))
        {
            j.code = cppExceptionCode;
            j.numParams = 4;
            for (int i = 0; i < 4; ++i) j.params[i] = t.params[i];
            here = t.frames;
        }
        else
        {
            j.code = abortCode;
            const DWORD64 machinery[] = { functionStart (reinterpret_cast<DWORD64> (&onAbort)), functionStart (reinterpret_cast<DWORD64> (&std::raise)),
                                          functionStart (reinterpret_cast<DWORD64> (&std::abort)), functionStart (reinterpret_cast<DWORD64> (&std::terminate)),
                                          functionStart (reinterpret_cast<DWORD64> (&_purecall)) };
            const auto own = [&] (DWORD64 pc) { for (auto m : machinery) if (m != 0 && m == functionStart (pc)) return true; return false; };
            while (j.from < here.n - 1 && (! inModule (here.pc[j.from]) || own (here.pc[j.from]))) ++j.from;
        }
        writeNow (true);
        // returns: the runtime ends the process, and Windows writes its own event as it always did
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

inline void install (const juce::String& product, const juce::String& version, const juce::String& wrapper)
{
    static bool done = false;
    if (done) return;
    done = true;

    CenterTrail::start ((juce::int64) GetCurrentProcessId());
    RoneCrashReporter::installCrashHandler (product, version, wrapper);     // JUCE's; taken over at the end
    std::set_terminate (RoneCrashReporter::detail::previousTerminate());    // its hook throws again to read the type, and that would be the "last throw"

    detail::buildLine() = detail::readBuildLine();
    detail::moduleName() = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFileName();
    juce::SystemStats::setApplicationCrashHandler (detail::handler);
    AddVectoredExceptionHandler (0, detail::onThrow);
    std::signal (SIGABRT, detail::onAbort);
}
}
#else
 #include <cxxabi.h>
 #include <dlfcn.h>
 #include <execinfo.h>
 #include <unistd.h>

namespace CenterCrashWatch
{
namespace detail
{
    inline std::terminate_handler& previous() { static std::terminate_handler h = nullptr; return h; }

    struct Throw { bool noting = false; const void* object = nullptr; const void* type = nullptr; int count = 0; void* frames[16] {}; };
    inline Throw& lastThrow() { static thread_local Throw t; return t; }

    using Thrower = void (*) (void*, void*, void (*) (void*));
    inline Thrower systemThrow()
    {
        static std::atomic<Thrower> known { nullptr };      // no guard of a static around a call to the system
        auto f = known.load();
        if (f == nullptr)
        {
            f = reinterpret_cast<Thrower> (dlsym (RTLD_NEXT, "__cxa_throw"));
            if (f == nullptr)
                f = [] (void*, void*, void (*) (void*)) { std::abort(); };
            known = f;
        }
        return f;
    }

    // Where the exception that is ending the process now was thrown, when this program threw it. One thrown inside a library of the
    // system has no place here. The address and the type are all there is to know it by, so a place the report itself shows wins
    // (OsCrashScanner::addSteps).
    inline std::array<juce::uint32, CenterTrail::detail::numPlaces> thrownAt()
    {
        std::array<juce::uint32, CenterTrail::detail::numPlaces> at {};
        auto* now = abi::__cxa_current_primary_exception();
        if (now == nullptr)
            return at;

        const auto& t = lastThrow();
        Dl_info own {}, info {};
        if (now == t.object && abi::__cxa_current_exception_type() == t.type && dladdr (reinterpret_cast<const void*> (&systemThrow), &own) != 0)
            for (int i = 1, n = 0; i < t.count && n < (int) at.size(); ++i)      // 0 is the function that notes it
                if (dladdr (t.frames[i], &info) != 0 && info.dli_fbase == own.dli_fbase)
                    at[(size_t) n++] = (juce::uint32) (static_cast<const char*> (t.frames[i]) - static_cast<const char*> (own.dli_fbase));
        abi::__cxa_decrement_exception_refcount (now);
        return at;
    }

    __attribute__ ((noinline)) inline void noteThrown() noexcept
    {
        try
        {
            const auto at = thrownAt();
            if (const auto e = std::current_exception())
            {
                const auto named = [] (const char* raw)      // an exception of the system's own kind has the plain name of its class
                {
                    int status = -1;
                    const char* name = abi::__cxa_demangle (raw, nullptr, nullptr, &status);
                    return status == 0 && name != nullptr ? name : raw;
                };
                try { std::rethrow_exception (e); }
                catch (const std::exception& ex) { CenterTrail::setThrown (named (typeid (ex).name()), ex.what(), at); }
                catch (...)
                {
                    const auto* type = abi::__cxa_current_exception_type();
                    CenterTrail::setThrown (type != nullptr ? named (type->name()) : "unknown", {}, at);
                }
            }
            RoneCrashReporter::detail::uncaughtException() = CenterTrail::text();     // read by the reporter of macOS 11 only
        }
        catch (...) {}      // whatever happens here, the system's own report still comes
    }

    // Leaves the stack before the process ends. The system's report names a crash by the first function of ours on it: were this
    // one still there, every exception would be one and the same crash, here (seen on a real Mac, 31.12.2026).
    inline void onTerminate()
    {
        noteThrown();
        const auto next = previous() != nullptr ? previous() : static_cast<std::terminate_handler> (&std::abort);
        [[clang::musttail]] return next();
    }
}

inline void install (const juce::String& product, const juce::String& version, const juce::String& wrapper)
{
    static bool done = false;
    if (done) return;
    done = true;

    CenterTrail::start ((juce::int64) getpid());

   #if JUCE_MAC
    const bool systemWritesIt = juce::SystemStats::getOperatingSystemType() >= juce::SystemStats::MacOS_12;
   #else
    const bool systemWritesIt = false;
   #endif
    if (! systemWritesIt)
    {
        RoneCrashReporter::installCrashHandler (product, version, wrapper);
        std::set_terminate (RoneCrashReporter::detail::previousTerminate());     // ours in its place: its own copies the text of any exception
    }
    detail::systemThrow();      // looked up now, not in the middle of a throw
    detail::previous() = std::set_terminate (detail::onTerminate);
}
}

#if JUCE_MAC
// Every "throw" of this program comes through here on its way to the system's own function, and goes on as if it had not: an
// exception on the main thread is let out through all of the app to JUCE's message loop and ends it there, and the system's report
// then has the same place for each of them (seen on a real Mac, 31.12.2026). Hidden: no library sees this one.
// In one source file of a program only (MainComponent.cpp).
extern "C" __attribute__ ((used, noinline, visibility ("hidden"))) void roneCenterNoteThrow (void*, void*, void (*) (void*)) __asm__ ("___cxa_throw");
extern "C" void roneCenterNoteThrow (void* object, void* type, void (*destroy) (void*))
{
    auto& t = CenterCrashWatch::detail::lastThrow();
    if (! t.noting)      // never a second time inside itself
    {
        t.noting = true;
        t.object = object;
        t.type = type;
        t.count = ::backtrace (t.frames, (int) std::size (t.frames));
        t.noting = false;
    }
    const auto next = CenterCrashWatch::detail::systemThrow();
    [[clang::musttail]] return next (object, type, destroy);      // off the stack before it starts
}
#endif
#endif
