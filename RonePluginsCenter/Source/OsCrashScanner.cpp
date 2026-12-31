#include "OsCrashScanner.h"
#include "UnnamedProduct.h"
#include "CenterTrail.h"
#include "../../Shared/RoneCrashReporter.h"
#include <atomic>
#include <regex>
#include <set>

#if JUCE_WINDOWS
 #include <windows.h>
 #include <winevt.h>
 #pragma comment (lib, "wevtapi.lib")
#endif

namespace OsCrashScanner
{

namespace
{
constexpr size_t maxPerPass = 10;      // a machine that crashed all week must not flood the queue
constexpr int repeatDays = 7;       // the same crash from the same machine, once a week
constexpr const char* centerName = "RONE Plugins Center";

bool isRoneName (const juce::String& s)
{
    return s.startsWith ("RONE ") || s.startsWith ("RONE_") || s.startsWith ("ReverseReverb")
        || UnnamedProduct::startsWithName (s)
        || (s.startsWith ("Rone") && juce::CharacterFunctions::isUpperCase (s[4]));
}

#if JUCE_WINDOWS
juce::String stem (const juce::String& fileName)
{
    return fileName.upToLastOccurrenceOf (".", false, false);
}

// The VST Manager hosts other people's plugins on purpose, so what dies inside it is
// usually theirs: it counts only when the faulting module is ours, like any other host.
bool isOwnApp (const juce::String& app)
{
    return isRoneName (app) && ! app.containsIgnoreCase ("VST MANAGER");
}

// Support #288/#289: a test program that died while a plugin was being written on the developer's
// own computer came in as a customer's crash. Nothing installed runs from a CMake build folder.
bool isBuildFolder (const juce::String& path)
{
    return path.contains ("_artefacts\\");
}

bool isSystemModule (const juce::String& module)
{
    return module.equalsIgnoreCase ("ntdll.dll") || module.equalsIgnoreCase ("KERNELBASE.dll")
        || module.equalsIgnoreCase ("ucrtbase.dll") || module.startsWithIgnoreCase ("VCRUNTIME140")
        || module.startsWithIgnoreCase ("MSVCP140") || module.equalsIgnoreCase ("unknown");
}

juce::String renderXml (EVT_HANDLE event)
{
    DWORD used = 0, properties = 0;
    EvtRender (nullptr, event, EvtRenderEventXml, 0, nullptr, &used, &properties);
    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER)
        return {};

