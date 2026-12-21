#pragma once

#include <JuceHeader.h>
#include <map>
#include "DawIcon.h"

// ============================================================================
// DawDetector - which DAWs are on this computer (Center 2.0).
//
// "I installed it and the plugin is not in my DAW" is the support question
// that comes back most: the DAW keeps the list it scanned and only learns about
// a new plugin when it is told to look again. Knowing the DAW lets the page
// show the right steps after every install ("FL Studio: Options > Manage
// plugins > Start scan") instead of a generic "rescan your plugins".
//
// Read from the folders the DAWs install into - cheap, no process scan, no
// registry walk on a timer. The newest version of each DAW is the one named.
// ============================================================================
namespace DawDetector
{
    struct Daw
    {
        juce::String id;      // fl | ableton | cubase | studioone | reaper | bitwig | logic
        juce::String name;    // "FL Studio 2026", "Ableton Live 12 Suite"
        juce::File   app;     // its exe (Windows) or .app (Mac): where its icon is read from
    };

    namespace detail
    {
        // Newest first by the number in the name ("FL Studio 2026" over "FL Studio 21").
        inline juce::String newest (juce::StringArray names)
        {
            names.sortNatural();
            return names.isEmpty() ? juce::String() : names[names.size() - 1];
        }

        inline juce::StringArray childDirs (const juce::File& dir, const juce::String& prefix,
                                            const juce::String& mustContain = {})
        {
            juce::StringArray out;
            if (! dir.isDirectory())
                return out;
            for (const auto& f : dir.findChildFiles (juce::File::findDirectories, false, prefix + "*"))
                if (mustContain.isEmpty() || f.getChildFile (mustContain).exists())
                    out.add (f.getFileName());
            return out;
        }
    }

    inline juce::Array<Daw> find()
    {
        juce::Array<Daw> found;
        auto add = [&found] (const char* id, const juce::String& name, const juce::File& app)
        {
            if (name.isNotEmpty())
                found.add ({ id, name.trim(), app });
        };

       #if JUCE_WINDOWS
        const auto pf = juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory);     // C:\Program Files
        const auto pd = juce::File::getSpecialLocation (juce::File::commonApplicationDataDirectory);  // C:\ProgramData

        // The program inside a DAW's folder, when its file name carries the version ("Cubase14.exe").
        auto exeIn = [] (const juce::File& dir, const juce::String& pattern)
        {
            const auto exes = dir.findChildFiles (juce::File::findFiles, false, pattern);
            return exes.isEmpty() ? juce::File() : exes.getFirst();
        };

        {
            const auto dir = pf.getChildFile ("Image-Line");
            const auto fl = detail::newest (detail::childDirs (dir, "FL Studio ", "FL64.exe"));
            add ("fl", fl, dir.getChildFile (fl).getChildFile ("FL64.exe"));
        }

        // Ableton keeps one folder per edition under ProgramData: "Live 12 Suite"
        {
            const auto live = detail::newest (detail::childDirs (pd.getChildFile ("Ableton"), "Live "));
            if (live.isNotEmpty())
                add ("ableton", "Ableton " + live, exeIn (pd.getChildFile ("Ableton").getChildFile (live).getChildFile ("Program"), "Ableton Live*.exe"));
        }

        {
            const auto dir = pf.getChildFile ("Steinberg");
            const auto cubase = detail::newest (detail::childDirs (dir, "Cubase"));
            add ("cubase", cubase, exeIn (dir.getChildFile (cubase), "Cubase*.exe"));
        }
        {
            const auto dir = pf.getChildFile ("PreSonus");
            const auto one = detail::newest (detail::childDirs (dir, "Studio One"));
            add ("studioone", one, exeIn (dir.getChildFile (one), "Studio One.exe"));
        }

        for (auto* folder : { "REAPER (x64)", "REAPER" })
        {
            const auto reaper = pf.getChildFile (folder).getChildFile ("reaper.exe");
            if (reaper.existsAsFile())
            {
                add ("reaper", "REAPER", reaper);
                break;
            }
        }

        if (pf.getChildFile ("Bitwig Studio").isDirectory())
            add ("bitwig", "Bitwig Studio", exeIn (pf.getChildFile ("Bitwig Studio"), "Bitwig Studio.exe"));

        // 2.1.41: RONE plugins ship as AAX (Pro Tools); on the Mac too since 2.1.45.
        {
            const auto proTools = pf.getChildFile ("Avid").getChildFile ("Pro Tools").getChildFile ("ProTools.exe");
            if (proTools.existsAsFile())
                add ("protools", "Pro Tools", proTools);
        }

       #elif JUCE_MAC
        const juce::File apps ("/Applications");
        auto appsNamed = [&apps] (const juce::String& prefix)
        {
            juce::StringArray out;
            for (const auto& f : apps.findChildFiles (juce::File::findDirectories, false, prefix + "*.app"))
                out.add (f.getFileNameWithoutExtension());
            return out;
        };

        auto addApp = [&] (const char* id, const juce::String& prefix)
        {
            const auto name = detail::newest (appsNamed (prefix));
            add (id, name, apps.getChildFile (name + ".app"));
        };

        addApp ("fl",        "FL Studio");
        addApp ("ableton",   "Ableton Live");
        addApp ("logic",     "Logic Pro");
        addApp ("cubase",    "Cubase");
        addApp ("studioone", "Studio One");
        addApp ("reaper",    "REAPER");
        addApp ("bitwig",    "Bitwig Studio");
        // 2.1.45: the Mac pkgs carry the AAX too.
        if (const auto proTools = detail::newest (appsNamed ("Pro Tools")); proTools.isNotEmpty())
            add ("protools", "Pro Tools", apps.getChildFile (proTools + ".app"));
       #endif

        return found;
    }

    /** For the page; message thread only (an icon is read once per run). */
    inline juce::var toVar (const juce::Array<Daw>& daws)
    {
        static std::map<juce::String, juce::String> icons;
        juce::Array<juce::var> arr;
        for (const auto& d : daws)
        {
            auto* o = new juce::DynamicObject();
            o->setProperty ("id", d.id);
            o->setProperty ("name", d.name);

            const auto path = d.app.getFullPathName();
            if (path.isNotEmpty() && icons.find (path) == icons.end())
                icons[path] = DawIcon::dataUrl (d.app);
            if (path.isNotEmpty() && icons[path].isNotEmpty())
                o->setProperty ("icon", icons[path]);
            arr.add (juce::var (o));
        }
        return arr;
    }
}
