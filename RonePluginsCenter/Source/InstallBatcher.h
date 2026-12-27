#pragma once

#include <JuceHeader.h>
#include "VersionChecker.h"
#include "PluginInUse.h"
#include "NetworkManager.h"
#include "OldVersionCleaner.h"
#include "MacAdmin.h"
#include "MacInstallerApp.h"
#include "DawDetector.h"

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <shellapi.h>
 #pragma comment (lib, "shell32.lib")
#endif

#if JUCE_MAC
 #include <sys/wait.h>
 #include <cstdio>
 #include <cerrno>
 #include <cstring>
#endif

// ============================================================================
// InstallBatcher - installs what was downloaded, all of it behind ONE
// permission prompt (Center 2.0).
//
// Every RONE installer needs admin rights. Before 2.0 each finished download
// launched its own installer thread: "Update All" meant one UAC prompt per
// plugin, installers that could overlap, and a 120-second limit that counted
// the time the prompt sat open - a user who read it first got "Install timed
// out" while setup went on in the background.
//
// Now a finished download waits here as "ready". Once nothing the user asked
// for is still downloading, everything ready goes in one batch:
//   Windows: the Center runs itself once, elevated, with --install-batch
//            <job file> <job hash>. That copy moves each installer into a folder
//            only an administrator can write (Program Files\RONE Plugins\
//            InstallCache - audit R048: the ProgramData folder used before 2.1.4
//            let every user write), hashes the copy against the manifest - the
//            file that runs is the file that was checked - and runs the
//            installers one after another, writing a result per plugin as it
//            goes. An hour per installer at most (R280).
//   macOS:   a plugin that is not on the Mac system-wide yet needs no password
//            at all (Center 2.1): its .pkg is hashed and unpacked as the user
//            and the bundles go into ~/Library/Audio/Plug-Ins and ~/Applications
//            (installUserDomain below). The rest - plugins a .pkg put in /Library
//            before, or whose user folder the user may not write to (2.1.1) -
//            go through one shell script run with administrator
//            privileges (one password prompt), the same copy - hash - install
//            for each .pkg.
// A plugin a DAW still has loaded (Windows) waits as "waiting for FL Studio"
// and joins the next batch once the DAW lets go, exactly as before.
// ============================================================================
class InstallBatcher : private juce::Thread
{
public:
    static constexpr const char* kFlag = "--install-batch";

    struct Item
    {
        juce::String id, name, registryKey, version, sha256;
        juce::String vst3Bundle, auBundle, standaloneExe;
        juce::File   installer;
    };

    struct Result
    {
        juce::String id;
        bool ok = false;
        bool rebootNeeded = false;     // unused since 2.1.4: Inno's exit 8 means nothing was installed (R195)
        bool declined = false;         // the permission prompt was refused
        int  exitCode = 0;
        juce::String code;             // for the page: "installed", "in_use", "in_use_host", "in_use_own", "declined",
                                       // "hash", "failed", "restart_needed", "install_aborted", "install_locked",
                                       // "installer_init_failed"
        juce::String message;          // English, for the page's fallback and the error report
        juce::String reason;           // what the installer itself said (its log / stderr), may be empty
        juce::String integrityNote;    // audit R024 stage 1: the job file did not match its hash (logged only)
        // 2.1.26 (support issues #8, #9): what the elevated copy saw, for the page's
        // params and the report's details - the programs holding the files (by
        // product name), the file Inno could not replace, and the machine's state
        // at a failure (free space, other installers) - the last one is for the
        // report only, never for the customer's screen.
        juce::String heldBy, lockedFile, diag;
    };

    // All three are called on the message thread.
    std::function<void (const juce::String& id, PluginStatus, const juce::String& waitingFor)> onStatus;
    std::function<void (const Result&)> onResult;
    std::function<void (const juce::String&)> onNotice; // something the user has to do now, for the page (Mac)
    std::function<void()> onIdle;                       // nothing ready, waiting or installing any more

    // Asked from the batch thread: is something the user wants still downloading?
    std::function<bool()> downloadsPending;

    InstallBatcher() : juce::Thread ("RONE-Install") { startThread(); }

    ~InstallBatcher() override
    {
        alive->store (false);
        signalThreadShouldExit();
        wake.signal();
        stopThread (8000);
    }

    // Message thread: a verified installer is here.
    void add (const Item& item)
    {
        {
            const juce::ScopedLock sl (lock);
            for (auto& e : entries)
                if (e.item.id == item.id)
                    return;
            entries.add ({ item });
        }
        lastAddMs.store (juce::Time::getMillisecondCounter());
        wake.signal();
    }

    // Message thread: "nothing more is downloading" may have just become true.
    void poke() { wake.signal(); }

    // Message thread. Only before its batch starts; false once it is installing.
    bool cancel (const juce::String& id)
    {
        const juce::ScopedLock sl (lock);
        for (int i = 0; i < entries.size(); ++i)
            if (entries.getReference (i).item.id == id)
            {
                if (entries.getReference (i).state == State::installing)
                    return false;
                entries.remove (i);
                return true;
            }
        return false;
    }

    // Message thread: the programs the waiting plugins (all of them, or only `id`) wait for, checked now -
    // a program that has closed since, or whose number went to another program, is not among them.
    PluginInUse::Holders holdersNow (const juce::String& id) const
    {
        PluginInUse::Holders all;
       #if JUCE_WINDOWS
        juce::Array<Entry> waiting;
        {
            const juce::ScopedLock sl (lock);
            for (auto& e : entries)
                if (e.state == State::waiting && (id.isEmpty() || e.item.id == id))
                    waiting.add (e);
        }
        for (auto& e : waiting)
        {
            juce::Array<juce::File> bundles;
            juce::File exe;
            holderFiles (e.item, bundles, exe);
            const auto h = PluginInUse::find (bundles, exe, &e.holderPids);
            for (auto pid : h.pids)      all.pids.addIfNotAlreadyThere (pid);
            for (auto pid : h.flHelpers) all.flHelpers.addIfNotAlreadyThere (pid);
            all.hosts.mergeArray (h.hosts);
            all.ownApp = all.ownApp || h.ownApp;
        }
       #else
        juce::ignoreUnused (id);
       #endif
        return all;
    }

    bool isBusy() const
    {
        const juce::ScopedLock sl (lock);
        return ! entries.isEmpty();
    }

    bool contains (const juce::String& id) const
    {
        const juce::ScopedLock sl (lock);
        for (auto& e : entries)
            if (e.item.id == id)
                return true;
        return false;
    }

    // ---- the elevated side (Windows) --------------------------------------
    static bool isCommandLineMode (const juce::String& commandLine) { return commandLine.contains (kFlag); }

    static bool runCommandLine (const juce::String& commandLine)
    {
        auto tokens = juce::StringArray::fromTokens (commandLine, true);
        const int at = tokens.indexOf (kFlag);
        if (at < 0) return false;
        if (at + 1 >= tokens.size()) return true;

       #if JUCE_WINDOWS
        const juce::File jobFile (tokens[at + 1].unquoted());

        // Audit R024, stage 1 (log only): the job sits in the user's %TEMP%, so it is
        // read ONCE, as bytes, and the same bytes are hashed and parsed - no second
        // read for a swap to slip into. The Center that wrote it passes the SHA256 of
        // what it wrote; a job that does not match is marked in every result
        // (jobHash) and reported by that Center, and - in this stage - still runs.
        // Stage 2 (a later release, once no false alarm was seen) refuses it.
        juce::MemoryBlock jobBytes;
        jobFile.loadFileAsData (jobBytes);
        const auto expectedJobHash = at + 2 < tokens.size() ? tokens[at + 2].unquoted().trim() : juce::String();
        const auto actualJobHash   = juce::SHA256 (jobBytes.getData(), jobBytes.getSize()).toHexString();
        const juce::String jobHashState = ! isSha256Hex (expectedJobHash)                 ? "absent"
                                        : actualJobHash.equalsIgnoreCase (expectedJobHash) ? "ok"
                                                                                           : "mismatch";

        const auto job = juce::JSON::parse (juce::String::fromUTF8 ((const char*) jobBytes.getData(), (int) jobBytes.getSize()));
        const juce::File resultFile (job.getProperty ("results", "").toString());
        auto* items = job.getProperty ("items", {}).getArray();
        if (items == nullptr || resultFile.getParentDirectory() != jobFile.getParentDirectory())
            return true;

        // Audit R048: the installers are staged in the Center's own folder under
        // Program Files, which standard users may only read. ProgramData\RONE
        // (before 2.1.4) let any user write - and swap - what was about to run
        // elevated. Only if that folder cannot be made does the old one serve,
        // so an install never fails over where it waits. A reparse point there
        // (made by an administrator) is reported, not refused, in this release.
        const auto legacyCacheDir = juce::File::getSpecialLocation (juce::File::commonApplicationDataDirectory)
                                        .getChildFile ("RONE").getChildFile ("InstallCache");
        auto cacheDir = juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory)
                            .getChildFile (RONE_INSTALL_DIR).getChildFile ("InstallCache");
        juce::String cacheNote;
        if (! cacheDir.createDirectory().wasOk())
        {
            cacheNote = "InstallCache could not be made in Program Files - used ProgramData";
            cacheDir = legacyCacheDir;
            cacheDir.createDirectory();
        }
        else if (isReparsePoint (cacheDir) || isReparsePoint (cacheDir.getParentDirectory()))
            cacheNote = "InstallCache or its parent is a reparse point";

        juce::Array<juce::var> results;
        auto writeResults = [&]
        {
            auto* o = new juce::DynamicObject();
            o->setProperty ("results", results);
            const auto tmp = resultFile.withFileExtension (".tmp");
            tmp.replaceWithText (juce::JSON::toString (juce::var (o)));
            tmp.moveFileTo (resultFile);
        };

