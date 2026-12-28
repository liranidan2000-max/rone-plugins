// What a held, swapped or broken BundleLicense.xml may do to the claims in it: nothing.
// (27.12.2026: a file that could not be read used to count as an empty one, and the
// next write erased the other side's claim or deleted the file.)
#include <JuceHeader.h>
#include <functional>
static std::function<void()> onRetry;    // called before every new look at the file: no test depends on the clock
static void retryWait() { if (onRetry) onRetry(); juce::Thread::sleep (20); }
#define RONE_LICENCE_RETRY_WAIT() retryWait()
#include "BundleLicenseFile.h"
#include "LicenseHandler.h"
#include <atomic>
#include <cstdio>
#include <thread>
#if ! JUCE_WINDOWS
 #include <fcntl.h>
 #include <sys/stat.h>
 #include <unistd.h>
#endif

namespace B = BundleLicenseFile;
static int passed = 0, failed = 0;
static void check (bool ok, const char* what)
{
    ++(ok ? passed : failed);
    std::printf ("%s  %s\n", ok ? "pass" : "FAIL", what);
    std::fflush (stdout);
}
static void section (const char* s) { std::printf ("\n-- %s\n", s); }

#ifdef OLD_CODE
static bool flush (bool = false) { return true; }
#else
static bool flush (bool atQuit = false) { return B::flushPending (atQuit); }
#endif

static juce::File file() { return B::getFile(); }
static juce::int64 now() { return juce::Time::currentTimeMillis(); }

