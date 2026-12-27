#pragma once

#include <JuceHeader.h>
#include "VersionChecker.h"
#include "PluginInUse.h"
#include "MacAdmin.h"

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <shellapi.h>
 #pragma comment (lib, "shell32.lib")
#endif

// ============================================================================
// PluginUninstaller - UNINSTALL in a plugin card's menu (Liran, 2026-09-27:
// "REINSTALL and UNINSTALL in every plugin's menu"). It came out of RONE
// Reverse Reverb 1.1.7 staying a synth in FL Studio: FL keeps what it once
// scanned for as long as the file it sees has the same date and size, so a
// reinstall of the same build changes nothing there. Uninstall, let the DAW
// scan (it forgets the plugin), install again, scan: the DAW meets it new.
//
// What it removes: the plugin's own uninstaller (Windows: Inno, the Uninstall
// entry of its AppId) runs first, then whatever it left of the plugin's files
// goes too - a bundle folder that still holds a file the installer never put
// there, a copy at the top of the VST3 folder. Nothing outside the RONE names
// in the plugin folders is ever touched; presets and settings stay.
//
// Both need admin rights, so the Center runs itself once, elevated, with
// --uninstall-plugin <registry key> <files...> (one permission prompt), and
// then reads the result off the machine itself: the uninstall entry gone and
// the files gone. macOS has no uninstaller for a .pkg: the files are removed
// with the administrator password, the same way the .pkg was installed - and
// without one when they are in the user's own folders (Center 2.1).
// A plugin loaded in a DAW is never uninstalled: the user is told what to close.
// ============================================================================
namespace PluginUninstaller
{
    static constexpr const char* kFlag = "--uninstall-plugin";
    static constexpr const char* kAppIdFlag = "--app-id";   // follows the registry key; see runCommandLine

    struct Result
    {
        bool ok = false;
        juce::String error;             // for the user, when ! ok
        juce::StringArray hosts;        // programs that have it loaded - nothing was touched
        bool declined = false;          // the permission prompt was refused
        juce::StringArray leftovers;    // still on disk afterwards
    };

    // Every place an install of this plugin puts something a DAW or the user sees.
    inline juce::Array<juce::File> filesOf (const PluginInfo& p)
    {
        juce::Array<juce::File> files;
        auto add = [&files] (const juce::File& f) { files.addIfNotAlreadyThere (f); };

        const auto vst3Dir = VersionChecker::getVst3InstallDir();
        if (p.vst3Bundle.isNotEmpty())
        {
            add (vst3Dir.getChildFile (p.vst3Bundle));
           #if JUCE_WINDOWS
            add (vst3Dir.getParentDirectory().getChildFile (p.vst3Bundle));   // a top-level copy loads first
           #endif
        }
        if (p.id == "RONEAnalyzer")
        {
            // Its installer puts both VST3s at the top of the VST3 folder (Windows):
            // the Bridge on the master bus and, since 1.3.32, the per-track Channel.
            // 2.1.26: the Channel was unknown here, so an uninstall left it behind.
            for (const auto& name : VersionChecker::analyzerBundleNames())
            {
               #if JUCE_WINDOWS
                add (vst3Dir.getParentDirectory().getChildFile (name + ".vst3"));
               #else
                add (vst3Dir.getChildFile (name + ".vst3"));
               #endif
            }
        }

       #if JUCE_MAC
        if (p.auBundle.isNotEmpty())
        {
            add (VersionChecker::getAUInstallDir().getChildFile (p.auBundle));
            add (juce::File::getSpecialLocation (juce::File::userHomeDirectory)
                     .getChildFile ("Library/Audio/Plug-Ins/Components").getChildFile (p.auBundle));
        }
        if (p.standaloneExe.isNotEmpty())
        {
            const auto app = p.standaloneExe.replace (".exe", "") + ".app";
            add (juce::File ("/Applications").getChildFile (app));
            add (juce::File ("/Applications/RONE Plugins").getChildFile (app));
            add (VersionChecker::getUserAppsDir().getChildFile (app));
        }
        if (p.manualPdf.isNotEmpty())
        {
            add (juce::File ("/Users/Shared/RONE Plugins/Manuals").getChildFile (p.manualPdf));
            add (VersionChecker::getUserManualsDir().getChildFile (p.manualPdf));
        }
        // 2.1.45: the AAX (Pro Tools), which the .pkg / the Center puts in Avid's system folder.
        if (p.vst3Bundle.isNotEmpty() && p.id != "RONEAnalyzer")
            add (VersionChecker::getAaxInstallDir().getChildFile (VersionChecker::aaxBundleFor (p.vst3Bundle)));
        // 2.1.46: the Analyzer's two AAX (Bridge + Channel).
        if (p.id == "RONEAnalyzer")
            for (const auto& name : VersionChecker::analyzerBundleNames())
                add (VersionChecker::getAaxInstallDir().getChildFile (name + ".aaxplugin"));

        // Center 2.1 installs what was not system-wide into the user's folders.
        if (p.vst3Bundle.isNotEmpty())
            add (VersionChecker::getUserVst3Dir().getChildFile (p.vst3Bundle));
        if (p.id == "RONEAnalyzer")
            for (const auto& name : VersionChecker::analyzerBundleNames())
            {
                add (VersionChecker::getUserVst3Dir().getChildFile (name + ".vst3"));
                add (VersionChecker::getAUInstallDir().getChildFile (name + ".component"));
                add (VersionChecker::getUserAUDir().getChildFile (name + ".component"));
            }
       #else
        // 2.1.41: the plugin's AAX (Pro Tools), which its installer puts under Avid.
        if (p.vst3Bundle.isNotEmpty() && p.id != "RONEAnalyzer")
            add (VersionChecker::getAaxInstallDir().getChildFile (VersionChecker::aaxBundleFor (p.vst3Bundle)));
        // 2.1.46: the Analyzer's two AAX (Bridge + Channel).
        if (p.id == "RONEAnalyzer")
            for (const auto& name : VersionChecker::analyzerBundleNames())
                add (VersionChecker::getAaxInstallDir().getChildFile (name + ".aaxplugin"));
        const auto appDir = VersionChecker::getStandaloneInstallDir();
        if (p.standaloneExe.isNotEmpty())
            add (appDir.getChildFile (p.standaloneExe));
        if (p.manualPdf.isNotEmpty())
            add (appDir.getChildFile ("Manuals").getChildFile (p.manualPdf));
       #endif
        return files;
    }