    juce::HeapBlock<wchar_t> buffer (used / sizeof (wchar_t) + 1, true);
    if (! EvtRender (nullptr, event, EvtRenderEventXml, used, buffer.get(), &used, &properties))
        return {};
    return juce::String (buffer.get());
}

void readEvent (const juce::String& xml, juce::int64& recordId, juce::StringPairArray& data)
{
    auto root = juce::parseXML (xml);
    if (root == nullptr)
        return;

    if (auto* system = root->getChildByName ("System"))
        if (auto* id = system->getChildByName ("EventRecordID"))
            recordId = id->getAllSubText().getLargeIntValue();

    if (auto* system = root->getChildByName ("System"))
        if (auto* time = system->getChildByName ("TimeCreated"))
            data.set ("(time)", time->getStringAttribute ("SystemTime").substring (0, 19) + "Z");

    if (auto* eventData = root->getChildByName ("EventData"))
        for (auto* item : eventData->getChildIterator())
            data.set (item->getStringAttribute ("Name"), item->getAllSubText());
}

// " pdb <GUID><age>" of the file that crashed, read from the disk: the id the Support Center finds its symbols by.
// Only when the file is still the very build the event names (its link time), so an update in between never lends its own.
juce::String pdbOf (const juce::File& module, juce::uint32 stamp)
{
    // a drive in this computer only: a network folder that does not answer would hold up every scan
    if (stamp == 0 || GetDriveTypeW (module.getFullPathName().substring (0, 3).toWideCharPointer()) != DRIVE_FIXED)
        return {};
    juce::MemoryBlock head;
    juce::FileInputStream in (module);
    if (! in.openedOk())
        return {};

    const auto read = [&] (juce::int64 at, size_t n)
    {
        head.reset();
        return at >= 0 && at < in.getTotalLength() && in.setPosition (at) && in.readIntoMemoryBlock (head, (juce::pointer_sized_int) n) == n;
    };

    if (! read (0, sizeof (IMAGE_DOS_HEADER)))
        return {};
    IMAGE_DOS_HEADER dos;
    std::memcpy (&dos, head.getData(), sizeof (dos));
    IMAGE_NT_HEADERS64 nt;
    if (dos.e_magic != IMAGE_DOS_SIGNATURE || ! read (dos.e_lfanew, sizeof (nt)))
        return {};
    std::memcpy (&nt, head.getData(), sizeof (nt));
    if (nt.Signature != IMAGE_NT_SIGNATURE || nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC
        || nt.FileHeader.TimeDateStamp != stamp || nt.FileHeader.NumberOfSections > 96)
        return {};

    const auto sectionsAt = (juce::int64) dos.e_lfanew + (juce::int64) offsetof (IMAGE_NT_HEADERS64, OptionalHeader) + nt.FileHeader.SizeOfOptionalHeader;
    std::vector<IMAGE_SECTION_HEADER> sections (nt.FileHeader.NumberOfSections);
    if (sections.empty() || ! read (sectionsAt, sections.size() * sizeof (IMAGE_SECTION_HEADER)))
        return {};
    std::memcpy (sections.data(), head.getData(), head.getSize());

    const auto dir = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DEBUG];
    const auto count = juce::jmin ((DWORD) 16, dir.Size / (DWORD) sizeof (IMAGE_DEBUG_DIRECTORY));
    for (const auto& s : sections)
    {
        if (dir.VirtualAddress < s.VirtualAddress || dir.VirtualAddress - s.VirtualAddress >= s.SizeOfRawData)
            continue;
        std::vector<IMAGE_DEBUG_DIRECTORY> entries (count);
        if (count == 0 || ! read ((juce::int64) s.PointerToRawData + (dir.VirtualAddress - s.VirtualAddress), count * sizeof (IMAGE_DEBUG_DIRECTORY)))
            return {};
        std::memcpy (entries.data(), head.getData(), head.getSize());

        struct Rsds { DWORD signature; GUID guid; DWORD age; } cv;
        for (const auto& e : entries)
        {
            if (e.Type != IMAGE_DEBUG_TYPE_CODEVIEW || e.SizeOfData < sizeof (cv) || ! read (e.PointerToRawData, sizeof (cv)))
                continue;
            std::memcpy (&cv, head.getData(), sizeof (cv));
            if (cv.signature != 0x53445352)    // "RSDS"
                continue;
            auto hex = [] (juce::uint64 v, int digits) { return juce::String::toHexString ((juce::int64) v).toUpperCase().paddedLeft ('0', digits); };
            juce::String id (" pdb ");
            id << hex (cv.guid.Data1, 8) << hex (cv.guid.Data2, 4) << hex (cv.guid.Data3, 4);
            for (auto b : cv.guid.Data4)
                id << hex (b, 2);
            return id + "-" + juce::String::toHexString ((int) cv.age).toUpperCase();
        }
        return {};
    }
    return {};
}