        bool hung = false;
        for (auto& it : *items)
        {
            const auto id = it.getProperty ("id", "").toString();
            const juce::File source (it.getProperty ("path", "").toString());
            const auto sha = it.getProperty ("sha256", "").toString();

            // 2.1.26: the plugin's files a running program may hold (holderFiles,
            // written into the job by the Center), so THIS copy can ask who holds
            // them. It runs elevated and sees the module lists of a DAW started "as
            // administrator", which the Center itself cannot inspect (PluginInUse.h)
            // - five of the seven "install stopped midway" reports of issue #8 had
            // such an invisible holder. Read-only: paths compared against module
            // paths, nothing is ended from here.
            const auto name = it.getProperty ("name", "").toString();
            juce::Array<juce::File> holderBundles;
            if (auto* b = it.getProperty ("bundles", {}).getArray())
                for (auto& path : *b)
                    if (path.toString().isNotEmpty())
                        holderBundles.add (juce::File (path.toString()));
            const auto holderExeName = it.getProperty ("exe", "").toString();
            const juce::File holderExe = holderExeName.isNotEmpty() ? juce::File (holderExeName) : juce::File();

            auto* r = new juce::DynamicObject();
            r->setProperty ("id", id);
            if (jobHashState != "ok")    r->setProperty ("jobHash", jobHashState);
            if (cacheNote.isNotEmpty())  r->setProperty ("cacheNote", cacheNote);

            // Audit R280: the installer before this one hung and may still be running -
            // a second Inno setup must not start beside it.
            if (hung)
            {
                r->setProperty ("exitCode", -6);
                results.add (juce::var (r));
                writeResults();
                continue;
            }

            // Only an installer the Center downloaded beside this job file.
            // 2.1.27 (support #99): which test said no, so a -3 report is no longer one
            // sentence about antivirus. The first 2.1.26 report had no staging note at all,
            // so the copy never ran - a test here refused it. Short words, no paths: the
            // reason ends up in the report's title, and a path would split one problem
            // into one issue per user name.
            juce::String notSane;
            if (! id.containsOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_"))
                notSane = "not staged: unexpected plugin id";
            else if (source.getParentDirectory() != jobFile.getParentDirectory())
                notSane = "not staged: installer outside the download folder";
            else if (! source.getFileName().endsWithIgnoreCase ("_Installer.exe"))
                notSane = "not staged: unexpected installer name";
            else if (! source.existsAsFile())
                notSane = "not staged: the downloaded installer was gone";
            else if (sha.length() != 64)
                notSane = "not staged: no hash in the install job";
            const bool sane = notSane.isEmpty();
            juce::String copyErrors;
            int programDataError = 0;

            auto stageDir = cacheDir;
            auto copy = stageDir.getChildFile (id + "_Installer.exe");
            copy.deleteFile();
            bool copied = sane && source.copyFileTo (copy);
            const int programFilesError = (sane && ! copied) ? (int) GetLastError() : 0;
            if (sane && ! copied)
                copyErrors << "Program Files error " << programFilesError;
            // Support #165: when the second folder then works, Windows' own reason for the
            // first one goes into the report's details (the note itself keeps its words: it is
            // the report's title).
            juce::String stagingNote;

            // Audit R048 (review): staging in Program Files must never be why an install
            // fails where 2.1.3, which staged in ProgramData, would have run it - an
            // antivirus that will not let an unsigned .exe be written there, say. One more
            // try in the old folder, reported like the other staging notes.
            if (sane && ! copied && stageDir != legacyCacheDir)
            {
                copy.deleteFile();
                stageDir = legacyCacheDir;
                stageDir.createDirectory();
                copy = stageDir.getChildFile (id + "_Installer.exe");
                copy.deleteFile();
                copied = source.copyFileTo (copy);
                if (! copied)
                {
                    programDataError = (int) GetLastError();
                    copyErrors << ", ProgramData error " << programDataError;
                }
                stagingNote = "; the copy into Program Files was refused: " + windowsErrorWords (programFilesError);
                r->setProperty ("cacheNote", (cacheNote.isNotEmpty() ? cacheNote + "; " : juce::String())
                                                + "the copy into Program Files failed - used ProgramData");
            }

            // The log gets a fresh name every run: a hung installer from an earlier
            // batch may still hold the old one open, and Inno aborts Setup (installs
            // nothing) when it cannot create its /LOG file.
            const auto log = stageDir.getChildFile (id + "_" + juce::Uuid().toString().substring (0, 8) + "_Installer.log");

            if (! copied)
            {
                r->setProperty ("exitCode", -3);
                r->setProperty ("detail", notSane.isNotEmpty() ? notSane : "copy failed: " + copyErrors);
                // Support #99 (2.1.42 / 2.1.64): Windows said 112 (ERROR_DISK_FULL) or 39
                // (ERROR_HANDLE_DISK_FULL) for the copy - the disk is full, not an antivirus.
                // describe() tells the customer so, like support #8 (disk_full).
                const auto saysFull = [] (int e) { return e == 112 || e == 39; };
                if (saysFull (programFilesError) || saysFull (programDataError))
                    r->setProperty ("diskFull", copy.getFullPathName().substring (0, 2) + " "
                                                + juce::String (stageDir.getBytesFreeOnVolume() / (1024.0 * 1024.0 * 1024.0), 1)
                                                + " GB free");
            }
            else
            {
                juce::FileInputStream fis (copy);
                const juce::int64 stagedSize = copy.getSize();
                const bool matches = fis.openedOk() && juce::SHA256 (fis).toHexString().equalsIgnoreCase (sha);

                // A program the Center could not see still holds the files: say who,
                // and do not start an installer that would only roll back (exit 5).
                const auto heldBefore = matches ? PluginInUse::find (holderBundles, holderExe) : PluginInUse::Holders();

                if (! matches)
                    r->setProperty ("exitCode", -2);
                else if (! heldBefore.isEmpty())
                {
                    r->setProperty ("exitCode", 5);
                    r->setProperty ("heldBy", holderNames (heldBefore, name));
                }
                else
                {
                    // /LOG (audit R195): what Inno itself says comes back with a failure.
                    // Passed only when the Center could make that file itself, so the log
                    // can never be the reason an install does not run.
                    juce::StringArray args { copy.getFullPathName(), "/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART", "/SP-" };
                    if (log.create().wasOk())
                        args.add ("/LOG=" + log.getFullPathName());

                    int exitCode = 0;
                    int startError = 0;   // Windows' reason when it would not start the installer
                    auto runSetup = [&]
                    {
                        juce::ChildProcess setup;
                        SetLastError (0);
                        if (! setup.start (args, 0))
                        {
                            startError = (int) GetLastError();
                            return false;
                        }

                        // No time limit while setup runs; an hour is a hung installer, not a slow one.
                        for (int waited = 0; setup.isRunning() && waited < kInstallerHangMs; waited += 250)
                            juce::Thread::sleep (250);

                        if (setup.isRunning())
                        {
                            // R280: end it, and install nothing more in this batch. (This ends
                            // Inno's outer stub; a job object that ends its whole tree is stage 2.)
                            setup.kill();
                            hung = true;
                            exitCode = -4;
                        }
                        else
                            exitCode = (int) setup.getExitCode();
                        return true;
                    };

                    // Support #13 (30.11.2026, Center 2.1.56, three plugins in a row on one PC): Windows
                    // would not start the installer at all, and the report could not say why. Nothing
                    // ran, so a second try costs nothing: an antivirus that holds a new .exe while it
                    // scans it lets go after a few seconds. Windows' own reason goes into the report.
                    bool started = runSetup();
                    juce::String startNote;
                    if (! started)
                    {
                        startNote = "; Windows would not start it: " + windowsErrorWords (startError);
                        juce::Thread::sleep (3000);
                        started = copy.existsAsFile() && runSetup();
                        startNote << (started ? "; the second try a few seconds later started it"
                                              : copy.existsAsFile() ? "; the second try failed too: " + windowsErrorWords (startError)
                                                                    : juce::String ("; the staged installer was gone before the second try"));
                    }

                    if (started)
                    {
                        // Support #179 (17.11 + 23.11.2026, two PCs, three plugins): exit 1 = Inno never
                        // initialized, so nothing was touched and a second try costs nothing. Inno unpacks
                        // its real setup into %TEMP% and runs it from there; an antivirus that holds or bars
                        // programs in %TEMP%, or a TEMP that cannot be used, ends it right there. So once
                        // more, a few seconds later, with a TEMP of our own: beside the installer, where
                        // only an administrator can write.
                        juce::String firstTry;
                        if (exitCode == 1)
                        {
                            firstTry = "first try exit 1, " + installerLogState (log);
                            juce::Thread::sleep (3000);
                            const auto ownTemp = stageDir.getChildFile ("T" + juce::Uuid().toString().substring (0, 8));
                            if (ownTemp.createDirectory().wasOk())
                            {
                                const ScopedTemp temp (ownTemp.getFullPathName());
                                if (! runSetup())
                                    exitCode = 1;
                            }
                            ownTemp.deleteRecursively();
                            firstTry << "; second try with its own TEMP: exit " << exitCode
                                     << (exitCode != 0 ? ", " + installerLogState (log) : juce::String());
                        }
                        r->setProperty ("exitCode", exitCode);
                        juce::String lockedNote;

                        juce::String lockedFile;
                        const auto detail = installerLogDetail (log, lockedFile);
                        if (detail.isNotEmpty())
                            r->setProperty ("detail", detail);
                        if (lockedFile.isNotEmpty())
                            r->setProperty ("lockedFile", lockedFile);

                        // A file in use after all (the program opened between the check
                        // and the install): name it from here, where it can be seen.
                        if (exitCode == 5)
                        {
                            const auto heldAfter = PluginInUse::find (holderBundles, holderExe);
                            if (! heldAfter.isEmpty())
                                r->setProperty ("heldBy", holderNames (heldAfter, name));
                            // #160: our own app, open where find() cannot see it (as administrator,
                            // or for another Windows user) - the Center could not close it either.
                            else if (const auto how = PluginInUse::hiddenRunOf (holderExe); how.isNotEmpty())
                                r->setProperty ("heldBy", name + " (" + how + ")");
                            // #198 / #199: nobody seen - ask Windows who holds the very file Inno named.
                            else if (lockedFile.isNotEmpty())
                            {
                                const auto names = PluginInUse::namesHolding (juce::File (lockedFile));
                                if (! names.isEmpty())
                                    r->setProperty ("heldBy", names.joinIntoString (", "));
                                lockedNote = "; locked file: " + lockedFileState (juce::File (lockedFile), names);
                            }
                        }
                        if (exitCode != 0)
                            if (const auto full = fullDisk (copy, lockedFile, stagedSize); full.isNotEmpty())
                                r->setProperty ("diskFull", full);   // support #8: the customer is told so
                        if (exitCode != 0)
                            r->setProperty ("diag", installDiagnostics (copy, stagedSize) + lockedNote
                                                    + (firstTry.isNotEmpty() ? "; " + firstTry : juce::String())
                                                    + startNote + stagingNote);
                    }
                    else
                    {
                        r->setProperty ("exitCode", -5);   // R202: Windows would not start it - usually antivirus
                        r->setProperty ("diag", installDiagnostics (copy, stagedSize) + startNote + stagingNote);
                    }
                }
            }

            copy.deleteFile();
            log.deleteFile();
            results.add (juce::var (r));
            writeResults();
        }
       #endif
        return true;
    }

private:
    enum class State { ready, waiting, installing };