    // The elevated side deletes only this: a RONE-named entry inside the plugin folders.
    inline bool isRemovable (const juce::File& f)
    {
        const auto n = f.getFileName();
        if (! (n.startsWith ("RONE ") || n.startsWith ("Rone ") || n.startsWithIgnoreCase ("ReverseReverb")))
            return false;

       #if JUCE_WINDOWS
        const juce::File roots[] { VersionChecker::getVst3InstallDir().getParentDirectory(),   // ...\Common Files\VST3
                                   VersionChecker::getStandaloneInstallDir(),                   // ...\RONE Plugins
                                   VersionChecker::getAaxInstallDir() };                        // ...\Avid\Audio\Plug-Ins\RONE
       #elif JUCE_MAC
        const juce::File roots[] { VersionChecker::getVst3InstallDir(), VersionChecker::getAUInstallDir(),
                                   VersionChecker::getUserVst3Dir(), VersionChecker::getUserAUDir(),
                                   juce::File ("/Applications"), VersionChecker::getUserAppsDir(),
                                   juce::File ("/Users/Shared/RONE Plugins/Manuals"), VersionChecker::getUserManualsDir(),
                                   VersionChecker::getAaxInstallDir() };   // 2.1.45: /Library/Application Support/Avid/Audio/Plug-Ins
       #else
        const juce::File roots[] { VersionChecker::getVst3InstallDir() };
       #endif
        for (const auto& r : roots)
            if (f.isAChildOf (r))
                return true;
        return false;
    }

    inline void removeFiles (const juce::StringArray& paths)
    {
        for (const auto& path : paths)
        {
            const juce::File f (path);
            if (! f.exists() || ! isRemovable (f)) continue;
            // 2.1.42: Pro Tools marks every AAX binary it scans read-only, and a
            // read-only file is not deleted - the AAX stayed behind after UNINSTALL.
            f.setReadOnly (false, true);
            if (f.isDirectory()) f.deleteRecursively (false);
            else                 f.deleteFile();
        }
    }

   #if JUCE_WINDOWS
    // "C:\...\unins000.exe" (quoted or not) -> the exe.
    inline juce::File uninstallerExe (const juce::String& registryKey)
    {
        const auto cmd = VersionChecker::getUninstallCommand (registryKey).trim();
        if (cmd.isEmpty()) return {};
        const auto path = cmd.startsWithChar ('"') ? cmd.substring (1).upToFirstOccurrenceOf ("\"", false, false)
                                                   : cmd.upToFirstOccurrenceOf (" /", false, false);
        const juce::File exe (path.trim());
        return exe.existsAsFile() ? exe : juce::File();
    }
   #endif