void scanWindows (const juce::File& stateFile, const std::function<void (const Crash&)>& sink)
{
    const auto lastSeen = stateFile.loadFileAsString().trim().getLargeIntValue();

    const wchar_t* query = L"*[System[Provider[@Name='Application Error'] and (EventID=1000)"
                           L" and TimeCreated[timediff(@SystemTime) <= 1209600000]]]";   // 14 days

    const auto results = EvtQuery (nullptr, L"Application", query, EvtQueryChannelPath | EvtQueryReverseDirection);
    if (results == nullptr)
        return;

    juce::int64 newest = lastSeen;
    std::set<juce::String> told;
    int read = 0;
    bool done = false;

    while (! done && read < 300)
    {
        EVT_HANDLE events[16];
        DWORD returned = 0;
        if (! EvtNext (results, 16, events, 2000, 0, &returned))
            break;

        for (DWORD i = 0; i < returned; ++i)
        {
            juce::int64 recordId = 0;
            juce::StringPairArray data;
            readEvent (renderXml (events[i]), recordId, data);
            EvtClose (events[i]);
            ++read;

            newest = juce::jmax (newest, recordId);
            if (recordId <= lastSeen)
            {
                done = true;
                continue;
            }

            const auto app = data["AppName"];
            const auto module = data["ModuleName"];
            const auto moduleIsOurs = isRoneName (module);

            if (! moduleIsOurs && ! (isOwnApp (app) && isSystemModule (module)))
                continue;

            if (isBuildFolder (data["AppPath"]) || isBuildFolder (data["ModulePath"]))
                continue;

            const auto where = module + "+0x" + data["FaultingOffset"].trimCharactersAtStart ("0");

            Crash c;
            c.message = where + " exception 0x" + data["ExceptionCode"] + " in " + app;
            if (told.size() >= maxPerPass || ! told.insert (c.message).second)     // the same one again takes nobody's place
                continue;

            c.product = stem (moduleIsOurs ? module : app);
            c.version = moduleIsOurs ? data["ModuleVersion"] : data["AppVersion"];
            c.wrapper = module.endsWithIgnoreCase (".vst3") ? "VST3" : "Standalone";
            c.details = "host: " + app + " " + data["AppVersion"]
                      + "\nexception: 0x" + data["ExceptionCode"]
                      + "\ncrashed at: " + where
                      + "\nbuild: " + data["ModuleTimeStamp"].toUpperCase()
                      + (moduleIsOurs ? pdbOf (data["ModulePath"], (juce::uint32) data["ModuleTimeStamp"].getHexValue64()) : juce::String())
                      + "\nsource: Windows Application Error event";
            c.stack = where;
            c.pid = data["ProcessId"].getHexValue64();
            c.atMs = juce::Time::fromISO8601 (data["(time)"]).toMilliseconds();
            if (const auto made = data["ProcessCreationTime"].getHexValue64(); made > 0)
                c.launchedMs = made / 10000 - 11644473600000LL;      // Windows counts from 1601, in tenths of a microsecond
            sink (c);
        }
    }

    EvtClose (results);

    if (newest != lastSeen)
        stateFile.replaceWithText (juce::String (newest));
}
#endif

constexpr int maxFrames = 32;       // looked at, and sent

juce::String imageName (const juce::var& image)
{
    return image["name"].toString();
}

// ---- What a macOS report says beyond the stack. Every value is a number, a word from a closed list, or a name in a
// program: a report holds texts of other people's plug-ins and of the host, and those are never copied.

// "2026-12-31 18:13:02.1234 +0200"
juce::int64 ipsTime (const juce::String& s)
{
    return std::regex_match (s.toStdString(), std::regex (R"(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d(\.\d+)? [+-]\d{4})"))
         ? juce::Time::fromISO8601 (s.substring (0, 10) + "T" + s.substring (11, 19) + s.getLastCharacters (5)).toMilliseconds() : 0;
}

juce::String capture (const juce::String& text, const char* pattern, int group = 1)
{
    std::smatch m;
    const auto t = text.substring (0, 4000).toStdString();
    return std::regex_search (t, m, std::regex (pattern)) ? juce::String (juce::CharPointer_UTF8 (m[(size_t) group].str().c_str())) : juce::String();
}