    // Apps of ours the Center may close for their update (opened again after).
    static bool closesForUpdate (const Item& item) { return item.id == "RoneVstManager"; }
    juce::StringArray reopenAfter;   // closed by the Center for this update; under lock

    struct Entry
    {
        Item item;
        State state = State::ready;
        bool inUseChecked = false;
        juce::Array<juce::uint32> holderPids;
        juce::String waitingFor;
        juce::uint32 waitStartMs = 0, lastCheckMs = 0;
        bool forced = false;              // waited half a day and goes in regardless (not re-checked)
    };

    void post (std::function<void()> fn)
    {
        juce::MessageManager::callAsync ([flag = alive, fn = std::move (fn)] { if (flag->load()) fn(); });
    }

    void postStatus (const juce::String& id, PluginStatus s, const juce::String& waitingFor = {})
    {
        post ([this, id, s, waitingFor] { if (onStatus) onStatus (id, s, waitingFor); });
    }

    void postResult (const Result& r)
    {
        post ([this, r] { if (onResult) onResult (r); });
    }

    static bool isSha256Hex (const juce::String& s)
    {
        return s.length() == 64 && s.containsOnly ("0123456789abcdefABCDEF");
    }

   #if JUCE_WINDOWS
    static constexpr int kInstallerHangMs = 3600000;   // an hour: a hung installer, not a slow one

    static bool isReparsePoint (const juce::File& f)
    {
        const auto attrs = GetFileAttributesW (f.getFullPathName().toWideCharPointer());
        return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
    }

    // The lines of an Inno /LOG that say why it stopped (audit R195), newest last,
    // without their time stamps. Empty when it says nothing of the kind.
    //
    // 2.1.26: led by the file Inno was placing when the first of them came ("File:
    // <path>") - Inno logs "Dest filename: <path>" before each file entry, and the
    // locked file's name is the one thing seven "DeleteFile failed; code 5" reports
    // lacked (support issue #8). First, because the report pipeline cuts the text
    // at a few hundred characters. `lockedFile` gets that path alone.
    static juce::String installerLogDetail (const juce::File& log, juce::String& lockedFile)
    {
        juce::StringArray why;
        juce::String lastDest;
        lockedFile.clear();
        bool lastKept = false;
        for (auto line : juce::StringArray::fromLines (log.loadFileAsString()))
        {
            line = line.trim();
            // "2026-10-13 12:00:00.000   Message" -> "Message"
            const bool stamped = line.length() > 24 && juce::CharacterFunctions::isDigit (line[0]) && line[4] == '-' && line[10] == ' ';
            if (stamped)
                line = line.substring (23).trim();

            // Support #8 (Center 2.1.67, 16.12.2026): Inno writes a message box's text on the lines
            // AFTER "Defaulting to Abort for suppressed message box (Abort/Retry/Ignore):", without a
            // time stamp. When that text held none of the words below, the report ended at the colon
            // and said nothing. A line without a stamp now rides on the line it continues.
            const bool says = line.containsIgnoreCase ("error") || line.containsIgnoreCase ("abort") || line.containsIgnoreCase ("failed");
            if (! stamped && lastKept && line.isNotEmpty() && ! why.isEmpty())
            {
                why.getReference (why.size() - 1) << " " << line;
                continue;
            }

            if (line.startsWithIgnoreCase ("Dest filename:"))
                lastDest = line.fromFirstOccurrenceOf (":", false, false).trim();
            lastKept = says;
            if (lastKept)
            {
                if (why.isEmpty())
                    lockedFile = lastDest;   // the file entry the first failure came under
                why.add (line);
            }
        }
        while (why.size() > 3)
            why.remove (0);
        if (why.isEmpty())
            return {};
        return ((lockedFile.isNotEmpty() ? "File: " + lockedFile + " | " : juce::String())
                + why.joinIntoString (" | ")).substring (0, 600);
    }

    // Support #179: what Inno's log held when it stopped, for the report only. Empty = the outer Setup.exe
    // never got its real setup running (it was barred in %TEMP%); lines say where the real setup stopped.
    // Lines that carry a profile path or the user's name are left out.
    static juce::String installerLogState (const juce::File& log)
    {
        juce::StringArray lines;
        for (auto line : juce::StringArray::fromLines (log.loadFileAsString()))
        {
            line = line.trim();
            if (line.length() > 24 && juce::CharacterFunctions::isDigit (line[0]) && line[4] == '-' && line[10] == ' ')
                line = line.substring (23).trim();
            if (line.isNotEmpty() && ! line.containsIgnoreCase ("\\Users\\") && ! line.containsIgnoreCase ("user"))
                lines.add (line.substring (0, 160));
        }
        if (lines.isEmpty())
            return "its log empty";
        while (lines.size() > 4)
            lines.remove (0);
        return "its log ended: " + lines.joinIntoString (" | ");
    }

    // Support #198 / #199: why Windows may have refused the file, for the report only - who holds it, the
    // read-only mark, and whether this administrator may delete it at all (a lock and a refusal are both
    // "code 5" to Inno). Opened and closed again; nothing is deleted here.
    static juce::String lockedFileState (const juce::File& file, const juce::StringArray& holders)
    {
        const auto path = file.getFullPathName();
        const auto attributes = GetFileAttributesW (path.toWideCharPointer());
        if (attributes == INVALID_FILE_ATTRIBUTES)
            return "gone now";

        juce::String s = holders.isEmpty() ? juce::String ("no program holds it") : "held by " + holders.joinIntoString (", ");
        if ((attributes & FILE_ATTRIBUTE_READONLY) != 0)
            s << ", read-only";
        HANDLE h = CreateFileW (path.toWideCharPointer(), DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE)
            s << ", opening it to delete says " << (int) GetLastError();
        else
        {
            CloseHandle (h);
            s << ", may be opened to delete";
        }
        return s;
    }

    // TEMP and TMP for the programs started while it lives; put back after.
    struct ScopedTemp
    {
        explicit ScopedTemp (const juce::String& dir)
            : temp (juce::SystemStats::getEnvironmentVariable ("TEMP", {})), tmp (juce::SystemStats::getEnvironmentVariable ("TMP", {}))
        {
            set (L"TEMP", dir);
            set (L"TMP", dir);
        }
        ~ScopedTemp()
        {
            set (L"TEMP", temp);
            set (L"TMP", tmp);
        }

    private:
        static void set (const wchar_t* name, const juce::String& value)
        {
            SetEnvironmentVariableW (name, value.isNotEmpty() ? value.toWideCharPointer() : nullptr);
        }
        const juce::String temp, tmp;
        JUCE_DECLARE_NON_COPYABLE (ScopedTemp)
    };

    // The programs a holder scan found, by product name; our own app by the plugin's name.
    static juce::String holderNames (const PluginInUse::Holders& h, const juce::String& ownName)
    {
        auto hosts = h.hosts;
        if (h.ownApp && ownName.isNotEmpty())
            hosts.addIfNotAlreadyThere (ownName);
        return hosts.joinIntoString (", ");
    }

    // 2.1.26: the machine as the installer left it, for the report only (support
    // issue #9: seven "installer code 1" reports with nothing to go on - Inno's
    // exit 1 is "Setup failed to initialize", before it opens its /LOG). Free
    // space where the copy ran and in %TEMP% (Inno unpacks there), whether the
    // staged copy survived setup (antivirus deletes it mid-run), and other
    // installers still running - another Inno setup (its is-XXXX.tmp\*.tmp
    // second stage) or msiexec.
    // Support #8 (2.1.62, 8.12.2026): Clipper stopped while copying a file, 0.0 GB free where the
    // installer unpacks and where it copies - the customer read "antivirus, a PDF or a full disk".
    // The drive that is (nearly) full, as "C: 0.1 GB free", or empty when every one has room:
    // where the copy is staged, %TEMP% (Inno unpacks there) and the folder of the file Inno named.
    static juce::String fullDisk (const juce::File& stagedCopy, const juce::String& lockedFile, juce::int64 stagedSize)
    {
        const juce::int64 needed = juce::jmax ((juce::int64) 256 * 1024 * 1024, stagedSize * 2);
        juce::Array<juce::File> places { stagedCopy.getParentDirectory(),
                                         juce::File::getSpecialLocation (juce::File::tempDirectory) };
        if (lockedFile.isNotEmpty())
            places.add (juce::File (lockedFile).getParentDirectory());
        for (auto& f : places)
        {
            auto dir = f;
            while (! dir.isDirectory() && dir.getParentDirectory() != dir)
                dir = dir.getParentDirectory();
            const auto avail = dir.getBytesFreeOnVolume();
            if (dir.isDirectory() && avail >= 0 && avail < needed)
                return dir.getFullPathName().substring (0, 2) + " "
                       + juce::String (avail / (1024.0 * 1024.0 * 1024.0), 1) + " GB free";
        }
        return {};
    }

    static juce::String installDiagnostics (const juce::File& stagedCopy, juce::int64 stagedSize)
    {
        const auto gbFree = [] (const juce::File& f)
        {
            return juce::String (f.getBytesFreeOnVolume() / (1024.0 * 1024.0 * 1024.0), 1) + " GB free";
        };
        juce::StringArray d;
        d.add ("InstallCache volume " + gbFree (stagedCopy.getParentDirectory()));
        d.add ("TEMP volume " + gbFree (juce::File::getSpecialLocation (juce::File::tempDirectory)));
        d.add ("staged copy " + juce::String (stagedSize) + " bytes"
               + (stagedCopy.existsAsFile() ? juce::String() : juce::String (", gone after setup returned")));

        juce::StringArray others;
        HANDLE processes = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
        if (processes != INVALID_HANDLE_VALUE)
        {
            PROCESSENTRY32W pe {};
            pe.dwSize = sizeof (pe);
            for (BOOL ok = Process32FirstW (processes, &pe); ok; ok = Process32NextW (processes, &pe))
            {
                const juce::String exe (pe.szExeFile);
                if (exe.endsWithIgnoreCase ("_Installer.exe") || exe.endsWithIgnoreCase ("_Installer.tmp")
                    || exe.equalsIgnoreCase ("msiexec.exe"))
                    others.addIfNotAlreadyThere (exe);
            }
            CloseHandle (processes);
        }
        d.add ("other installers running: " + (others.isEmpty() ? juce::String ("none") : others.joinIntoString (", ")));
        return d.joinIntoString ("; ");
    }