    // The elevated instance: run the uninstaller, wait for it, remove what is left, quit.
    inline bool runCommandLine (const juce::String& commandLine)
    {
        auto tokens = juce::StringArray::fromTokens (commandLine, true);
        const int at = tokens.indexOf (kFlag);
        if (at < 0) return false;
        if (at + 1 >= tokens.size()) return true;

        const auto registryKey = tokens[at + 1].unquoted();
        juce::StringArray paths;
        for (int i = at + 2; i < tokens.size(); ++i)
        {
            // 2.1.26: "--app-id {GUID}" - the installer's AppId as the manifest names
            // it. This elevated copy quits before any manifest is read, so a plugin
            // missing from VersionChecker's built-in table had no uninstaller here:
            // the files went, the Uninstall entry stayed, and the Center said "did
            // not finish" (support issue #10: Sidechain, 4 machines). registerInnoAppId
            // accepts the "{GUID}" shape only, so nothing else reaches a registry path.
            if (tokens[i] == kAppIdFlag && i + 1 < tokens.size())
            {
                VersionChecker::registerInnoAppId (registryKey, tokens[++i].unquoted());
                continue;
            }
            paths.add (tokens[i].unquoted());
        }

       #if JUCE_WINDOWS
        const auto exe = uninstallerExe (registryKey);
        if (exe != juce::File())
        {
            juce::ChildProcess p;
            if (p.start (juce::StringArray { exe.getFullPathName(), "/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART" }))
                p.waitForProcessToFinish (180000);

            // Inno's first phase hands over to a copy in %TEMP% and may return before
            // that one is done; its last act is removing the Uninstall entry.
            for (int waited = 0; waited < 120000 && VersionChecker::getUninstallCommand (registryKey).isNotEmpty(); waited += 250)
                juce::Thread::sleep (250);
            juce::Thread::sleep (500);
        }
       #endif

        removeFiles (paths);
        return true;
    }

    inline bool isCommandLineMode (const juce::String& commandLine)
    {
        return commandLine.contains (kFlag);
    }

   #if JUCE_WINDOWS
    inline juce::String quoteArg (const juce::String& s)   // Windows paths never hold a quote
    {
        return "\"" + s + "\"";
    }
   #endif

    // The programs that hold the plugin's files right now, by product name: a DAW with the VST3 (or the
    // Analyzer's AAX) loaded, or the plugin's own standalone (then the plugin's name). Empty = nothing holds it.
    // A full scan of the running programs (~150 ms, PluginInUse.h): call from a background thread.
    // The page asks it before an uninstall too (MainComponent "pluginHolders"): its hold key goes gray and
    // says which program to close (the one button language, design reels step 4, 9.12.2026).
    inline juce::StringArray holdersOf (const PluginInfo& p)
    {
        juce::StringArray hosts;
       #if JUCE_WINDOWS
        juce::Array<juce::File> bundles;
        if (p.vst3Bundle.isNotEmpty())
            bundles.add (VersionChecker::getVst3InstallDir().getChildFile (p.vst3Bundle));
        if (p.id == "RONEAnalyzer")
            for (const auto& name : VersionChecker::analyzerBundleNames())
            {
                bundles.add (VersionChecker::getVst3InstallDir().getParentDirectory().getChildFile (name + ".vst3"));
                bundles.add (VersionChecker::getAaxInstallDir().getChildFile (name + ".aaxplugin"));   // 2.1.46
            }
        const auto exe = p.standaloneExe.isNotEmpty() ? VersionChecker::getStandaloneInstallDir().getChildFile (p.standaloneExe)
                                                      : juce::File();
        const auto holders = PluginInUse::find (bundles, exe);
        if (! holders.isEmpty())
        {
            hosts = holders.hosts;
            if (holders.ownApp) hosts.addIfNotAlreadyThere (p.name);
        }
       #else
        juce::ignoreUnused (p);
       #endif
        return hosts;
    }