// "libsystem_c.dylib+0x7a1f0 abort": a function's name only out of the system's own libraries
juce::String frameLine (const juce::var& frame, const juce::Array<juce::var>& images)
{
    const int index = frame["imageIndex"];
    if (! juce::isPositiveAndBelow (index, images.size()))
        return "?+0x0";     // said, so that the next ones keep their place

    const auto& image = images.getReference (index);
    if (imageName (image).isEmpty())
        return "?+0x0";     // Rosetta's own code: an address that is another one in every run
    const auto path = image["path"].toString();
    auto line = imageName (image) + "+0x" + juce::String::toHexString ((juce::int64) frame["imageOffset"]);
    if (path.startsWith ("/System/") || path.startsWith ("/usr/lib/"))
    {
        const auto name = capture (frame["symbol"].toString(), R"(^([\w$.:~+\-\[\] ]{2,80})$)");
        if (name.isNotEmpty())
            line << " " << name;
    }
    return line;
}

juce::String why (const juce::var& body)
{
    juce::String said;
    if (auto* asi = body["asi"].getDynamicObject())
        for (const auto& p : asi->getProperties())
            if (auto* texts = p.value.getArray())
                for (const auto& t : *texts)
                    said << t.toString() << "\n";

    // "terminating due to uncaught exception of type std::__1::system_error: mutex lock failed: Invalid argument"
    if (const auto type = capture (said, R"(uncaught exception of type ([^\n]{3,400}))"); type.isNotEmpty())
        return CenterTrail::describeThrown (type.upToFirstOccurrenceOf (": ", false, false), type.fromFirstOccurrenceOf (": ", false, false));
    if (const auto type = capture (said, R"(uncaught exception '(NS[A-Za-z]{3,50}Exception)')"); type.isNotEmpty())
        return CenterTrail::describeThrown (type, {});

    static constexpr const char* known[][2] =
    {
        { "pointer being freed was not allocated", "a pointer that was never allocated was freed" },
        { "BUG IN CLIENT OF LIBMALLOC", "the heap was damaged" },
        { "BUG IN CLIENT OF LIBDISPATCH", "a dispatch queue was misused" },
        { "Must only be used from the main thread", "a main-thread call from another thread" },
        { "stack buffer overflow", "a stack buffer overflow" },
        { "Symbol not found", "a missing symbol" },
        { "Library not loaded", "a missing library" },
        { "Pure virtual function called", "a pure virtual call" },
        { "abort() called", "abort() was called" }
    };
    for (const auto& k : known)
        if (said.contains (k[0]))
            return "reason: " + juce::String (k[1]);
    return said.trim().isEmpty() ? juce::String() : "reason: another one";
}

// Everything after the lines that were always there. Bounded: the Support Center reads the first 6000 characters.
juce::String moreOf (const juce::var& body, const juce::var& image, const juce::Array<juce::var>& images,
                     const juce::Array<juce::var>& threads, int faulting)
{
    juce::String out;
    const auto line = [&] (const juce::String& s) { if (s.isNotEmpty() && out.length() + s.length() < 4800) out << "\n" << s; };

    if (const auto arch = image["arch"].toString(); arch == "arm64" || arch == "arm64e" || arch == "x86_64")
        line ("processor: " + arch + ((bool) body["translated"] ? " translated" : ""));
    if (const auto memory = capture (body["exception"]["subtype"].toString(), R"(^(KERN_[A-Z_]{3,40} at 0x[0-9a-f]{1,16}))"); memory.isNotEmpty())
        line ("memory: " + memory);
    if (const auto space = body["termination"]["namespace"].toString();
        juce::StringArray { "SIGNAL", "OBJC", "DYLD", "CODESIGNING", "LIBSYSTEM", "LIBXPC", "TCC", "WATCHDOG", "RUNNINGBOARD", "JETSAM" }.contains (space))
        line ("ended by: " + space + " " + juce::String ((juce::int64) body["termination"]["code"]));
    line (why (body));

    const auto began = ipsTime (body["procLaunch"].toString()), ended = ipsTime (body["captureTime"].toString());
    if (began > 0 && ended >= began)
        line ("ran for: " + juce::String ((ended - began) / 1000) + " s");

    const auto section = [&] (const juce::String& title, const juce::var& frames, int most)
    {
        const auto* list = frames.getArray();
        if (list == nullptr || list->isEmpty())
            return;
        line (title);
        for (int i = 0; i < juce::jmin (most, list->size()); ++i)
            line ("  " + frameLine (list->getReference (i), images));
    };

    // an exception of the system's own kind says where it was thrown, long after those frames are gone
    section ("thrown at:", body["lastExceptionBacktrace"], maxFrames);
    section ("crashed thread" + juce::String (faulting == 0 ? " (main):" : ":"), threads[faulting]["frames"], 24);
    if (faulting != 0)
        section ("main thread:", threads[0]["frames"], 16);

    int others = 0;
    for (int t = 1; t < threads.size() && others < 4; ++t)
        if (const auto* frames = threads[t]["frames"].getArray(); t != faulting && frames != nullptr)
            for (int i = 0; i < juce::jmin (20, frames->size()); ++i)
                if (const int index = frames->getReference (i)["imageIndex"]; juce::isPositiveAndBelow (index, images.size()) && isRoneName (imageName (images.getReference (index))))
                {
                    section ("thread " + juce::String (t) + ":", threads[t]["frames"], juce::jmax (8, i + 3));      // the frame it is here for is in it
                    ++others;
                    break;
                }
    return out;
}
} // namespace