    // Support #13 / #165: a Windows error code with the few words that tell who said no.
    // For the report only; short words, no paths.
    static juce::String windowsErrorWords (int code)
    {
        juce::String what;
        switch (code)
        {
            case 0:    what = "no reason given"; break;
            case 2:
            case 3:    what = "the file was gone - usually an antivirus took it"; break;
            case 5:    what = "access denied - usually an antivirus or a security tool"; break;
            case 32:
            case 33:   what = "another program held the file - usually an antivirus scanning it"; break;
            case 193:  what = "not a valid program - the file was changed or cut"; break;
            case 225:  what = "Windows says it holds a virus - an antivirus blocked it"; break;
            case 226:  what = "an antivirus deleted it"; break;
            case 740:  what = "it asks for administrator rights"; break;
            case 1260: what = "blocked by a Windows policy (AppLocker or the company's rules)"; break;
            case 4551:
            case 4556: what = "blocked by Windows App Control / Smart App Control"; break;
            default:   what = "see the Windows error code"; break;
        }
        return "Windows error " + juce::String (code) + ", " + what;
    }

    // The files of this plugin a running program may hold: its VST3 bundle(s)
    // and its standalone exe.
    static void holderFiles (const Item& item, juce::Array<juce::File>& bundles, juce::File& exe)
    {
        bundles.clear();
        if (item.vst3Bundle.isNotEmpty())
            bundles.add (VersionChecker::getVst3InstallDir().getChildFile (item.vst3Bundle));
       #if JUCE_WINDOWS
        // 2.1.41: the installer also replaces the AAX that Pro Tools keeps loaded.
        if (item.vst3Bundle.isNotEmpty() && item.id != "RONEAnalyzer")
            bundles.add (VersionChecker::getAaxInstallDir().getChildFile (VersionChecker::aaxBundleFor (item.vst3Bundle)));
        // 2.1.46: the Analyzer's two AAX (Bridge + Channel), which Pro Tools keeps loaded too.
        if (item.id == "RONEAnalyzer")
            for (const auto& name : VersionChecker::analyzerBundleNames())
                bundles.add (VersionChecker::getAaxInstallDir().getChildFile (name + ".aaxplugin"));
       #endif
        // The Analyzer is an app, but its installer also replaces the VST3s a DAW
        // keeps loaded - the Bridge on the master bus and (1.3.32) the Channel on
        // any track - outside the RONE folder. 2.1.26: the Channel was unknown here,
        // so a DAW holding only a Channel made the update fail with no program named.
        if (item.id == "RONEAnalyzer")
            for (const auto& name : VersionChecker::analyzerBundleNames())
                bundles.add (VersionChecker::getVst3InstallDir().getParentDirectory().getChildFile (name + ".vst3"));
        exe = item.standaloneExe.isNotEmpty() ? VersionChecker::getStandaloneInstallDir().getChildFile (item.standaloneExe)
                                              : juce::File();
    }

    // Exit 5 with a program still holding the files = "close <that program>";
    // without one it was something else (audit R195). The programs' names, empty = none.
    static juce::String heldNowBy (const Item& item)
    {
        juce::Array<juce::File> bundles;
        juce::File exe;
        holderFiles (item, bundles, exe);
        return holderNames (PluginInUse::find (bundles, exe), item.name);
    }
   #endif

    // Ready items that a DAW holds become "waiting"; waiting ones are re-checked
    // every few seconds and come back once nothing holds them (Windows only).
    void checkInUse()
    {
       #if JUCE_WINDOWS
        juce::Array<Entry> snapshot;
        {
            const juce::ScopedLock sl (lock);
            snapshot = entries;
        }

        const auto now = juce::Time::getMillisecondCounter();

        for (auto& e : snapshot)
        {
            if (e.state == State::installing || threadShouldExit())
                continue;
            if (e.state == State::ready && e.inUseChecked)
                continue;
            if (e.state == State::waiting && now - e.lastCheckMs < 4000)
                continue;

            juce::Array<juce::File> bundles;
            juce::File exe;
            holderFiles (e.item, bundles, exe);

            // Cheap: only the processes that held the files. Once they all let
            // go, one full scan - another program may have loaded it meanwhile.
            auto holders = e.state == State::waiting ? PluginInUse::find (bundles, exe, &e.holderPids)
                                                     : PluginInUse::find (bundles, exe);
            if (e.state == State::waiting && holders.isEmpty())
                holders = PluginInUse::find (bundles, exe);

            // 2.1.6: an FL Studio helper left holding the files after FL itself
            // closed (a crash, a stuck shutdown) would keep this waiting for good.
            if (PluginInUse::endOrphanedFlHelpers (holders) > 0)
                holders = PluginInUse::find (bundles, exe);

            // Our own app, open on its own (no DAW holds it): the Center closes
            // it, installs and opens it again - nothing for the user to do.
            // Liran 1.11: "VST MANAGER is ours, no Close it to finish".
            if (closesForUpdate (e.item) && PluginInUse::endOwnApp (holders, exe) > 0)
            {
                holders = PluginInUse::find (bundles, exe);
                if (holders.isEmpty())
                {
                    const juce::ScopedLock sl (lock);
                    reopenAfter.addIfNotAlreadyThere (e.item.id);
                }
            }

            // Half a day: try anyway, the installer reports the lock.
            const bool giveUp = e.state == State::waiting && now - e.waitStartMs > 12u * 3600u * 1000u;

            juce::String announce;
            bool nowReady = false;
            {
                const juce::ScopedLock sl (lock);
                for (auto& live : entries)
                {
                    if (live.item.id != e.item.id || live.state == State::installing)
                        continue;

                    live.inUseChecked = true;
                    live.lastCheckMs = now;

                    if (holders.isEmpty() || giveUp)
                    {
                        nowReady = live.state == State::waiting;
                        live.forced = live.forced || (giveUp && ! holders.isEmpty());
                        live.state = State::ready;
                        live.holderPids.clear();
                        live.waitingFor.clear();
                    }
                    else
                    {
                        auto hosts = holders.hosts;
                        const auto waitingFor = hosts.joinIntoString (", ");   // empty = its own window
                        if (live.state != State::waiting || live.waitingFor != waitingFor)
                            announce = waitingFor.isEmpty() ? juce::String ("\x01") : waitingFor;
                        if (live.state != State::waiting)
                            live.waitStartMs = now;
                        live.state = State::waiting;
                        live.holderPids = holders.pids;
                        live.waitingFor = waitingFor;
                    }
                    break;
                }
            }

            if (announce.isNotEmpty())
                postStatus (e.item.id, PluginStatus::WaitingForHost, announce == "\x01" ? juce::String() : announce);
            else if (nowReady)
                postStatus (e.item.id, PluginStatus::ReadyToInstall);
        }
       #endif
    }

    void run() override
    {
        while (! threadShouldExit())
        {
            wake.wait (1000);
            if (threadShouldExit())
                break;

            checkInUse();

            if (downloadsPending && downloadsPending())
                continue;   // one batch, one prompt: wait for the rest of what the user asked for

            // 2.0.6: and a few quiet seconds after the last plugin joined. Clicked
            // one after another (already downloaded, or small), each became its
            // own batch and asked for the password again (Liran's Mac, 2026-10-07).
            if (juce::Time::getMillisecondCounter() - lastAddMs.load() < kGatherMs)
                continue;

           #if JUCE_WINDOWS
            // Audit R118: a ready plugin was checked once, maybe minutes ago, while
            // the rest of the batch downloaded. A DAW or the standalone opened since
            // would make its installer roll back (exit 5, "Failed"). One fresh look
            // now: what is held waits for its program again, and stays out of this
            // batch. One that already waited half a day goes in regardless.
            {
                const juce::ScopedLock sl (lock);
                const auto now = juce::Time::getMillisecondCounter();
                for (auto& e : entries)
                    if (e.state == State::ready && e.inUseChecked && ! e.forced && now - e.lastCheckMs > 3000)
                        e.inUseChecked = false;
            }
            checkInUse();
           #endif

            juce::Array<Item> batch;
            {
                const juce::ScopedLock sl (lock);
                for (auto& e : entries)
                {
                   #if JUCE_WINDOWS
                    if (! e.inUseChecked) continue;
                   #endif
                    if (e.state == State::ready)
                    {
                        e.state = State::installing;
                        batch.add (e.item);
                    }
                }
            }

            if (batch.isEmpty())
                continue;

            for (auto& i : batch)
                postStatus (i.id, PluginStatus::Installing);

            runBatch (batch);

            bool idle = false;
            {
                const juce::ScopedLock sl (lock);
                for (auto& i : batch)
                    for (int k = entries.size(); --k >= 0;)
                        if (entries.getReference (k).item.id == i.id)
                            entries.remove (k);
                idle = entries.isEmpty();
            }

            if (idle)
                post ([this] { if (onIdle) onIdle(); });
        }
    }

