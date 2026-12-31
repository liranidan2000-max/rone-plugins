// CenterCrashProof                 all the checks (exit 1 when one fails)
// CenterCrashProof crash <kind>    one real crash, by the Center's own crash watch (the checks start these)
// CenterCrashProof read <file.ips> what the Center would send for that macOS report
#if __APPLE__
 #import <Foundation/Foundation.h>      // before JUCE, which has names of its own for the same things
 #include <crt_externs.h>
 #include <signal.h>
 #include <spawn.h>
 #include <sys/wait.h>
#endif
#include <JuceHeader.h>
#include <system_error>
#include <thread>

// Before the Center's headers: their folder becomes TEMP's, so a test can never put a report into the real queue.
#define userApplicationDataDirectory tempDirectory
#include "../../../RonePluginsCenter/Source/CenterCrashWatch.h"
#include "../../../RonePluginsCenter/Source/OsCrashScanner.cpp"
#undef userApplicationDataDirectory

#if JUCE_WINDOWS
 #define ROOM_OF_ITS_OWN __declspec (noinline)
#else
 #define ROOM_OF_ITS_OWN __attribute__ ((noinline))
#endif

static int failed = 0;
static void check (bool ok, const juce::String& what)
{
    if (! ok) ++failed;
    std::printf ("%s %s\n", ok ? "  ok  " : "FAILED", what.toRawUTF8());
}

//==============================================================================
static juce::String frames (std::initializer_list<const char*> list)
{
    juce::StringArray out;
    for (const auto* f : list)
    {
        const auto t = juce::StringArray::fromTokens (f, " ", {});
        out.add ("{\"imageIndex\":" + t[0] + ",\"imageOffset\":" + t[1] + (t.size() > 2 ? ",\"symbol\":\"" + t[2] + "\",\"symbolLocation\":8" : juce::String()) + "}");
    }
    return "[" + out.joinIntoString (",") + "]";
}

static juce::String ips (const juce::String& bodyFields, const juce::String& threads, int faulting = 0, const juce::String& app = "RONE Plugins Center")
{
    return "{\"app_name\":\"" + app + "\",\"timestamp\":\"2026-12-31 18:13:02.00 +0200\",\"app_version\":\"2.1.83\",\"bug_type\":\"309\",\"incident_id\":\"A\"}\n"
           "{\"pid\":4711,\"procName\":\"RONE Plugins Center\",\"parentProc\":\"launchd\",\"procPath\":\"/Users/secret-name/Applications/x\","
           "\"captureTime\":\"2026-12-31 18:13:02.1234 +0200\",\"procLaunch\":\"2026-12-31 18:10:57.5000 +0200\",\"faultingThread\":" + juce::String (faulting) + ","
           + bodyFields + ",\"threads\":" + threads + ",\"usedImages\":["
           "{\"name\":\"libsystem_kernel.dylib\",\"path\":\"/usr/lib/system/libsystem_kernel.dylib\",\"uuid\":\"k\",\"arch\":\"arm64e\"},"
           "{\"name\":\"RONE Plugins Center\",\"path\":\"/Users/secret-name/RONE Plugins Center.app\",\"uuid\":\"11111111-2222-3333-4444-555555555555\",\"arch\":\"arm64\",\"CFBundleShortVersionString\":\"2.1.83\"},"
           "{\"name\":\"AppKit\",\"path\":\"/System/Library/Frameworks/AppKit.framework/AppKit\",\"uuid\":\"a\",\"arch\":\"arm64e\"},"
           "{\"name\":\"Other\",\"path\":\"/Library/secret-vendor/Other\",\"uuid\":\"o\",\"arch\":\"arm64\"}]}";
}