bool readIps (const juce::String& text, Crash& c)
{
    const auto split = text.indexOfChar ('\n');      // a header line, then the report
    if (split <= 0)
        return false;

    const auto header = juce::JSON::parse (text.substring (0, split));
    if (header["bug_type"].toString() != "309")      // 309 is a crash
        return false;

    const auto body = juce::JSON::parse (text.substring (split + 1));
    const auto* images = body["usedImages"].getArray();
    const auto* threads = body["threads"].getArray();
    if (images == nullptr || threads == nullptr)
        return false;

    int faulting = body.hasProperty ("faultingThread") ? (int) body["faultingThread"] : -1;
    if (faulting < 0)
        for (int t = 0; t < threads->size(); ++t)
            if ((bool) (*threads)[t]["triggered"])
                faulting = t;
    if (! juce::isPositiveAndBelow (faulting, threads->size()))
        return false;

    const auto* frames = (*threads)[faulting]["frames"].getArray();
    if (frames == nullptr)
        return false;

    juce::StringArray stack;
    juce::String first, uuid, product, version;
    juce::var ours;

    const auto look = [&] (const juce::Array<juce::var>& list, bool keep)
    {
        for (int i = 0; i < juce::jmin (maxFrames, list.size()); ++i)
        {
            const auto& frame = list.getReference (i);
            const int index = frame["imageIndex"];
            if (! juce::isPositiveAndBelow (index, images->size()) || imageName ((*images)[index]).isEmpty())
            {
                if (keep) stack.add ("?+0x0");      // said, so that the next one is not taken for the place of the crash
                continue;
            }

            const auto& image = (*images)[index];
            const auto name = imageName (image);
            const auto where = name + "+0x" + juce::String::toHexString ((juce::int64) frame["imageOffset"]);
            if (keep)
                stack.add (where);

            // in the Center's file, but the compiler's: where a noexcept function ends the process
            if (first.isEmpty() && isRoneName (name) && ! (name == centerName && frame["symbol"].toString() == "__clang_call_terminate"))
            {
                first = where;
                uuid = image["uuid"].toString();
                product = name;
                version = image["CFBundleShortVersionString"].toString();
                ours = image;
            }
        }
    };
    look (*frames, true);

    // An exception of the system's own kind ends the app far from where it was thrown: a plug-in that threw one
    // inside a DAW is on that list only, and such a crash was never reported before 2.1.83.
    if (const auto* thrownAt = body["lastExceptionBacktrace"].getArray(); first.isEmpty() && thrownAt != nullptr)
        look (*thrownAt, false);

    // A crash of the Center itself is ours wherever it happened: from macOS 12 this report is the only one there is.
    // No frame of ours on that thread: said as it is, with no place of ours made up for it.
    const auto process = header["app_name"].toString();
    if (first.isEmpty() && process == centerName)
        for (const auto& image : *images)
            if (imageName (image) == centerName)
            {
                uuid = image["uuid"].toString();
                product = centerName;
                version = image["CFBundleShortVersionString"].toString();
                ours = image;
                break;
            }
    if (product.isEmpty())
        return false;

    // Support #219: VST MANAGER opens other companies' plugins in a copy of itself (--shoot / --scan), so that a
    // plugin dying there never takes the app down. That copy's crash still leaves a report under the app's own
    // name. Started by the app itself (parentProc = its own name) and dead outside RONE code (the plugin, dyld,
    // AudioToolbox): the guard did its job - not ours, not sent. A helper that dies in our own code still is, and so is
    // the Center, which opens nobody's plugins.
    const auto parent = body["parentProc"].toString();
    if (process != centerName && parent.isNotEmpty() && parent == body["procName"].toString() && stack[0] != first)
        return false;

    const auto exception = body["exception"]["type"].toString() + " " + body["exception"]["signal"].toString();

    // The first library that is not the machinery of ending a process: every abort of any kind has that on top.
    auto inside = stack.isEmpty() ? juce::String ("?") : stack[0];
    for (const auto& s : stack)
        if (! juce::StringArray { "libsystem_kernel.dylib", "libsystem_pthread.dylib", "libsystem_c.dylib", "libsystem_platform.dylib",
                                  "libc++abi.dylib", "libobjc.A.dylib", "?" }.contains (s.upToLastOccurrenceOf ("+0x", false, false)))
        {
            inside = s;
            break;
        }

    // The list of modules leaves the version out now and then, the header has it (seen on a real Mac, 31.12.2026).
    if (version.isEmpty() && process == product)
        version = capture (header["app_version"].toString(), R"(^(\d{1,4}(?:\.\d{1,5}){1,3})$)");

    c.product = product;
    c.version = version.isNotEmpty() ? version : "unknown";
    c.wrapper = process == product ? "Standalone" : "AU/VST3";
    c.message = first.isNotEmpty() ? first + " " + exception + " in " + process
                                   : "The application crashed (" + exception + " in " + inside.upToLastOccurrenceOf ("+0x", false, false) + ")";
    c.details = "host: " + process + " " + header["app_version"].toString()
              + "\nexception: " + exception
              + "\ncrashed at: " + stack[0]
              + "\nbuild: uuid " + uuid
              + "\nsource: macOS crash report"
              + moreOf (body, ours, *images, *threads, faulting);
    c.stack = stack.joinIntoString ("\n");
    c.pid = (juce::int64) body["pid"];
    c.atMs = ipsTime (body["captureTime"].toString());
    c.launchedMs = ipsTime (body["procLaunch"].toString());
    return true;
}