    // ---- one batch ----------------------------------------------------------
    // heldBy: for exit 5, the programs that hold the plugin's files - seen by the
    // elevated copy or right after the batch (Windows; audit R195, 2.1.26) - empty
    // when none. lockedFile / detail: what Inno's log said (installerLogDetail).
    static Result describe (const Item& item, int exitCode, const juce::String& heldBy = {},
                            const juce::String& lockedFile = {}, const juce::String& detail = {},
                            const juce::String& diskFull = {})
    {
        Result r;
        r.id = item.id;
        r.exitCode = exitCode;

       #if JUCE_WINDOWS
        // Inno Setup exit codes: 0 = installed; 5 = stopped while installing (a file
        // in use with /SUPPRESSMSGBOXES answers Abort) and everything rolled back;
        // 8 = the Preparing to Install step found Windows must restart first - and
        // installed NOTHING (before 2.1.4 it counted as installed, R195); 2 =
        // cancelled before installing; 1 = Setup failed to initialize (before any
        // log). Below zero: the Center's own codes.
        //
        // Every text that is nobody's bug starts with "Install cancelled" or carries
        // "a file was in use" / "installer code 2)" - MainComponent's
        // isEnvironmentalStatus keeps those out of the crash tracker.
        r.heldBy = heldBy;
        r.lockedFile = lockedFile;
        r.ok = exitCode == 0;
        if (r.ok)                 { r.code = "installed";
                                    r.message = item.name + " installed successfully!"; }
        else if (exitCode == 8)   { r.code = "restart_needed";
                                    r.message = item.name + ": Windows needs a restart before this can be installed. Restart, then update again."; }
        else if (exitCode == 5 && heldBy.isNotEmpty() && heldBy == item.name)
                                  { r.code = "in_use_own";
                                    r.message = "Install cancelled - a file was in use. " + item.name
                                                + " itself is still open. Close it, then update again."; }
        // #160: our own app still open where the Center cannot close it (PluginInUse::hiddenRunOf).
        else if (exitCode == 5 && heldBy.startsWith (item.name + " ("))
                                  { r.code = "in_use_own_hidden";
                                    r.message = "Install cancelled - a file was in use. " + item.name + " is still open ("
                                                + heldBy.fromFirstOccurrenceOf (" (", false, false).upToLastOccurrenceOf (")", false, false)
                                                + "), where the Center cannot close it. Quit it (its icon by the clock: Quit,"
                                                  " or sign in as that user and quit it there), then update again."; }
        else if (exitCode == 5 && heldBy.isNotEmpty())
                                  { r.code = "in_use_host";
                                    r.message = "Install cancelled - a file was in use. Close " + heldBy + " (it has "
                                                + item.name + " open), then update again."; }
        // Support #8: the disk itself is full ("C: 0.0 GB free", fullDisk) - not a bug of ours,
        // so the text starts "Install cancelled" (isEnvironmentalStatus) and says what to do.
        // -3 too: the installer could not even be copied, Windows said the disk is full (#99).
        else if ((exitCode == 5 || exitCode == 1 || exitCode == -3) && diskFull.isNotEmpty())
                                  { r.code = "disk_full";
                                    r.message = "Install cancelled - the disk is full (" + diskFull + "). Free up some space on "
                                                + diskFull.upToFirstOccurrenceOf (" ", false, false)
                                                + ", then update " + item.name + " again. Nothing was changed."; }
        // Inno could not delete or move a file nobody visible holds: the file is
        // named (2.1.26). "DeleteFile/MoveFileEx failed; code 5" is a loaded binary or
        // a denial by antivirus; a copy failure ("copy a file") keeps the older text.
        else if (exitCode == 5 && lockedFile.isNotEmpty()
                 && (detail.containsIgnoreCase ("DeleteFile") || detail.containsIgnoreCase ("MoveFileEx")))
                                  { r.code = "install_locked";
                                    r.message = item.name + ": Windows would not let the installer replace "
                                                + juce::File (lockedFile).getFileName()
                                                + ". Close the program that uses it (a DAW - also one running as administrator - "
                                                  "or a PDF reader), or pause the antivirus, then update again."; }
        else if (exitCode == 5)   { r.code = "install_aborted";
                                    r.message = item.name + ": the installer stopped before it finished and nothing was changed."
                                                " Often antivirus, its manual PDF open in a reader, or a full disk."; }
        else if (exitCode == 1)   { r.code = "installer_init_failed";
                                    r.message = item.name + ": the installer could not start (installer code 1) - usually antivirus"
                                                " blocked it or another installer is still running. Wait a minute and try again,"
                                                " or download it from roneaudio.com/account."; }
        else if (exitCode == -2)  { r.code = "hash";
                                    r.message = item.name + ": the installer changed after it was checked - nothing was installed. Try again."; }
        // Support #106 (2.1.59, 4.12.2026): Clipper, then Sidechain 6 min later on the same
        // computer - the job file was read from the download folder, only the installer beside it
        // was gone. Nothing of the Center deletes it between the download and this step; an
        // antivirus that quarantines a fresh installer does. "Try again" only repeats that.
        else if (exitCode == -3 && detail.contains ("installer was gone"))
                                  { r.code = "failed";
                                    r.message = item.name + ": the downloaded installer was removed before the install began"
                                                " (usually an antivirus) - nothing was installed. Let the antivirus allow"
                                                " RONE Plugins Center and try again, or download it from roneaudio.com/account."; }
        else if (exitCode == -3 && detail.startsWith ("not staged"))
                                  { r.code = "failed";
                                    r.message = item.name + ": the downloaded installer was not ready when the install began"
                                                " - nothing was installed. Try again."; }
        else if (exitCode == -3)  { r.code = "failed";
                                    r.message = item.name + ": the installer could not be copied into Program Files\\RONE Plugins\\InstallCache"
                                                " (antivirus?) - nothing was installed. Try again."; }
        else if (exitCode == -4)  { r.code = "failed";
                                    r.message = item.name + ": the installer stopped responding."; }
        else if (exitCode == -5)  { r.code = "failed";
                                    r.message = item.name + ": Windows could not start the installer (often antivirus). Try again,"
                                                " or download it from roneaudio.com/account."; }
        else if (exitCode == -6)  { r.code = "failed";
                                    r.message = item.name + " was not installed - the installer before it stopped responding."
                                                " Restart the computer and update again."; }
        else if (exitCode == -1)  { r.code = "failed";
                                    r.message = item.name + ": the installer did not finish."; }
        else                      { r.code = "failed";
                                    // The name, like every other branch (2.1.26): the report's 12-hour
                                    // throttle keys on the text, so without it a machine failing two
                                    // plugins filed one report. "(installer code N)" stays for the tracker.
                                    r.message = item.name + ": install failed (installer code " + juce::String (exitCode) + ")."; }
       #else
        juce::ignoreUnused (item, heldBy, lockedFile, detail);
       #endif
        return r;
    }

    static bool verifyOnDisk (const Item& item)
    {
        return (item.vst3Bundle.isEmpty()    || VersionChecker::isVst3Installed (item.vst3Bundle))
            && (item.auBundle.isEmpty()      || VersionChecker::isAUInstalled (item.auBundle))
            && (item.standaloneExe.isEmpty() || VersionChecker::isStandaloneInstalled (item.standaloneExe));
    }

    void finishItem (const Item& item, Result r)
    {
       #if JUCE_WINDOWS
        bool reopen = false;
        {
            const juce::ScopedLock sl (lock);
            reopen = reopenAfter.contains (item.id);
            reopenAfter.removeString (item.id);
        }
        // Closed for this update: open again, the new one or (it failed) the old.
        if (reopen)
        {
            juce::Array<juce::File> bundles;
            juce::File exe;
            holderFiles (item, bundles, exe);
            if (exe.existsAsFile())
                exe.startAsProcess();
        }
       #endif
        if (r.ok)
        {
            VersionChecker::setInstalledVersion (item.registryKey, item.version);
            // Audit R050: which installer this was. The same file offered again under
            // another label (a manifest version that differs from the exe's own) is
            // then not an update - it was offered and installed forever before.
            VersionChecker::setInstalledSha (item.registryKey, item.sha256);
        }
        postResult (r);
    }

   #if JUCE_MAC
    // ---- Center 2.1: installing without a password ---------------------------
    // Liran's Mac, 2026-10-07: too many approvals. A plugin that is not on the
    // Mac system-wide goes into the user's own folders, which every DAW scans
    // and which need no administrator. One that a .pkg once put in /Library
    // stays there - a second copy in ~/Library would list the plugin twice -
    // and still goes through the password batch.
    //
    // Anything unexpected before a bundle is swapped in (a pkgutil that cannot
    // unpack, a payload holding a file this does not know where to put, a user
    // folder that cannot be written) hands the plugin to the password batch,
    // which installs the .pkg as before.
    enum class Route { done, system };

    struct Move { juce::File from, to; };

    static int runTool (const juce::StringArray& args, int timeoutMs, juce::String* output = nullptr)
    {
        juce::ChildProcess p;
        if (! p.start (args, juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr))
            return -1;
        // Wait first (with its limit), then read: these tools say a line or two.
        if (! p.waitForProcessToFinish (timeoutMs))
        {
            p.kill();
            return -1;
        }
        if (output != nullptr)
            *output = p.readAllProcessOutput().trim();
        return (int) p.getExitCode();
    }

    // ---- 2.1.45: the AAX (Pro Tools) in a plugin's .pkg -------------------------
    // Pro Tools on a Mac scans only /Library/Application Support/Avid/Audio/Plug-Ins,
    // never a user folder. Liran, 21.11.2026: the AAX goes in ONLY for someone who
    // has Pro Tools, and nobody else may meet a password because of it. So:
    //   no Pro Tools                       -> the AAX is left out, the rest goes in as before
    //   Pro Tools, its folder writable     -> the AAX goes in with the rest, no password
    //   Pro Tools, folder needs admin      -> the rest goes in now; the AAX alone waits
    //                                         for the one password of this batch
    static juce::String macAaxPayloadDir() { return "Library/Application Support/Avid/Audio/Plug-Ins"; }

    static bool proToolsOnMac()
    {
        return DawDetector::detail::newestApp (DawDetector::detail::macAppFolders(), "Pro Tools") != juce::File();
    }

    // AAX bundles staged for the password batch: { staged copy, final place }.
    juce::Array<Move> aaxForAdmin;

    // Where each bundle of an unpacked .pkg goes in the user's folders. False
    // when the payload holds anything else. An AAX is known (it never sends the
    // plugin to the password batch) and goes to `aax`, not into `moves`.
    static bool planUserMoves (const juce::File& payload, juce::Array<Move>& moves, juce::Array<juce::File>& aax)
    {
        for (const auto& f : payload.getChildFile (macAaxPayloadDir()).findChildFiles (juce::File::findDirectories, false, "*.aaxplugin"))
            aax.add (f);

        struct Place { const char* in; const char* pattern; juce::File userDir; };
        const Place places[] {
            { "Library/Audio/Plug-Ins/VST3",       "*.vst3",      VersionChecker::getUserVst3Dir() },
            { "Library/Audio/Plug-Ins/Components", "*.component", VersionChecker::getUserAUDir() },
            { "Applications",                      "*.app",       VersionChecker::getUserAppsDir() },
            { "Users/Shared/RONE Plugins/Manuals", "*.pdf",       VersionChecker::getUserManualsDir() },
        };
        for (const auto& pl : places)
            for (const auto& f : payload.getChildFile (pl.in).findChildFiles (juce::File::findFilesAndDirectories, false, pl.pattern))
                moves.add ({ f, pl.userDir.getChildFile (f.getFileName()) });

        for (const auto& e : juce::RangedDirectoryIterator (payload, true, "*", juce::File::findFiles,
                                                             juce::File::FollowSymlinks::no))
        {
            bool known = false;
            for (const auto& m : moves)
                if (e.getFile() == m.from || e.getFile().isAChildOf (m.from)) { known = true; break; }
            for (const auto& a : aax)
                if (! known && e.getFile().isAChildOf (a)) { known = true; break; }
            if (! known)
                return false;
        }
        return ! moves.isEmpty();
    }

    // The names a bundle had before the "RONE <Name>" rename (build #155); names
    // that differ only in case are the same file on a Mac and are left out.
    static juce::StringArray legacyFileNames (const juce::File& bundle)
    {
        juce::StringArray names;
        const auto legacy = OldVersionCleaner::legacyNames();
        for (int k = 0; k < legacy.size(); ++k)
            if (legacy.getAllValues()[k] == bundle.getFileNameWithoutExtension()
                && ! legacy.getAllKeys()[k].equalsIgnoreCase (legacy.getAllValues()[k]))
                names.add (legacy.getAllKeys()[k] + bundle.getFileExtension());
        return names;
    }