    // Blocking - call from a background thread.
    inline Result uninstall (const PluginInfo& p)
    {
        Result r;
        const auto files = filesOf (p);

       #if JUCE_WINDOWS
        // A DAW with the VST3 loaded holds the DLL: the uninstaller could not remove
        // it and the plugin would be half there. Say what to close instead.
        if (const auto hosts = holdersOf (p); ! hosts.isEmpty())
        {
            r.hosts = hosts;
            r.error = p.name + " is open in " + r.hosts.joinIntoString (", ") + ". Close it, then uninstall.";
            return r;
        }

        juce::String params = juce::String (kFlag) + " " + quoteArg (p.registryKey);
        // The AppId the manifest carries, for the elevated copy (which has no manifest).
        // Absent in an old manifest: the built-in table in VersionChecker.cpp answers.
        if (p.innoAppId.isNotEmpty())
            params << " " << kAppIdFlag << " " << quoteArg (p.innoAppId);
        for (const auto& f : files)
            if (f.exists())
                params << " " << quoteArg (f.getFullPathName());

        const auto self = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName();
        SHELLEXECUTEINFOW info {};
        info.cbSize = sizeof (info);
        info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
        info.lpVerb = L"runas";
        info.lpFile = self.toWideCharPointer();
        info.lpParameters = params.toWideCharPointer();
        info.nShow = SW_HIDE;
        if (! ShellExecuteExW (&info) || info.hProcess == nullptr)
        {
            r.declined = GetLastError() == ERROR_CANCELLED;
            r.error = r.declined ? juce::String ("Windows did not give permission - nothing was removed.")
                                 : juce::String ("Could not start the uninstaller.");
            return r;
        }
        WaitForSingleObject (info.hProcess, 300000);
        CloseHandle (info.hProcess);

        const bool entryGone = VersionChecker::getUninstallCommand (p.registryKey).isEmpty();
       #elif JUCE_MAC
        // What the Center 2.1 put in the user's folders goes without a password;
        // the password is asked for only when a .pkg's system-wide copy is left.
        const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory);
        for (const auto& f : files)
            if (f.exists() && isRemovable (f) && f.isAChildOf (home))
            {
                if (f.isDirectory()) f.deleteRecursively (false);
                else                 f.deleteFile();
            }

        juce::String quoted;
        for (const auto& f : files)
        {
            const auto path = f.getFullPathName();
            if (! f.exists() || ! isRemovable (f)) continue;
            if (path.containsAnyOf ("'\"\\")) { r.error = "Unexpected characters in " + path; return r; }
            quoted << " \\\"" << path << "\\\"";   // \"path\" inside the AppleScript string
        }
        juce::String rmFailure;
        if (quoted.isNotEmpty())
        {
            // Same as the install: std::system, since a ChildProcess cannot show the
            // password dialog from a background thread.
            //
            // Audit R171: osascript's own words are kept, as InstallBatcher does -
            // only -128 / "cancel" is the user saying no. Anything else (macOS
            // protecting an app, a file in use) used to read as "password not
            // given" and hid what was left behind.
            const auto errFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                     .getChildFile ("rone-uninstall-" + juce::Uuid().toString().substring (0, 8) + ".err.txt");
            errFile.getParentDirectory().createDirectory();
            const bool canCapture = ! errFile.getFullPathName().containsAnyOf ("'\"\\$`");
            const auto ran = MacAdmin::run ("-e 'do shell script \"/bin/rm -rf" + quoted + "\" with administrator privileges'",
                                            canCapture ? errFile : juce::File());
            const int status = ran.status;
            const auto err = ran.err;

            if (status != 0)
            {
                if (! canCapture || err.contains ("-128") || err.containsIgnoreCase ("cancel"))
                {
                    r.declined = true;
                    r.error = "The administrator password was not given - nothing was removed.";
                    return r;
                }
                rmFailure = MacAdmin::scriptingUnavailable (err)
                                ? MacAdmin::scriptingUnavailableText()
                                      + ". In Finder, move the files to the Trash - Finder asks for the password itself"
                          : err.isNotEmpty() ? err.fromLastOccurrenceOf ("execution error:", false, false).trim()
                                             : MacAdmin::noAnswerText (ran, "the removal");   // #282
                if (rmFailure.containsIgnoreCase ("not permitted"))
                    rmFailure << " - allow RONE Plugins Center in System Settings > Privacy & Security > App Management,"
                                 " then uninstall again";
            }
        }
        const bool entryGone = true;
       #else
        removeFiles ([&files] { juce::StringArray s; for (const auto& f : files) s.add (f.getFullPathName()); return s; }());
        const bool entryGone = true;
       #endif

        for (const auto& f : files)
            if (f.exists())
                r.leftovers.add (f.getFullPathName());

        if (entryGone)
            VersionChecker::clearInstalledVersion (p.registryKey);

        r.ok = entryGone && r.leftovers.isEmpty();
       #if JUCE_MAC
        if (rmFailure.isNotEmpty())
        {
            r.ok = false;
            r.error = "Could not remove: " + rmFailure
                    + (r.leftovers.isEmpty() ? juce::String() : ". Still there: " + r.leftovers.joinIntoString (", "));
        }
       #endif
        // The Uninstall entry is still there: its uninstaller never ran or never
        // finished. A restart changes nothing about that (2.1.26, issue #10) - the
        // entry Windows itself lists is the way out.
        if (! r.ok && r.error.isEmpty())
            r.error = ! entryGone ? "The uninstaller did not finish. Remove " + p.name
                                        + " from Windows Settings > Apps > Installed apps, then try again."
                                  : "Some files could not be removed: " + r.leftovers.joinIntoString (", ");
        return r;
    }
}