static void readsMacReports()
{
    std::printf ("\nmacOS reports\n");
    const auto main = "{\"id\":1,\"frames\":" + frames ({ "0 100 __pthread_kill", "2 512 -[NSApplication", "1 4660" }) + "}";
    OsCrashScanner::Crash c;

    check (OsCrashScanner::readIps (ips ("\"exception\":{\"type\":\"EXC_CRASH\",\"signal\":\"SIGABRT\"},\"termination\":{\"namespace\":\"SIGNAL\",\"code\":6},"
        "\"asi\":{\"libc++abi.dylib\":[\"terminating due to uncaught exception of type std::__1::system_error: mutex lock failed: Invalid argument\"],\"libsystem_c.dylib\":[\"abort() called\"]}",
        "[" + main + "]"), c), "a C++ exception is read");
    check (c.message == "RONE Plugins Center+0x1234 EXC_CRASH SIGABRT in RONE Plugins Center", "the message is the one it always was: " + c.message);
    check (c.stack == "libsystem_kernel.dylib+0x64\nAppKit+0x200\nRONE Plugins Center+0x1234", "and so is the stack");
    check (c.details.startsWith ("host: RONE Plugins Center 2.1.83\nexception: EXC_CRASH SIGABRT\ncrashed at: libsystem_kernel.dylib+0x64\nbuild: uuid 11111111-2222-3333-4444-555555555555\nsource: macOS crash report\n"), "and so are the first lines");
    check (c.details.contains ("\nuncaught exception std::system_error: mutex lock failed: Invalid argument\n"), "what was thrown");
    check (c.details.contains ("\nran for: 125 s\n") && c.details.contains ("\nended by: SIGNAL 6\n") && c.details.contains ("\nprocessor: arm64\n"), "how long, how, on what");
    check (c.details.contains ("\ncrashed thread (main):\n  libsystem_kernel.dylib+0x64 __pthread_kill\n"), "a system function by its name");
    check (c.pid == 4711 && c.atMs == juce::Time::fromISO8601 ("2026-12-31T16:13:02Z").toMilliseconds() && c.launchedMs == c.atMs - 125000, "which run, and when");
    check (c.version == "2.1.83", "the version, off the module");
    check (OsCrashScanner::readIps (ips ("\"exception\":{\"type\":\"EXC_CRASH\",\"signal\":\"SIGABRT\"}", "[{\"id\":1,\"frames\":" + frames ({ "3 140702832421760", "0 100", "1 4660" }) + "}]")
                                          .replace ("{\"name\":\"Other\",\"path\":\"/Library/secret-vendor/Other\"", "{\"path\":\"\""), c)
           && c.stack.startsWith ("?+0x0\nlibsystem_kernel.dylib+0x64\n") && ! c.details.contains ("0x7ff"), "a module without a name (Rosetta's) keeps its place and says no address");
    check (OsCrashScanner::readIps (ips ("\"exception\":{\"type\":\"EXC_CRASH\",\"signal\":\"SIGABRT\"}", "[" + main + "]").replace (",\"CFBundleShortVersionString\":\"2.1.83\"", ""), c)
           && c.version == "2.1.83", "and when the module has none, the one the system says itself");

    check (OsCrashScanner::readIps (ips ("\"translated\":true,\"exception\":{\"type\":\"EXC_BAD_ACCESS\",\"signal\":\"SIGSEGV\",\"subtype\":\"KERN_INVALID_ADDRESS at 0x0000000000000010 secret\"}",
        "[" + main + ",{\"id\":2,\"name\":\"secret thread\",\"frames\":" + frames ({ "1 16", "3 32 secretFunction" }) + "},{\"id\":3,\"frames\":" + frames ({ "0 7" }) + "},{\"id\":4,\"frames\":" + frames ({ "0 9", "1 48" }) + "}]", 1), c), "a bad access on another thread is read");
    check (c.details.contains ("\nmemory: KERN_INVALID_ADDRESS at 0x0000000000000010\n") && c.details.contains ("processor: arm64 translated"), "the address it touched");
    check (c.details.contains ("\nmain thread:\n") && c.details.contains ("\nthread 3:\n") && ! c.details.contains ("\nthread 2:"), "the main thread and the ones with our code, no others");
    check (c.details.contains ("  Other+0x20\n") && ! c.details.contains ("secretFunction"), "another maker's module by its offset only");

    check (OsCrashScanner::readIps (ips ("\"exception\":{\"type\":\"EXC_CRASH\",\"signal\":\"SIGABRT\"},\"asi\":{\"CoreFoundation\":[\"*** Terminating app due to uncaught exception 'NSInvalidArgumentException', reason: 'secret /Users/secret-name/song.flp'\"]},"
        "\"lastExceptionBacktrace\":" + frames ({ "2 1 objc_exception_throw", "1 43981" }), "[" + main + "]"), c), "an exception of the system's own kind is read");
    check (c.details.contains ("\nuncaught exception NSInvalidArgumentException: (its text is not sent)\n") && c.details.contains ("\nthrown at:\n  AppKit+0x1 objc_exception_throw\n  RONE Plugins Center+0xabcd\n"), "and says where it was thrown");
    check (! (c.details + c.message + c.stack).containsIgnoreCase ("secret"), "no text, path or name of anyone in it");

    check (OsCrashScanner::readIps (ips ("\"exception\":{\"type\":\"EXC_CRASH\",\"signal\":\"SIGABRT\"},\"asi\":{\"x\":[\"terminating due to uncaught exception of type std::runtime_error: cannot open /Users/secret-name/a.wav\"]}", "[" + main + "]"), c)
           && c.details.contains ("uncaught exception std::runtime_error: (its text is not sent)") && ! c.details.contains ("secret"), "a text nobody knows stays on the computer");

    const auto onlySystem = "{\"frames\":" + frames ({ "0 100 abort", "2 512 b" }) + "}";
    check (OsCrashScanner::readIps (ips ("\"exception\":{\"type\":\"EXC_CRASH\",\"signal\":\"SIGABRT\"},\"lastExceptionBacktrace\":" + frames ({ "2 1 objc_exception_throw", "1 43981" }), "[" + onlySystem + "]"), c)
           && c.message.startsWith ("RONE Plugins Center+0xabcd ") && c.stack == "libsystem_kernel.dylib+0x64\nAppKit+0x200", "ours, when only the throw shows it");
    check (! OsCrashScanner::readIps (ips ("\"exception\":{\"type\":\"EXC_CRASH\",\"signal\":\"SIGABRT\"}", "[" + onlySystem + "," + main + "]", 0, "Live"), c), "in a DAW: not ours, when our code is only on another thread");
    const bool own = OsCrashScanner::readIps (ips ("\"exception\":{\"type\":\"EXC_CRASH\",\"signal\":\"SIGABRT\"}", "[" + onlySystem + "," + main + "]"), c);
    check (own && c.message == "The application crashed (EXC_CRASH SIGABRT in AppKit)" && c.product == "RONE Plugins Center" && c.version == "2.1.83"
           && c.details.contains ("\nbuild: uuid 11111111-") && c.details.contains ("\nthread 1:\n") && c.stack == "libsystem_kernel.dylib+0x64\nAppKit+0x200", "the Center itself: ours wherever it crashed, and no place of ours made up for it: " + c.message);
    check (OsCrashScanner::readIps (ips ("\"exception\":{\"type\":\"EXC_CRASH\",\"signal\":\"SIGABRT\"}", "[{\"frames\":[]}]"), c) && c.message.contains (" in ?)"), "also with an empty stack");
    check (OsCrashScanner::readIps (ips ("\"exception\":{\"type\":\"EXC_CRASH\",\"signal\":\"SIGABRT\"}", "[{\"triggered\":false,\"frames\":" + frames ({ "2 9" }) + "},{\"triggered\":true,\"frames\":" + frames ({ "9 9", "1 7" }) + "}]").replace ("\"faultingThread\":0,", ""), c)
           && c.message.startsWith ("RONE Plugins Center+0x7 ") && c.details.contains ("\ncrashed thread:\n  ?+0x0\n  RONE Plugins Center+0x7") && c.stack == "?+0x0\nRONE Plugins Center+0x7", "which thread, when only the thread says it; a frame of no module keeps its place");

    check (! OsCrashScanner::readIps (ips ("\"exception\":{\"type\":\"EXC_CRASH\",\"signal\":\"SIGABRT\"}", "[" + main + "]").replace ("\"faultingThread\":0,", ""), c), "nobody says which thread: none is picked");
    check (OsCrashScanner::utc (1793232000000LL) == "2026-10-29T00:00:00Z" && OsCrashScanner::utc (1782864000000LL) == "2026-07-01T00:00:00Z", "a time is the same in every clock: " + OsCrashScanner::utc (1793232000000LL));

    juce::StringArray many;
    for (int i = 0; i < 200; ++i) many.add ("{\"frames\":" + frames ({ "1 1", "2 2 a_long_function_name_of_the_system_that_takes_a_lot_of_place_in_a_report" , "2 3 b", "2 4 c", "2 5 d" }) + "}");
    const bool read = OsCrashScanner::readIps (ips ("\"exception\":{\"type\":\"EXC_CRASH\",\"signal\":\"SIGABRT\"}", "[" + many.joinIntoString (",") + "]", 5), c);
    check (read && c.details.length() < 5400, "never longer than what arrives: " + juce::String (c.details.length()));

    for (const juce::String junk : { "", "\n", "{}\n{}", "{\"bug_type\":\"309\"}\n{\"threads\":[{}],\"usedImages\":[],\"faultingThread\":0}", "{\"bug_type\":\"309\"}\n[1,2", "{\"bug_type\":\"298\"}\n{}" })
        check (! OsCrashScanner::readIps (junk, c), "a broken file gives nothing");
}