    // A copy a .pkg put system-wide, under today's name or the old one: only the
    // .pkg (with the password) replaces it - its preinstall also clears the old name.
    static bool hasSystemCopy (const juce::Array<Move>& moves)
    {
        for (const auto& m : moves)
        {
            const auto ext = m.to.getFileExtension();
            juce::Array<juce::File> dirs;
            if (ext == ".vst3")           dirs.add (VersionChecker::getVst3InstallDir());
            else if (ext == ".component") dirs.add (VersionChecker::getAUInstallDir());
            else if (ext == ".app")       { dirs.add (juce::File ("/Applications")); dirs.add (juce::File ("/Applications/RONE Plugins")); }
            else continue;   // a manual: the newer one in the user's folder is the one the Center opens

            auto names = legacyFileNames (m.to);
            names.add (m.to.getFileName());
            for (const auto& d : dirs)
                for (const auto& n : names)
                    if (d.getChildFile (n).exists())
                        return true;
        }
        return false;
    }

    static bool hasUserCopy (const Item& i)
    {
        const auto app = i.standaloneExe.replace (".exe", "") + ".app";
        return (i.vst3Bundle.isNotEmpty()    && VersionChecker::getUserVst3Dir().getChildFile (i.vst3Bundle).exists())
            || (i.auBundle.isNotEmpty()      && VersionChecker::getUserAUDir().getChildFile (i.auBundle).exists())
            || (i.standaloneExe.isNotEmpty() && VersionChecker::getUserAppsDir().getChildFile (app).exists());
    }

    // Every format of this plugin sits in the system folders (the .pkg just put it there).
    static bool systemCopiesInPlace (const Item& i)
    {
        const auto app = i.standaloneExe.replace (".exe", "") + ".app";
        return (i.vst3Bundle.isEmpty() || VersionChecker::getVst3InstallDir().getChildFile (i.vst3Bundle).exists())
            && (i.auBundle.isEmpty()   || VersionChecker::getAUInstallDir().getChildFile (i.auBundle).exists())
            && (i.standaloneExe.isEmpty() || juce::File ("/Applications").getChildFile (app).exists()
                                          || juce::File ("/Applications/RONE Plugins").getChildFile (app).exists());
    }

    // Audit R196: the user-folder copies of a plugin the .pkg has just installed
    // system-wide. They are the user's own files, so no password; called only
    // after every system copy was found on disk, never before.
    static void removeUserCopies (const Item& i)
    {
        const auto app = i.standaloneExe.replace (".exe", "") + ".app";
        if (i.vst3Bundle.isNotEmpty())    VersionChecker::getUserVst3Dir().getChildFile (i.vst3Bundle).deleteRecursively();
        if (i.auBundle.isNotEmpty())      VersionChecker::getUserAUDir().getChildFile (i.auBundle).deleteRecursively();
        if (i.standaloneExe.isNotEmpty()) VersionChecker::getUserAppsDir().getChildFile (app).deleteRecursively();
    }

    // Every bundle is copied beside its place first (hidden), then swapped in by
    // renaming; a rename that fails puts back what was there. Empty = installed.
    // A copy that cannot even be written beside its place names that folder in
    // `unwritable`: then nothing in the user's folders was replaced.
    static juce::String installUserDomain (const juce::Array<Move>& moves, const juce::String& tag, juce::File& unwritable)
    {
        struct Swap { juce::File to, staged, old; bool movedOld = false, placed = false; };
        juce::Array<Swap> swaps;
        juce::String error;

        for (const auto& m : moves)
        {
            Swap s;
            s.to     = m.to;
            s.staged = m.to.getSiblingFile ("." + m.to.getFileName() + ".rone-new-" + tag);
            s.old    = m.to.getSiblingFile ("." + m.to.getFileName() + ".rone-old-" + tag);
            swaps.add (s);

            juce::String out;
            if (! m.to.getParentDirectory().createDirectory()
                || runTool (juce::StringArray { "/usr/bin/ditto", m.from.getFullPathName(), s.staged.getFullPathName() }, 300000, &out) != 0)
            {
                unwritable = m.to.getParentDirectory();
                error = "could not write to " + unwritable.getFullPathName()
                      + (out.isNotEmpty() ? " (" + out + ")" : juce::String());
                break;
            }
        }

        auto rename = [&error] (const juce::File& from, const juce::File& to, const juce::File& bundle)
        {
            if (std::rename (from.getFullPathName().toRawUTF8(), to.getFullPathName().toRawUTF8()) == 0)
                return true;
            const int e = errno;
            if (error.isEmpty())
                error = "macOS did not let the Center replace " + bundle.getFileName()
                      + " (" + juce::String (juce::CharPointer_UTF8 (std::strerror (e))) + ")"
                      // EPERM is macOS protecting an app (App Management, macOS 13+), not the folder.
                      // An app can also simply be moved to the Trash in Finder - Finder is always
                      // allowed - and the update then places a fresh one (audit R229, stage 1).
                      + (e == EPERM ? juce::String (" - allow RONE Plugins Center in System Settings > Privacy & Security"
                                                    " > App Management")
                                        + (bundle.hasFileExtension ("app") ? ", or move " + bundle.getFileName()
                                                                               + " to the Trash in Finder"
                                                                           : juce::String())
                                        + ", then update again"
                                    : juce::String());
            return false;
        };

        if (error.isEmpty())
            for (auto& s : swaps)
            {
                if (s.to.exists())
                {
                    if (! rename (s.to, s.old, s.to)) break;
                    s.movedOld = true;
                }
                if (! rename (s.staged, s.to, s.to)) break;
                s.placed = true;
            }

        if (error.isNotEmpty())
        {
            // Back as it was, last swap first. A copy that cannot go back stays
            // beside its place (hidden) rather than being deleted.
            for (int k = swaps.size(); --k >= 0;)
            {
                auto& s = swaps.getReference (k);
                if (s.placed)
                    std::rename (s.to.getFullPathName().toRawUTF8(), s.staged.getFullPathName().toRawUTF8());
                if (s.movedOld)
                    std::rename (s.old.getFullPathName().toRawUTF8(), s.to.getFullPathName().toRawUTF8());
            }
            for (auto& s : swaps)
                s.staged.deleteRecursively();
            return error;
        }

        bool anyAU = false;
        juce::StringArray placed (juce::StringArray { "/usr/bin/xattr", "-dr", "com.apple.quarantine" });
        for (auto& s : swaps)
        {
            s.old.deleteRecursively();
            placed.add (s.to.getFullPathName());
            anyAU = anyAU || s.to.hasFileExtension ("component");
            for (const auto& n : legacyFileNames (s.to))       // a pre-rename copy in the same folder
                s.to.getSiblingFile (n).deleteRecursively();
        }
        runTool (placed, 30000);     // nothing the Center downloads is quarantined - only in case
        if (anyAU)
            runTool (juce::StringArray { "/usr/bin/killall", "-9", "AudioComponentRegistrar" }, 10000);   // hosts see the new AU now
        return {};
    }

    // How the user takes back a folder of theirs that someone else's installer
    // made root's. Empty when the failure was not about permissions (a full disk).
    static juce::String unwritableFolderFix (juce::File dir, const juce::String& error)
    {
        while (! dir.isDirectory() && dir.getParentDirectory() != dir)   // the folder that stopped createDirectory
            dir = dir.getParentDirectory();
        if (dir.hasWriteAccess() && ! error.containsIgnoreCase ("permission denied"))
            return {};
        const auto path = dir.getFullPathName();
        return "To fix it: in Finder, Get Info on the folder " + path + " > Sharing & Permissions > give your user"
               " Read & Write - or in Terminal run: sudo chown -R \"$USER\" \"" + path + "\" - then install again.";
    }

    // Done (installed or failed, reported) or handed to the password batch.
    Route installWithoutPassword (const Item& i, const juce::File& work, const juce::String& tag)
    {
        auto fail = [this, &i] (const juce::String& why, const juce::String& fix = {})
        {
            Result r;
            r.id = i.id;
            r.code = "failed";
            r.message = "Install failed - " + why + ". Nothing was changed." + (fix.isNotEmpty() ? " " + fix : juce::String());
            finishItem (i, r);
            return Route::done;
        };

        {
            juce::FileInputStream in (i.installer);
            if (! in.openedOk() || ! juce::SHA256 (in).toHexString().equalsIgnoreCase (i.sha256))
            {
                Result r;
                r.id = i.id;
                r.exitCode = -2;
                r.code = "hash";
                r.message = i.name + ": the installer changed after it was checked - nothing was installed. Try again.";
                finishItem (i, r);
                return Route::done;
            }
        }

        // pkgutil wants a folder that does not exist yet.
        const auto unpacked = work.getChildFile (i.id);
        work.createDirectory();
        unpacked.deleteRecursively();
        juce::String out;
        const bool expanded = runTool (juce::StringArray { "/usr/sbin/pkgutil", "--expand-full", i.installer.getFullPathName(),
                                         unpacked.getFullPathName() }, 300000, &out) == 0;

        auto payload = unpacked.getChildFile ("Payload");
        if (expanded && ! payload.isDirectory())
            for (const auto& sub : unpacked.findChildFiles (juce::File::findDirectories, false, "*.pkg"))
                if (sub.getChildFile ("Payload").isDirectory())
                    payload = sub.getChildFile ("Payload");

        juce::Array<Move> moves;
        juce::Array<juce::File> aax;
        const bool planned = expanded && payload.isDirectory() && planUserMoves (payload, moves, aax);
        // The plugin .pkgs carry the AAX in their scripts (Scripts/aax), not the payload, so a
        // Center before 2.1.45 - which fails on a payload file it does not know - is not affected.
        if (planned)
            for (const auto& f : payload.getSiblingFile ("Scripts").getChildFile ("aax")
                                        .findChildFiles (juce::File::findDirectories, false, "*.aaxplugin"))
                aax.add (f);

        // 2.1.45: the AAX only for a Mac with Pro Tools (see proToolsOnMac).
        juce::Array<Move> aaxAdmin;
        if (planned && ! aax.isEmpty() && proToolsOnMac())
        {
            const auto aaxDir = VersionChecker::getAaxInstallDir();
            const bool writable = aaxDir.isDirectory() ? aaxDir.hasWriteAccess()
                                                       : aaxDir.getParentDirectory().isDirectory() && aaxDir.getParentDirectory().hasWriteAccess();
            for (const auto& a : aax)
            {
                const auto to = aaxDir.getChildFile (a.getFileName());
                if (writable)
                    moves.add ({ a, to });
                else
                {
                    // Kept out of `work`, which is deleted after this plugin: the password batch copies it later.
                    const auto staged = work.getSiblingFile ("aax-" + tag).getChildFile (a.getFileName());
                    staged.getParentDirectory().createDirectory();
                    staged.deleteRecursively();
                    if (runTool (juce::StringArray { "/usr/bin/ditto", a.getFullPathName(), staged.getFullPathName() }, 300000) == 0)
                        aaxAdmin.add ({ staged, to });
                }
            }
        }

        if (planned && hasSystemCopy (moves))
            return Route::system;

        if (! planned)
        {
            // The .pkg would put it in /Library - next to the copy already in the
            // user's folders, and the DAW would list it twice.
            if (hasUserCopy (i))
                return fail (! expanded ? "the installer could not be unpacked" + (out.isNotEmpty() ? " (" + out + ")" : juce::String())
                                        : juce::String ("the installer holds files outside the plugin folders"));
            return Route::system;
        }

        juce::File unwritable;
        const auto error = installUserDomain (moves, tag, unwritable);
        unpacked.deleteRecursively();
        if (error.isNotEmpty() && unwritable != juce::File())
        {
            // A user folder the Center may not write to - typically one another
            // vendor's installer made as root (crash reports #114-#122, Center
            // 2.1.0: ~/Library/Audio/Plug-Ins/VST3, "Permission denied" every try).
            // Nothing was placed, so the .pkg installs it system-wide with the
            // password, as before 2.1 - unless a copy already sits in the user's
            // folders, which the DAW would then list twice.
            if (! hasUserCopy (i))
                return Route::system;
            return fail (error, unwritableFolderFix (unwritable, error));
        }
        if (error.isNotEmpty())
            return fail (error);

        aaxForAdmin.addArray (aaxAdmin);   // 2.1.45: the AAX alone, with this batch's one password

        Result r;
        r.id = i.id;
        r.ok = verifyOnDisk (i);
        r.code = r.ok ? "installed" : "failed";
        r.message = r.ok ? i.name + " installed successfully!"
                         : juce::String ("Install verification failed - components not found.");
        finishItem (i, r);
        return Route::done;
    }
   #endif