namespace
{
#if JUCE_MAC
void scanMac (const juce::File& stateFile, const std::function<void (const Crash&)>& sink)
{
    const auto lastScan = juce::Time (stateFile.loadFileAsString().trim().getLargeIntValue());
    const auto started = juce::Time::getCurrentTime();
    const auto dir = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/Logs/DiagnosticReports");
    std::set<juce::String> seen;    // the system moves a report to Retired as it is (its date too), so only one pass can meet both

    // two minutes twice: a report still being written is not lost, and one already sent is held back by its throttle
    const auto oldest = juce::jmax (lastScan - juce::RelativeTime::minutes (2), started - juce::RelativeTime::days (14));

    juce::Array<juce::File> files;
    for (const auto& folder : { dir, dir.getChildFile ("Retired") })
        for (const auto& f : folder.findChildFiles (juce::File::findFiles, false, "*.ips"))
            if (f.getLastModificationTime() > oldest && f.getSize() < 4 * 1024 * 1024 && seen.insert (f.getFileName()).second)
                files.add (f);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b) { return a.getLastModificationTime() > b.getLastModificationTime(); });

    std::set<juce::String> told;
    for (const auto& f : files)     // the newest first: of many, those are the ones that count, and the same one again takes nobody's place
        if (Crash c; told.size() < maxPerPass && readIps (f.loadFileAsString(), c) && told.insert (c.message).second)
            sink (c);

    stateFile.replaceWithText (juce::String (started.toMilliseconds()));
}
#endif
}