//==============================================================================
static void keepsTheSteps()
{
    std::printf ("\nthe last steps\n");
    namespace T = CenterTrail;
    T::detail::folder().deleteRecursively();
    T::start (1);
    check (T::text() == "last actions (second, action): 0 start", T::text());
    T::add ("page-on");
    for (int i = 0; i < 5; ++i) T::add ("getPlugins");
    T::add ("C:\\Users\\secret\\song.flp");
    check (T::text() == "last actions (second, action): 0 start, 0 page-on, 0 getPlugins*5, 0 other", "a repeat is counted, a word that is not on the list is not kept: " + T::text());
    for (int i = 0; i < 40; ++i) T::add (i % 2 == 0 ? "manifest" : "account");
    check (juce::StringArray::fromTokens (T::text(), ",", {}).size() == 25 && ! T::text().contains ("start"), "the newest 24");
    T::setThrown ("std::__1::system_error", "mutex lock failed: Invalid argument");
    check (T::text().startsWith ("uncaught exception std::system_error: mutex lock failed: Invalid argument\nlast actions"), "and what was thrown");
    T::setThrown ("Some::Box<int>", {});
    T::setThrown ("secret type (x)", "secret");
    check (! T::text().contains ("secret"), "never its text");

    for (const auto* w : T::words) if (std::strlen (w) >= T::detail::wordSize) check (false, juce::String ("too long: ") + w);
    const auto same = []
    {
        juce::MemoryBlock kept;
        const auto files = T::detail::folder().findChildFiles (juce::File::findFiles, false, "1-*.bin");
        return files.size() == 1 && files[0].loadFileAsData (kept) && kept.getSize() == sizeof (T::detail::Record) && std::memcmp (kept.getData(), &T::detail::record(), kept.getSize()) == 0;
    };
    check (same(), "and the file says what the memory says");

    // two earlier runs with the same process id, and files that are not ours
    const auto now = juce::Time::currentTimeMillis();
    auto put = [&] (int pid, juce::int64 started, const char* word)
    {
        T::detail::Record r {};
        std::memcpy (r.magic, T::detail::mark, 8);
        r.startedMs = started; r.count = 1; r.steps[0].second = 3; r.steps[0].times = 1;
        juce::String (word).copyToUTF8 (r.steps[0].word, sizeof (r.steps[0].word));
        T::detail::folder().getChildFile (juce::String (pid) + "-" + juce::String (started) + ".bin").replaceWithData (&r, sizeof (r));
    };
    put (77, now - 500000, "quit"); put (77, now - 100000, "manifest"); put (770, now - 100000, "account"); put (78, now - 9000, "secret");
    T::detail::folder().getChildFile ("77-1.bin").replaceWithText ("junk");
    check (T::of (77, now - 501000, now - 300000) == "last actions (second, action): 3 quit", "the run the system started then");
    check (T::of (77, now - 100500, now) == "last actions (second, action): 3 manifest", "the later one with the same number");
    check (T::of (77, now - 400000, now - 300000).isEmpty() && T::of (77, now - 90000, now).isEmpty(), "another run with that number, whose own steps are missing: nothing");
    check (T::of (77, 0, now).isEmpty() && T::of (77, now - 100500, 0).isEmpty(), "without both times: nothing");
    check (T::of (78, now - 9500, now).isEmpty(), "a word somebody put into the file is not read out");
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    for (int i = 0; i < 2000; ++i) T::add (i % 2 == 0 ? "manifest" : "account");
    std::printf ("       one step costs %.3f ms\n", (juce::Time::getMillisecondCounterHiRes() - t0) / 2000.0);
    check (same(), "and the file still says it");
    const auto own = T::detail::folder().findChildFiles (juce::File::findFiles, false, "1-*.bin")[0];
    for (int i = 0; i < 40; ++i) put (1000 + i, now - 1000000 - i, "closed");
    T::tidy();
    check (T::detail::folder().getNumberOfChildFiles (juce::File::findFiles) == 20 && own.existsAsFile(), "a few files stay, not one per start, and this run's own");
}