   #if JUCE_MAC
    // osascript cannot run on this Mac (MacAdmin::scriptingUnavailable): the .pkg in the
    // Mac's own Installer app, which has a password window of its own (MacInstallerApp.h).
    Result installInInstallerApp (const Item& i)
    {
        Result r;
        r.id = i.id;
        r.code = "failed";
        {
            juce::FileInputStream in (i.installer);
            if (! in.openedOk() || ! juce::SHA256 (in).toHexString().equalsIgnoreCase (i.sha256))
            {
                r.exitCode = -2;
                r.code = "hash";
                r.message = i.name + ": the installer changed after it was checked - nothing was installed. Try again.";
                return r;
            }
        }

        const auto bundle = i.vst3Bundle.isNotEmpty() ? VersionChecker::getVst3InstallDir().getChildFile (i.vst3Bundle)
                          : i.auBundle.isNotEmpty()   ? VersionChecker::getAUInstallDir().getChildFile (i.auBundle)
                          : juce::File ("/Applications").getChildFile (i.standaloneExe.replace (".exe", "") + ".app");

        MacInstallerApp::Mac mac;
        mac.open = [&i] { return runTool (juce::StringArray { "/usr/bin/open", i.installer.getFullPathName() }, 30000) == 0; };
        mac.receiptTime = [&bundle]
        {
            juce::String out;
            runTool (juce::StringArray { "/usr/sbin/pkgutil", "--file-info", bundle.getFullPathName() }, 15000, &out);
            return MacInstallerApp::newestInstallTime (out);
        };
        mac.installerRunning = [] { return runTool (juce::StringArray { "/usr/bin/pgrep", "-x", "Installer" }, 5000) == 0; };
        mac.stop    = [this] { return threadShouldExit(); };
        mac.sleepMs = [this] (int ms) { wait (ms); };

        post ([this, name = i.name]
        {
            if (onNotice)
                onNotice ("The Mac's own installer is opening for " + name
                          + ". Click Continue, then Install, and type your Mac password there.");
        });

        const auto outcome = MacInstallerApp::installAndWait (mac);
        if (outcome == MacInstallerApp::Outcome::installed)
        {
            r.ok = verifyOnDisk (i);
            r.code = r.ok ? "installed" : "failed";
            r.message = r.ok ? i.name + " installed successfully!"
                             : juce::String ("Install verification failed - components not found.");
            if (r.ok && hasUserCopy (i) && systemCopiesInPlace (i))   // as after the password batch (R196)
                removeUserCopies (i);
        }
        else if (outcome == MacInstallerApp::Outcome::couldNotOpen)
            r.message = MacAdmin::scriptingUnavailableText() + " - nothing was installed. " + MacAdmin::scriptingUnavailableHelp();
        else
        {
            r.declined = true;
            r.code = "declined";
            r.message = "Install cancelled - the Mac's installer was closed before " + i.name + " was installed.";
        }
        return r;
    }
   #endif