juce::String utc (juce::int64 ms)
{
    const auto t = (std::time_t) (ms / 1000);
    std::tm u {};
   #if JUCE_WINDOWS
    gmtime_s (&u, &t);
   #else
    gmtime_r (&t, &u);
   #endif
    char text[32] {};
    std::strftime (text, sizeof (text), "%Y-%m-%dT%H:%M:%SZ", &u);
    return text;
}

void addSteps (Crash& c)
{
    if (c.atMs > 0)      // the report itself carries the time it was found
        c.details << "\nhappened: " << utc (c.atMs);
    if (c.product != centerName)
        return;
    auto steps = CenterTrail::of (c.pid, c.launchedMs, c.atMs);
    if (steps.isEmpty())
        return;

   #if JUCE_MAC
    // The throw itself is on the crashed thread: that is the proof, and the one noted in the run adds nothing.
    if (c.details.contains (" __cxa_throw\n") && steps.contains ("thrown at:\n"))
        steps = steps.upToFirstOccurrenceOf ("thrown at:\n", false, false) + steps.fromFirstOccurrenceOf ("last actions", true, false);
   #endif
    c.details << "\n" << steps;

   #if JUCE_MAC
    // Thrown on the main thread, it ended the app from JUCE's message loop, one place for all of them: the one it was thrown at counts.
    if (const auto place = capture (steps, R"(thrown at:\n  (RONE Plugins Center\+0x[0-9a-f]{1,8}))"); place.isNotEmpty())
        c.message = place + " " + capture (c.details, R"(\nexception: ([A-Z_]{3,40} [A-Z0-9]{0,12})\n)") + " in " + centerName;
   #endif
}

void scan (const juce::File& stateFile, const std::function<void (const Crash&)>& sink)
{
    const auto withSteps = [&sink] (const Crash& crash)
    {
        auto c = crash;
        addSteps (c);
        sink (c);
    };

   #if JUCE_WINDOWS
    scanWindows (stateFile, withSteps);
   #elif JUCE_MAC
    scanMac (stateFile, withSteps);
   #else
    juce::ignoreUnused (stateFile, withSteps);
   #endif
}

void scanAsync (std::function<void()> then)
{
    static std::atomic<bool> running { false };
    if (running.exchange (true))
    {
        if (then) then();       // a pass that takes long holds up nothing that already waits to be sent
        return;
    }

    juce::Thread::launch ([after = std::move (then)]
    {
        scan (RoneCrashReporter::getReportsRoot().getChildFile ("os-scan.txt"), [] (const Crash& c)
        {
            const auto key = juce::String::toHexString (c.message.hashCode64());
            auto stamp = RoneCrashReporter::getReportsRoot().getChildFile ("throttle").getChildFile ("os" + key + ".t");

            if (stamp.existsAsFile()
                && juce::Time::getCurrentTime() - stamp.getLastModificationTime() < juce::RelativeTime::days (repeatDays))
                return;

            stamp.getParentDirectory().createDirectory();
            stamp.replaceWithText ("1");
            RoneCrashReporter::writeReport ("crash", c.product, c.version, c.wrapper, "OS_CRASH", c.message, c.details, c.stack);
        });
        CenterTrail::tidy();
        running = false;
        if (after) after();
    });
}

} // namespace OsCrashScanner