//==============================================================================
static int volatile zero = 0;
#if JUCE_MSVC
 #pragma warning (disable: 4717)
#endif
static int deep (int n) { char volatile block[4096]; block[n % 4096] = (char) n; return deep (n + 1) + block[(n * 7) % 4096]; }

struct Unfinished { Unfinished() { call(); } virtual ~Unfinished() = default; void call() { run(); } virtual void run() = 0; };
struct Finished : Unfinished { void run() override { ++*const_cast<int*> (&zero); } };

static ROOM_OF_ITS_OWN void throwsFar() { throw std::length_error ("secret"); }
static ROOM_OF_ITS_OWN void messageLoop() noexcept { throwsFar(); }      // as JUCE's: what is thrown below ends the app here
struct Thrower { ~Thrower() { throw std::logic_error ("secret"); } };      // on the way out of another one

static void crashNow (const juce::String& kind)
{
    CenterCrashWatch::install ("RONE Plugins Center", "1.0.0", "Center");
    CenterTrail::add ("page-on");
    CenterTrail::add ("installPlugin");
    const auto body = [kind]
    {
        if (kind.endsWith ("caught"))
        {
            try { throw std::runtime_error ("dealt with"); } catch (const std::exception&) {}
            std::abort();
        }
        if (kind.endsWith ("mutex"))    throw std::system_error (std::make_error_code (std::errc::invalid_argument), "mutex lock failed");
        if (kind.endsWith ("text"))     throw std::runtime_error ("cannot open C:\\Users\\secret\\song.flp");
        if (kind.endsWith ("null"))     *reinterpret_cast<int volatile*> ((juce::pointer_sized_int) (16 + zero)) = 1;
        if (kind.endsWith ("abort"))    std::abort();
        if (kind.endsWith ("noexcept")) []() noexcept { throw std::out_of_range ("secret"); }();
        if (kind.endsWith ("loop"))     messageLoop();
        if (kind.endsWith ("virtual"))  { Finished f; }
        if (kind.endsWith ("rethrow"))  { try { throw std::runtime_error ("secret"); } catch (const std::exception&) { throw; } }
        if (kind.endsWith ("unwind"))   { try { Thrower t; throw std::runtime_error ("secret"); } catch (const std::exception&) {} }
        if (kind.endsWith ("overflow")) zero = deep (zero);
       #if JUCE_MAC
        if (kind == "ns")               [[NSArray array] objectAtIndex: 5];
       #endif
    };
    if (kind.startsWith ("thread-")) std::thread (body).join(); else body();
}