    void runBatch (const juce::Array<Item>& batch)
    {
        const auto dir = NetworkManager::getDownloadDir();
        dir.createDirectory();
        const auto tag = juce::Uuid().toString().substring (0, 12);

       #if JUCE_WINDOWS
        const auto jobFile = dir.getChildFile ("batch-" + tag + ".json");
        const auto resultFile = dir.getChildFile ("batch-" + tag + ".result.json");
        resultFile.deleteFile();

        juce::Array<juce::var> items;
        for (auto& i : batch)
        {
            auto* o = new juce::DynamicObject();
            o->setProperty ("id", i.id);
            o->setProperty ("path", i.installer.getFullPathName());
            o->setProperty ("sha256", i.sha256);

            // 2.1.26: the files a program may hold, for the elevated copy's own
            // holder scan (it sees DAWs run as administrator; this Center cannot).
            // Covered by the job hash like the rest.
            juce::Array<juce::File> bundles;
            juce::File exe;
            holderFiles (i, bundles, exe);
            juce::Array<juce::var> bundleVars;
            for (const auto& b : bundles)
                bundleVars.add (b.getFullPathName());
            o->setProperty ("name", i.name);
            o->setProperty ("bundles", bundleVars);
            o->setProperty ("exe", exe == juce::File() ? juce::String() : exe.getFullPathName());
            items.add (juce::var (o));
        }
        auto* job = new juce::DynamicObject();
        job->setProperty ("items", items);
        job->setProperty ("results", resultFile.getFullPathName());

        // Audit R024 stage 1: written as exact bytes (replaceWithText would turn
        // "\n" into "\r\n"), and the hash of those bytes travels on the command
        // line, which the user cannot change once the elevated copy runs.
        const auto jobText = juce::JSON::toString (juce::var (job));
        const juce::MemoryBlock jobBytes (jobText.toRawUTF8(), jobText.getNumBytesAsUTF8());
        jobFile.replaceWithData (jobBytes.getData(), jobBytes.getSize());
        const auto jobHash = juce::SHA256 (jobBytes.getData(), jobBytes.getSize()).toHexString();

        const auto self = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName();
        const auto params = juce::String (kFlag) + " \"" + jobFile.getFullPathName() + "\" " + jobHash;

        SHELLEXECUTEINFOW info {};
        info.cbSize = sizeof (info);
        info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
        info.lpVerb = L"runas";
        info.lpFile = self.toWideCharPointer();
        info.lpParameters = params.toWideCharPointer();
        info.nShow = SW_HIDE;

        if (! ShellExecuteExW (&info) || info.hProcess == nullptr)
        {
            const bool declined = GetLastError() == ERROR_CANCELLED;
            for (auto& i : batch)
            {
                Result r;
                r.id = i.id;
                r.declined = declined;
                r.code = declined ? "declined" : "failed";
                r.message = declined ? juce::String ("Windows did not give permission - nothing was installed.")
                                     : juce::String ("Could not start the installer.");
                postResult (r);
            }
            jobFile.deleteFile();
            return;
        }

        juce::StringArray reported;
        auto collect = [&]
        {
            const auto parsed = juce::JSON::parse (resultFile.loadFileAsString());
            if (auto* arr = parsed.getProperty ("results", {}).getArray())
                for (auto& r : *arr)
                {
                    const auto id = r.getProperty ("id", "").toString();
                    if (id.isEmpty() || reported.contains (id))
                        continue;
                    for (auto& i : batch)
                        if (i.id == id)
                        {
                            reported.add (id);
                            const int exitCode = (int) r.getProperty ("exitCode", -1);
                            const auto detail     = r.getProperty ("detail", "").toString().trim();
                            const auto lockedFile = r.getProperty ("lockedFile", "").toString().trim();
                            // Who holds the files: what the elevated copy saw, else one look from here.
                            auto heldBy = r.getProperty ("heldBy", "").toString().trim();
                            if (exitCode == 5 && heldBy.isEmpty())
                                heldBy = heldNowBy (i);
                            const auto diskFull = r.getProperty ("diskFull", "").toString().trim();
                            auto res = describe (i, exitCode, heldBy, lockedFile, detail, diskFull);
                            if (! res.ok)
                                res.reason = detail;
                            res.diag = r.getProperty ("diag", "").toString().trim();

                            const auto jobHashState = r.getProperty ("jobHash", "ok").toString();
                            const auto cacheNote    = r.getProperty ("cacheNote", "").toString();
                            if (jobHashState != "ok")
                                res.integrityNote = "install job hash " + jobHashState;
                            if (cacheNote.isNotEmpty())
                                res.integrityNote << (res.integrityNote.isNotEmpty() ? "; " : "") << cacheNote;

                            finishItem (i, res);
                        }
                }
        };

        // The elevated copy runs the installers one after another; each result
        // shows on its card as soon as it is written.
        for (;;)
        {
            const auto w = WaitForSingleObject (info.hProcess, 400);
            collect();
            if (w != WAIT_TIMEOUT || threadShouldExit())
                break;
        }
        CloseHandle (info.hProcess);

        if (threadShouldExit())
            return;   // the Center is quitting; the elevated copy finishes on its own

        collect();
        for (auto& i : batch)
            if (! reported.contains (i.id))
                finishItem (i, describe (i, -1));

        jobFile.deleteFile();
        resultFile.deleteFile();

       #elif JUCE_MAC
        // Center 2.1: what can go in without a password goes in first; the rest
        // waits for the one password below.
        juce::Array<Item> adminBatch;
        aaxForAdmin.clearQuick();
        const auto aaxStage = dir.getChildFile ("aax-" + tag);
        {
            const auto work = dir.getChildFile ("unpack-" + tag);
            for (auto& i : batch)
                if (installWithoutPassword (i, work, tag) == Route::system)
                    adminBatch.add (i);
            work.deleteRecursively();
        }
        if (adminBatch.isEmpty() && aaxForAdmin.isEmpty())
        {
            aaxStage.deleteRecursively();
            return;
        }

        // Record what was already on disk, to tell a fresh install from leftovers.
        const auto resultFile = dir.getChildFile ("batch-" + tag + ".result.txt");
        const auto script = dir.getChildFile ("batch-" + tag + ".sh");
        resultFile.replaceWithText ({});

        auto q = [] (const juce::String& s) { return "'" + s + "'"; };   // paths here never hold a quote (checked below)

        juce::String sh;
        sh << "#!/bin/sh\n"
           << "R=" << q (resultFile.getFullPathName()) << "\n"
           << "W=$(/usr/bin/mktemp -d /tmp/rone-install.XXXXXX) || exit 1\n";
        for (auto& i : adminBatch)
        {
            const auto pkg = i.installer.getFullPathName();
            if (pkg.containsAnyOf ("'\"\\$`") || ! i.id.containsOnly ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")
                || ! i.sha256.containsOnly ("0123456789abcdefABCDEF"))
                continue;
            sh << "/bin/cp " << q (pkg) << " \"$W/" << i.id << ".pkg\" && "
               << "A=$(/usr/bin/shasum -a 256 \"$W/" << i.id << ".pkg\" | /usr/bin/awk '{print $1}')\n"
               << "if [ \"$A\" = \"" << i.sha256.toLowerCase() << "\" ]; then "
               // Audit R281: installer's last words go on the result line, after the code
               // ("<id> <code> <reason>"): before 2.1.4 a failed .pkg said only its number.
               // Both streams: it says why on either, depending on the macOS version.
               << "/usr/sbin/installer -pkg \"$W/" << i.id << ".pkg\" -target / >\"$W/" << i.id << ".err\" 2>&1; "
               // Support #200 (Hook 1.1.1, macOS 15.1.1): "The install failed" is all installer itself says.
               // Why is in /var/log/install.log (this script runs as root, so it can read it). Its last
               // lines that name an error - without the time, the computer's name and the user's folder -
               // and the space left follow " ;; ": for the report's details, not for the page.
               << "C=$?; M=$(/usr/bin/tail -n 2 \"$W/" << i.id << ".err\" | /usr/bin/tr '\\n\\r' '  '); "
               << "if [ $C -ne 0 ]; then "
               << "M=\"$M ;; $(/bin/df -k / | /usr/bin/awk 'NR==2{print int($4/1048576)}') GB free; install.log: $("
               << "/usr/bin/tail -n 300 /var/log/install.log 2>/dev/null | /usr/bin/grep -E 'installer|installd|package_script' | /usr/bin/grep -iE 'error|fail|denied|no space'"
               << " | /usr/bin/tail -n 3 | /usr/bin/sed -E 's/^[^ ]+ [^ ]+ [^ ]+ //; s|/Users/[^/ ]+|~|g' | /usr/bin/cut -c1-220 | /usr/bin/tr '\\n\\r' '  ')\"; fi; "
               << "echo \"" << i.id << " $C $M\" >> \"$R\"; "
               << "else echo \"" << i.id << " -2\" >> \"$R\"; fi\n";
        }
        // 2.1.45: the AAX of plugins that went into the user's folders, for Pro Tools
        // (its folder is the system's). A failure here never fails the plugin itself.
        for (const auto& m : aaxForAdmin)
        {
            const auto from = m.from.getFullPathName(), to = m.to.getFullPathName();
            if (from.containsAnyOf ("'\"\\$`") || to.containsAnyOf ("'\"\\$`"))
                continue;
            sh << "/bin/mkdir -p " << q (m.to.getParentDirectory().getFullPathName())
               << " && /bin/rm -rf " << q (to) << " && /usr/bin/ditto " << q (from) << " " << q (to)
               << "; echo \"aax $? " << m.to.getFileName().replace ("\"", "") << "\" >> \"$R\"\n";
        }
        sh << "/bin/rm -rf \"$W\"\n";
        // "\n", not JUCE's default "\r\n": the Mac's sh read "fi\r" as a word, the
        // if never closed, and every install died on "line 7: syntax error:
        // unexpected end of file" (Zanon, a user in Korea; 2.0.2 - 2.0.4).
        script.replaceWithText (sh, false, false, "\n");

        bool declined = false, wrongPassword = false, noScripting = false;
        juce::String failure;
        if (script.getFullPathName().containsAnyOf ("'\"\\$`"))
            failure = "the download folder's path holds a quote or a $";
        else
        {
            // std::system, not ChildProcess: a ChildProcess cannot show the macOS
            // administrator password dialog from a background thread.
            //
            // The script sits in ~/Library/Caches/RONE Plugins Center - a path with
            // spaces. 2.0.0 passed it unquoted, sh ran ".../Caches/RONE" and every
            // Mac install failed as "password not given" (Marvin, 2026-10-06). It is
            // quoted inside the AppleScript string now, as 1.6 quoted the .pkg, and
            // osascript's own error is kept: -128 alone means the user cancelled.
            const auto errFile = dir.getChildFile ("batch-" + tag + ".err.txt");
            const auto ran = MacAdmin::run ("-e 'do shell script \"/bin/sh \\\"" + script.getFullPathName()
                                            + "\\\"\" with administrator privileges'", errFile);
            const int code = ran.code;
            const auto err = ran.err;

            if (code != 0 && resultFile.loadFileAsString().trim().isEmpty())
            {
                declined = err.contains ("-128") || err.containsIgnoreCase ("cancel");
                // -60005 = macOS refused the password that was typed (or the account has none,
                // or is not an administrator). Nobody's bug: the customer is told what the Mac
                // wants instead of osascript's raw text, and it stays out of the crash tracker
                // (support #169).
                wrongPassword = ! declined && err.contains ("-60005");
                noScripting = ! declined && ! wrongPassword && MacAdmin::scriptingUnavailable (err);   // #206
                if (! declined && ! wrongPassword && ! noScripting)
                    failure = err.isNotEmpty() ? err.fromLastOccurrenceOf ("execution error:", false, false).trim()
                                               : MacAdmin::noAnswerText (ran, "the installer");   // #282
            }
        }

        juce::StringArray reported;
        const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName();
        for (auto& line : juce::StringArray::fromLines (resultFile.loadFileAsString()))
        {
            const auto id   = line.upToFirstOccurrenceOf (" ", false, false).trim();
            const auto rest = line.fromFirstOccurrenceOf (" ", false, false).trim();
            const int code  = rest.getIntValue();
            for (auto& i : adminBatch)
                if (i.id == id && ! reported.contains (id))
                {
                    reported.add (id);
                    Result r;
                    r.id = id;
                    r.exitCode = code;
                    r.ok = code == 0 && verifyOnDisk (i);
                    r.code = r.ok ? "installed" : code == -2 ? "hash" : "failed";
                    r.message = r.ok ? i.name + " installed successfully!"
                              : code == -2 ? i.name + ": the installer changed after it was checked - nothing was installed. Try again."
                              : code == 0 ? juce::String ("Install verification failed - components not found.")
                                          : i.name + ": install failed (installer code " + juce::String (code) + ").";
                    if (! r.ok && code != -2)
                    {
                        const auto said = rest.fromFirstOccurrenceOf (" ", false, false).trim().replace (home, "~");
                        r.reason = said.upToFirstOccurrenceOf (" ;; ", false, false).trim();
                        r.diag   = said.fromFirstOccurrenceOf (" ;; ", false, false).trim();   // #200

                        // Support #200 (2.1.64, macOS 15.5 / 26.6): "0 GB free" on the startup disk, and
                        // installer's own "not enough space" (PKInstallErrorDomain 107) or an extract that
                        // failed for want of room (110). Nobody's bug: the customer reads that the disk is
                        // full, and "Install cancelled" keeps it out of the crash tracker, as on Windows (#8).
                        if (r.diag.startsWith ("0 GB free") || r.diag.contains ("PKInstallErrorDomain Code=107")
                            || r.diag.containsIgnoreCase ("not enough space"))
                        {
                            r.code = "disk_full";
                            r.message = "Install cancelled - the Mac's disk is full ("
                                        + r.diag.upToFirstOccurrenceOf (";", false, false).trim()
                                        + "). Free up some space, then update " + i.name + " again. Nothing was changed.";
                        }
                    }

                    // Audit R196: the .pkg put the new version in /Library; a copy an
                    // earlier Center placed in the user's folders is the old one now.
                    if (r.ok && hasUserCopy (i) && systemCopiesInPlace (i))
                        removeUserCopies (i);

                    finishItem (i, r);
                }
        }

        for (auto& i : adminBatch)
            if (! reported.contains (i.id))
            {
                // #206, #283, #325: a restart does not always bring AppleScript back, so the Mac's
                // own Installer app does it, one .pkg after another.
                if (noScripting && ! threadShouldExit())
                {
                    finishItem (i, installInInstallerApp (i));
                    continue;
                }
                Result r;
                r.id = i.id;
                r.declined = declined;
                r.code = declined ? "declined" : "failed";
                r.message = declined ? juce::String ("The administrator password was not given - nothing was installed.")
                          : wrongPassword ? juce::String ("The Mac did not accept the administrator password - nothing was installed. "
                                                          "Type the password you log in to this Mac with (an administrator account), then try again.")
                          : noScripting ? MacAdmin::scriptingUnavailableText() + " - nothing was installed. " + MacAdmin::scriptingUnavailableHelp()
                          : failure.isNotEmpty() ? "Install failed - " + failure + ". Nothing was installed."
                                                 : juce::String ("Install cancelled or failed. Enter your password when prompted.");
                postResult (r);
            }

        script.deleteFile();
        resultFile.deleteFile();
        aaxStage.deleteRecursively();
       #else
        for (auto& i : batch)
        {
            Result r;
            r.id = i.id;
            r.code = "failed";
            r.message = "Installing is not supported on this system.";
            postResult (r);
        }
       #endif
    }

    static constexpr juce::uint32 kGatherMs = 4000;
    std::atomic<juce::uint32> lastAddMs { 0 };

    mutable juce::CriticalSection lock;
    juce::Array<Entry> entries;
    juce::WaitableEvent wake;
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>> (true);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InstallBatcher)
};