/** Somebody else holds the file. Windows: opened with no sharing. Mac: no permission, and locked so nobody can put that right. */
struct Hold
{
   #if JUCE_WINDOWS
    HANDLE h = CreateFileW (file().getFullPathName().toWideCharPointer(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    bool ok() const { return h != INVALID_HANDLE_VALUE; }
    void release()  { if (ok()) CloseHandle (h); h = INVALID_HANDLE_VALUE; }
   #else
    const std::string p = file().getFullPathName().toStdString();
    bool on = chmod (p.c_str(), 0) == 0 && chflags (p.c_str(), UF_IMMUTABLE) == 0;
    bool ok() const { return on; }
    void release()  { if (on) { chflags (p.c_str(), 0); chmod (p.c_str(), 0644); } on = false; }
   #endif
    ~Hold() { release(); }
};

static void fresh()    // no file, nothing remembered, nothing waiting
{
    file().getParentDirectory().createDirectory();
    for (auto& f : file().getParentDirectory().findChildFiles (juce::File::findFiles, false)) f.deleteFile();
   #ifndef OLD_CODE
    B::detail::pending() = {};
    B::detail::lastKnown().reset();
    B::detail::markerWasChecked() = false;
   #endif
}
static void forget()   // as after a restart of the Center: the file stays, the memory goes
{
   #ifndef OLD_CODE
    B::detail::pending() = {};
    B::detail::lastKnown().reset();
    B::detail::markerWasChecked() = false;
   #endif
}
static void both()     // a serial from before the accounts, and two plugins bought outright
{
    fresh();
    B::writeSerial  (true, "KEY-1", "inst-1", "Test Person", now() - 1000);
    B::writeAccount (false, "RoneStutter,RoneThrow", now() - 500, "ENT", "SIG");
    forget();
}
static bool serialThere (const B::Contents& c)  { return c.serialLicensed && c.licenseKey == "KEY-1" && c.instanceId == "inst-1"; }
static bool accountThere (const B::Contents& c) { return c.products == "RoneStutter,RoneThrow" && c.entitlement == "ENT" && c.entitlementSig == "SIG"; }

/** Lets go at the second look. The old code never looks twice: there the hold ends by itself. */
struct ReleaseAtSecondLook
{
    int looks = 0;
    ReleaseAtSecondLook (std::function<void()> f) { onRetry = [this, f] { if (++looks == 2) f(); }; }
    ~ReleaseAtSecondLook() { onRetry = nullptr; }
};

/** The file can be read but not replaced. */
struct NoWrite
{
   #if JUCE_WINDOWS
    HANDLE h = CreateFileW (file().getFullPathName().toWideCharPointer(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    ~NoWrite() { CloseHandle (h); }
   #else
    const std::string p = file().getFullPathName().toStdString();
    NoWrite()  { chflags (p.c_str(), UF_IMMUTABLE); }
    ~NoWrite() { chflags (p.c_str(), 0); }
   #endif
};

/** Answers every request with one JSON text. */
struct FakeServer : juce::Thread
{
    juce::StreamingSocket listener;
    juce::CriticalSection cs;
    juce::String answer;
    std::atomic<int> asked { 0 };
    std::atomic<bool> listening { false };
    FakeServer() : Thread ("fake") { listening = listener.createListener (18427, "127.0.0.1"); startThread(); }
    ~FakeServer() override { signalThreadShouldExit(); listener.close(); stopThread (4000); }
    void say (const juce::String& s) { const juce::ScopedLock sl (cs); answer = s; }
    void run() override
    {
        while (! threadShouldExit())
        {
            std::unique_ptr<juce::StreamingSocket> c (listener.waitForNextConnection());
            if (c == nullptr) continue;
            juce::String request;
            char buf[2048];
            while (c->waitUntilReady (true, 500) == 1)
            {
                const int n = c->read (buf, sizeof (buf), false);
                if (n <= 0) break;
                request += juce::String::fromUTF8 (buf, n);
                const auto head = request.indexOf ("\r\n\r\n");
                if (head >= 0 && request.length() - head - 4 >= request.fromFirstOccurrenceOf ("Content-Length:", false, true).getIntValue()) break;
            }
            ++asked;
            juce::String body;
            { const juce::ScopedLock sl (cs); body = answer; }
            const auto out = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: "
                             + juce::String (body.length()) + "\r\n\r\n" + body;
            c->write (out.toRawUTF8(), (int) out.getNumBytesAsUTF8());
        }
    }
};

template <typename F> static bool waitFor (F f, int ms = 6000)
{
    const auto end = juce::Time::getMillisecondCounter() + (juce::uint32) ms;
    while (juce::Time::getMillisecondCounter() < end)
    {
        if (f()) return true;
        juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
    }
    return f();
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (! file().getFullPathName().contains ("rone-licence-file-test")) { std::puts ("not the test file"); return 2; }

    section ("as before: a file that opens");
    fresh();
    check (! file().existsAsFile() && ! B::load().holdsSomething(), "no file = no claim");
    B::clearAccount(); B::clearSerial();
    check (! file().existsAsFile(), "clearing nothing writes nothing");
    both();
    check (serialThere (B::load()) && accountThere (B::load()), "both sides are kept");
    check (B::load().isBundleLicensed(), "a serial opens the bundle");
    B::clearAccount();
    check (serialThere (B::load()) && B::load().products.isEmpty() && B::load().entitlement.isEmpty(), "sign-out drops only the account");
    both(); B::clearSerial();
    check (accountThere (B::load()) && ! B::load().isBundleLicensed() && B::load().licenseKey.isEmpty(), "a revoked serial drops only the serial");
    B::clearAccount();
    check (! file().existsAsFile(), "nothing left = no file");
    both();
    { const auto t = B::load().lastValidationTime; B::writeAccount (false, "RoneStutter,RoneThrow", t - 99999, "ENT", "SIG");
      check (B::load().lastValidationTime == t, "the stamp never goes back"); B::clearAccount();
      check (B::load().lastValidationTime == t, "a sign-out does not touch the stamp"); }
    fresh();
    file().replaceWithText ("<RoneBundleLicense licensed=\"1\" licenseKey=\"OLD-KEY\" instanceId=\"i\" lastValidationTime=\"5\"/>");
    check (B::load().serialLicensed && B::load().licenseKey == "OLD-KEY", "an old single-writer file: serial");
    file().replaceWithText ("<RoneBundleLicense licensed=\"1\" licenseKey=\"account:a\" instanceId=\"i\" lastValidationTime=\"5\"/>");
    check (B::load().accountLicensed && B::load().licenseKey.isEmpty(), "an old single-writer file: account");

    section ("held for a moment");
    both(); { Hold h; ReleaseAtSecondLook l ([&] { h.release(); }); B::clearAccount(); }
    check (serialThere (B::load()) && B::load().products.isEmpty(), "sign-out: the serial stays, the account goes at once");
    both(); { Hold h; ReleaseAtSecondLook l ([&] { h.release(); }); B::clearSerial(); }
    check (accountThere (B::load()) && ! B::load().serialLicensed, "revoked serial: the bought plugins stay");
    both(); { Hold h; ReleaseAtSecondLook l ([&] { h.release(); }); check (serialThere (B::load()), "reading waits for it"); }

    section ("held for longer than the tries");
    both(); { Hold h; check (h.ok(), "the hold works"); B::clearAccount(); h.release(); }
    check (file().existsAsFile() && serialThere (B::load()), "sign-out: the serial is untouched");
    check (flush() && serialThere (B::load()) && B::load().products.isEmpty(), "and the account goes at the next try");
    both(); { Hold h; B::clearSerial(); h.release(); }
    check (file().existsAsFile() && accountThere (B::load()), "revoked serial: the bought plugins are untouched");
    check (flush() && accountThere (B::load()) && ! B::load().serialLicensed, "and the serial goes at the next try");
    both(); { Hold h; B::writeSerial (true, "KEY-1", "inst-1", "Test Person", now()); h.release(); }
    flush(); check (serialThere (B::load()) && accountThere (B::load()), "a serial validated again: the plugins stay");
    both(); { Hold h; B::writeAccount (true, "RoneRise", now(), "E2", "S2"); h.release(); }
    flush(); check (serialThere (B::load()) && B::load().products == "RoneRise" && B::load().accountLicensed && B::load().entitlement == "E2",
                    "a new purchase arrives, the serial stays");
    both(); { Hold h; B::clearAccount(); B::writeAccount (true, "RoneIron", now(), "E3", "S3"); h.release(); }
    flush(); check (serialThere (B::load()) && B::load().products == "RoneIron", "out and in again: the last wish counts");
    both(); { Hold h; B::writeAccount (true, "RoneIron", now(), "E3", "S3"); B::clearAccount(); B::clearSerial(); h.release(); }
    flush(); check (! file().existsAsFile(), "both sides left while held: no licence stays behind");
    both(); { Hold h; for (int i = 0; i < 3; ++i) flush(); h.release(); }
    check (serialThere (B::load()) && accountThere (B::load()), "nothing waiting: the minute check changes nothing");

    section ("being swapped, gone, broken");
    both(); B::load(); { const auto away = file().getSiblingFile ("away.xml"); file().moveFileTo (away);
              ReleaseAtSecondLook l ([&] { away.moveFileTo (file()); }); B::clearAccount(); }
    flush(); check (serialThere (B::load()), "a file away for a moment is not a deleted one");
    both(); B::load(); file().replaceWithText ("<RoneBundleLicense lic"); B::writeAccount (false, "RoneRise", now(), "E", "S");
    check (serialThere (B::load()) && B::load().products == "RoneRise", "broken text: what this Center knew is put back");
    both(); file().replaceWithText ("garbage"); B::writeAccount (false, "RoneRise", now(), "E", "S");
    check (B::load().products == "RoneRise" && ! B::load().serialLicensed, "broken text, nothing known: heals, invents nothing");
    both(); file().replaceWithText (""); check (! B::load().holdsSomething(), "an empty file claims nothing");
    both(); B::load(); file().deleteFile(); B::writeAccount (false, "RoneRise", now(), "E", "S");
    check (B::load().products == "RoneRise" && ! B::load().serialLicensed, "a deleted file is not brought back to life");

   #ifndef OLD_CODE
    section ("the Center ends while a sign-out waits");
    const auto marker = B::detail::signOutMarker();
    both(); { Hold h; B::clearAccount(); check (marker.existsAsFile(), "it is written down"); forget(); B::load(); h.release(); }
    check (file().loadFileAsString().contains ("KEY-1") && file().loadFileAsString().contains ("RoneThrow"), "still held at the next start: nothing changed yet");
    check (flush() && serialThere (B::load()) && B::load().products.isEmpty() && ! marker.existsAsFile(), "the next start signs out, the serial stays");
    both(); { Hold h; B::clearAccount(); h.release(); } forget();
    check (B::load().products.isEmpty() && ! marker.existsAsFile(), "also when the file is free at start");
    both(); { Hold h; B::clearAccount(); B::writeAccount (true, "RoneIron", now(), "E", "S"); check (! marker.existsAsFile(), "signed in again: the marker is gone"); h.release(); }
    flush(); forget(); check (B::load().products == "RoneIron" && serialThere (B::load()), "and the next start keeps the new account");
    both(); check (! marker.existsAsFile(), "no marker without a reason");

    section ("a file that opens and cannot be replaced");
    both(); { NoWrite n; const auto t0 = now(); B::writeAccount (true, "RoneRise", now(), "E", "S"); const auto first = now() - t0;
      check (! flush() && accountThere (B::load()) && serialThere (B::load()), "the old file stays whole");
      const auto t1 = now(); for (int i = 0; i < 50; ++i) flush(); const auto rest = now() - t1;
      std::printf ("      the write %d ms, 50 minute checks %d ms\n", (int) first, (int) rest);
      check (rest < 300, "the minute check does not block the window again and again"); }
    check (flush (true) && B::load().products == "RoneRise" && serialThere (B::load()), "at quit it is tried again, and lands");

    both(); { NoWrite n; const auto rest = [] { return (int) (B::detail::pending().notBefore - juce::Time::getMillisecondCounter()); };
      for (int i = 0; i < 3; ++i) B::writeAccount (true, "RoneRise", now(), "E", "S");
      check (rest() > 200000, "refused again and again: the tries grow apart");
      B::clearAccount(); check (rest() <= 60000, "but a sign-out is tried again within a minute"); }
    both(); { NoWrite n; B::writeAccount (true, "RoneRise", now(), "E", "S"); } file().deleteFile();
    check (flush (true) && serialThere (B::load()) && B::load().products == "RoneRise", "a write that failed half way and took the file along: both claims come back");

    section ("a file nobody lets go of");
    both(); { Hold h; B::writeAccount (true, "RoneRise", now(), "E", "S"); for (int i = 0; i < 8; ++i) flush();
      check (file().getParentDirectory().getNumberOfChildFiles (juce::File::findFiles) == 1, "is never moved away"); }
    flush(); check (serialThere (B::load()) && B::load().products == "RoneRise", "and gets both claims in the end");
   #if ! JUCE_WINDOWS
    both(); chmod (file().getFullPathName().toRawUTF8(), 0); B::writeAccount (true, "RoneRise", now(), "E", "S");
    check (serialThere (B::load()) && B::load().products == "RoneRise", "wrong permissions on our own file: put right at once, both claims kept");
   #endif
   #endif

   #if JUCE_MAC && ! defined (OLD_CODE)
    section ("a folder that refuses (support 7244E74B)");
    {
        const auto folder = file().getParentDirectory();
        const auto path = folder.getFullPathName().toStdString();
        const auto olds = [&] { return folder.getParentDirectory().findChildFiles (juce::File::findFilesAndDirectories, false, folder.getFileName() + ".old*"); };
        const auto clean = [&] { chflags (path.c_str(), 0); chmod (path.c_str(), 0755);
                                 for (auto& o : olds()) { chflags (o.getFullPathName().toRawUTF8(), 0); chmod (o.getFullPathName().toRawUTF8(), 0755); o.deleteRecursively(); }
                                 B::spareFile().getParentDirectory().deleteRecursively(); LicenceFolder::takeNote(); };
        clean();

        both(); check (LicenceFolder::takeNote().isEmpty() && olds().isEmpty(), "a folder that works: nothing said, nothing moved");

        both(); chmod (path.c_str(), 0555); B::writeAccount (true, "RoneRise", now(), "E", "S");
        check (serialThere (B::load()) && B::load().products == "RoneRise", "no permission to write: put right, both claims kept");
        check (olds().isEmpty() && LicenceFolder::takeNote().contains ("opened again"), "in place, and it is told once");
        check (LicenceFolder::takeNote().isEmpty(), "only once");

        both(); chmod (path.c_str(), 0); B::writeAccount (true, "RoneRise", now(), "E", "S");
        check (serialThere (B::load()) && B::load().products == "RoneRise", "closed altogether: the same");

        both(); chflags (path.c_str(), UF_IMMUTABLE); B::writeAccount (true, "RoneRise", now(), "E", "S");
        check (serialThere (B::load()) && B::load().products == "RoneRise" && ! B::licenceNotSaved(), "a locked folder: the same");
        clean();

        // An access list that denies us: chmod does not help, taking the list away does.
        const auto deny = [&] (const char* what) { std::system (("/bin/chmod +a 'everyone deny " + std::string (what) + "' '" + path + "'").c_str()); };
        for (auto* what : { "add_file,add_subdirectory", "add_file", "write,delete,append" })
        {
            both(); deny (what); B::writeAccount (true, "RoneRise", now(), "E", "S");
            check (serialThere (B::load()) && B::load().products == "RoneRise" && olds().isEmpty(), "an access list that says no: put right in place, both claims kept");
        }
        clean();

        // What a folder of the administrator's needs. No other user here, so ours stands in for it, closed
        // in every way we can close one; the commands are the real ones, only without the password.
        both(); folder.getChildFile ("it's a sub").createDirectory();
        check (! LicenceFolder::needsPassword (folder), "a folder that works never asks for a password");
        std::system (("/bin/chmod 555 '" + path + "/it'\\''s a sub'").c_str());
        deny ("add_file,add_subdirectory"); chmod (path.c_str(), 0555); chflags (path.c_str(), UF_IMMUTABLE);
        check (LicenceFolder::needsPassword (folder), "a closed one does");
        check (LicenceFolder::openWithPassword (folder) && ! LicenceFolder::needsPassword (folder), "and the password opens it");
        check (LicenceFolder::looksWritable (folder.getChildFile ("it's a sub")), "with the folders in it");
        B::writeAccount (true, "RoneRise", now(), "E", "S");
        check (serialThere (B::load()) && B::load().products == "RoneRise" && ! B::licenceNotSaved(), "and the licence lands");
        folder.getChildFile ("it's a sub").deleteRecursively(); clean();

        fresh(); folder.deleteRecursively(); folder.replaceWithText ("x"); B::writeAccount (false, "RoneRise", now(), "E", "S");
        check (B::load().products == "RoneRise", "a file where the folder should be: a folder again");
        clean(); fresh();

        // The file itself is locked, which the folder cannot put right: the second place, and the account page says so.
        both(); { NoWrite n; B::writeAccount (true, "RoneRise", now(), "E", "S");
          check (B::licenceNotSaved(), "still refused: the account page can say so");
          auto x = juce::parseXML (B::spareFile());
          check (x != nullptr && x->getStringAttribute ("ent") == "E" && x->getStringAttribute ("sig") == "S", "and VST MANAGER finds the signed licence in the second place"); }
        check (flush (true) && ! B::spareFile().existsAsFile() && ! B::licenceNotSaved(), "once the real place takes it, the second copy is gone");
        both(); { NoWrite n; B::writeAccount (true, "RoneRise", now(), "E", "S"); B::clearAccount();
          check (! B::spareFile().existsAsFile() && ! B::licenceNotSaved(), "a sign-out leaves no second copy"); }
        flush (true); clean(); fresh();
    }
   #endif

    section ("both sides writing while the file is grabbed again and again (6 s)");
    both(); B::load();
    { std::atomic<bool> stop { false }; std::atomic<int> grabs { 0 };
      std::thread grab ([&] { juce::Random r (7); while (! stop) { { Hold h; if (h.ok()) ++grabs; juce::Thread::sleep (r.nextInt (120)); } juce::Thread::sleep (r.nextInt (25)); } });
      int gone = 0, lostSerial = 0, lostAccount = 0;
      std::thread a ([&] { while (! stop) { B::writeAccount (false, "RoneStutter,RoneThrow", now(), "ENT", "SIG"); juce::Thread::sleep (7); } });
      std::thread s ([&] { while (! stop) { B::writeSerial (true, "KEY-1", "inst-1", "Test Person", now()); juce::Thread::sleep (9); } });
      const auto t = now();
      while (now() - t < 6000 || (grabs < 25 && now() - t < 30000)) {
          if (! file().exists()) { juce::Thread::sleep (30); gone += ! file().exists(); }
          if (auto x = juce::parseXML (file())) { lostSerial += x->getStringAttribute ("licenseKey") != "KEY-1"; lostAccount += x->getStringAttribute ("products").isEmpty(); } juce::Thread::sleep (2); }
      stop = true; grab.join(); a.join(); s.join(); flush (true);
      std::printf ("      %d grabs, file gone %d times, serial missing %d times, plugins missing %d times\n", grabs.load(), gone, lostSerial, lostAccount);
      check (grabs >= 25 && gone == 0 && lostSerial == 0 && lostAccount == 0, "no claim was ever missing from the file");
      check (serialThere (B::load()) && accountThere (B::load()), "and both are there at the end"); }

    section ("the real LicenseHandler, against a server inside this test");
    {
        FakeServer server;
        check (server.listening, "the test server is up");
        const juce::String yes = "{\"valid\":true,\"meta\":{\"store_id\":285646,\"product_id\":827526}}", no = "{\"valid\":false}";

        both(); server.say (yes);
        { LicenseHandler h; h.initialize(); check (h.isLicensed(), "start with a file that opens"); waitFor ([&] { return server.asked >= 1; }); waitFor ([] { return false; }, 200); }

        both();
        { LicenseHandler h; int told = 0; h.onLicenseStateChanged = [&] (bool on) { told += on; };
          { Hold hold; h.initialize(); check (! h.isLicensed(), "start while the file is held: closed"); }
          check (waitFor ([&] { return h.isLicensed(); }), "opens by itself when it is let go");
          check (told == 1, "and the window is told, once");
          waitFor ([] { return false; }, 400); }
        check (serialThere (B::load()) && accountThere (B::load()), "and the file is whole");

        both(); server.say (no);
        { LicenseHandler h; bool told = false; h.onLicenseStateChanged = [&] (bool on) { told = ! on; };
          h.initialize(); { Hold hold; check (waitFor ([&] { return told; }), "the server revokes the serial while the file is held"); }
          check (! h.isLicensed(), "the Center closes at once"); }
        check (accountThere (B::load()), "the plugins bought outright stay");
        flush(); check (accountThere (B::load()) && ! B::load().serialLicensed, "and the serial goes");

        fresh(); B::writeSerial (true, "KEY-1", "inst-1", "Test Person", now() - 10LL * 24 * 3600 * 1000); forget(); server.say (yes);
        { LicenseHandler h; int told = 0; h.onLicenseStateChanged = [&] (bool on) { told += on; };
          { Hold hold; h.initialize(); }
          check (waitFor ([&] { return h.isLicensed(); }) && told == 1, "10 days without a check, held at start: opens after the server says yes, and tells the window"); }

        fresh(); server.say (yes); const int before = server.asked;
        { LicenseHandler h; h.initialize(); waitFor ([] { return false; }, 900); check (! h.isLicensed() && server.asked == before, "no file: closed, and the server is not asked"); }
    }

    fresh(); file().getParentDirectory().deleteRecursively();
    std::printf ("\n%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