#if JUCE_MAC
// The child's process id once a signal ended it, 0 when it did not crash (JUCE's ChildProcess says 0 for both).
static juce::int64 endedBySignal (const juce::String& self, const juce::String& kind)
{
    const std::string path = self.toStdString(), what = kind.toStdString();
    char mode[] = "crash";
    char* const args[] = { const_cast<char*> (path.c_str()), mode, const_cast<char*> (what.c_str()), nullptr };
    pid_t pid = 0;
    int state = 0;
    if (posix_spawn (&pid, path.c_str(), nullptr, nullptr, args, *_NSGetEnviron()) != 0)
        return 0;
    for (int i = 0; i < 300; ++i, juce::Thread::sleep (100))
        if (waitpid (pid, &state, WNOHANG) == pid)
            return WIFSIGNALED (state) ? (juce::int64) pid : 0;
    ::kill (pid, SIGKILL);
    waitpid (pid, &state, 0);
    return 0;
}
#endif

static void crashesForReal()
{
    std::printf ("\nreal crashes\n");
    const auto self = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName();
    const auto queue = RoneCrashReporter::getQueueDir();
    juce::StringArray places;
    juce::StringArray kinds { "mutex", "thread-mutex", "text", "null", "thread-null", "overflow", "abort", "thread-abort", "noexcept", "virtual", "caught", "thread-caught", "loop", "thread-loop", "rethrow", "thread-rethrow", "unwind", "thread-unwind" };
   #if JUCE_MAC
    kinds.add ("ns");
   #endif
    for (const auto& kind : kinds)
    {
        queue.deleteRecursively(); queue.createDirectory();
       #if JUCE_MAC
        const auto began = juce::Time::getCurrentTime();
        const auto pid = endedBySignal (self, kind);
        if (pid == 0)
       #else
        juce::ChildProcess child;
        if (! child.start (juce::StringArray { self, "crash", kind }) || ! child.waitForProcessToFinish (30000) || child.getExitCode() == 0)
       #endif
        {
            check (false, kind + ": it has to start, and to crash");
            continue;
        }

        const auto files = queue.findChildFiles (juce::File::findFiles, false, "*.json");
       #if JUCE_MAC
        check (files.isEmpty(), kind + ": nothing is written at the moment of the crash, the system does it");
        // The system's own report, a moment later. Read as if it were the Center's (this program has another name on
        // purpose: a Center installed on this Mac would take a crash of "RONE ..." for a customer's).
        const auto logs = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/Logs/DiagnosticReports");
        juce::File found;
        for (int i = 0; i < 120 && found == juce::File(); ++i, juce::Thread::sleep (250))
            for (const auto& f : logs.findChildFiles (juce::File::findFiles, true, "CenterCrashProof*.ips"))
                if (f.getLastModificationTime() >= began - juce::RelativeTime::seconds (1)      // a process id comes back
                    && (juce::int64) juce::JSON::parse (f.loadFileAsString().fromFirstOccurrenceOf ("\n", false, false))["pid"] == pid)
                    found = f;
        if (found == juce::File())
        {
            check (false, kind + ": the system wrote a report of this very child");
            continue;
        }
        OsCrashScanner::Crash c;
        const bool ours = OsCrashScanner::readIps (found.loadFileAsString().replace ("CenterCrashProof", "RONE Plugins Center"), c);
        found.deleteFile();     // this child's own: the system keeps 25 of one name and then writes no more of it (31.12.2026)
        const auto steps = CenterTrail::of (c.pid, c.launchedMs, c.atMs), endedAt = c.message;
        OsCrashScanner::addSteps (c);
        places.add (c.message.upToFirstOccurrenceOf (" EXC_", false, false));
        check (ours && steps.contains ("0 start, 0 page-on, 0 installPlugin") && ! (c.message + c.details + c.stack + steps).contains ("secret"), kind + ": " + c.message);
        if (kind.endsWith ("mutex"))
            check ((c.details + steps).contains ("uncaught exception std::system_error: mutex lock failed: Invalid argument"), kind + ": " + steps.upToFirstOccurrenceOf ("\n", false, false));
        if (kind.endsWith ("caught") || kind.endsWith ("abort") || kind == "virtual" || kind.contains ("null") || kind == "overflow")
            check (! (c.details + steps).contains ("uncaught exception"), kind + ": an exception that was caught is not blamed");
        else
            check ((c.details + steps).contains ("uncaught exception "), kind + ": the exception that ended it is");
        if (kind.endsWith ("mutex") || kind.endsWith ("text"))      // the report shows the throw itself
            check (steps.contains ("\nthrown at:\n  " + endedAt.upToFirstOccurrenceOf (" EXC_", false, false) + "\n")
                   && ! c.details.contains ("\nthrown at:\n") && c.message == endedAt && c.details.contains ("\nlast actions"), kind + ": the place noted is the one the system shows, said once");
        if (kind.endsWith ("rethrow") || kind.endsWith ("loop"))
            check (c.details.contains ("\nthrown at:\n  RONE Plugins Center+0x") && c.message != endedAt,
                   kind + ": where it was thrown, not where it ended (" + endedAt.upToFirstOccurrenceOf (" EXC_", false, false) + ")");
        if (kind == "ns")
            check ((c.details + steps).contains ("uncaught exception NS") && c.details.contains ("\nthrown at:\n"), "an exception of the system's own kind, and where it was thrown");
       #else
        const auto r = files.size() == 1 ? juce::JSON::parse (files[0].loadFileAsString()) : juce::var();
        const auto details = r["details"].toString();
        places.add (r["message"].toString().upToFirstOccurrenceOf (" ", false, false));
        if (kind.endsWith ("caught") || kind.endsWith ("abort") || kind == "virtual")
            check (r["message"].toString().endsWith (" abort()"), kind + ": an exception that was caught is not blamed");
        else if (! kind.contains ("null") && kind != "overflow")
            check (r["message"].toString().contains (kind.endsWith ("rethrow") ? " uncaught C++ exception" : kind.endsWith ("unwind") ? " uncaught C++ exception std::logic_error" : " uncaught C++ exception std::"), kind + ": the exception that ended it is");
        check (r["code"].toString() == "APP_CRASH" && details.contains ("last actions (second, action): 0 start, 0 page-on, 0 installPlugin") && ! (r["message"].toString() + details + r["stack"].toString()).contains ("secret"), kind + ": " + r["message"].toString().substring (0, 110));
       #endif
    }
   #if JUCE_MAC
    constexpr int different = 12;      // the exception of the system's own kind too
   #else
    constexpr int different = 11;
   #endif
    places.removeDuplicates (false);
    check (places.size() == different, "the place is where it happened, not the machinery of a crash: " + places.joinIntoString (", "));
}

int main (int argc, char** argv)
{
    const juce::StringArray args (argv + 1, argc - 1);
    if (args[0] == "crash") { crashNow (args[1]); return 0; }
    if (args[0] == "read")
    {
        OsCrashScanner::Crash c;
        const bool ours = OsCrashScanner::readIps (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]).loadFileAsString(), c);
        OsCrashScanner::addSteps (c);
        std::printf ("%s\n%s\n\n%s\n\n%s\n", ours ? "ours" : "not ours", c.message.toRawUTF8(), c.details.toRawUTF8(), c.stack.toRawUTF8());
        return ours ? 0 : 1;
    }
    if (args[0] == "scan")      // what the system recorded on this computer; reads only
    {
        const auto state = juce::File::createTempFile ("os-scan-state");
        OsCrashScanner::scan (state, [] (const OsCrashScanner::Crash& c) { std::printf ("[%s %s] %s\n%s\n\n", c.product.toRawUTF8(), c.version.toRawUTF8(), c.message.toRawUTF8(), c.details.toRawUTF8()); });
        state.deleteFile();
        return 0;
    }

    readsMacReports();
    keepsTheSteps();
    crashesForReal();
    std::printf ("\n%s\n", failed == 0 ? "ALL PASS" : (juce::String (failed) + " FAILED").toRawUTF8());
    return failed == 0 ? 0 : 1;
}
