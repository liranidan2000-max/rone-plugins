#pragma once
#include <juce_core/juce_core.h>

// This repository is public. A product whose name is not out yet is known here only by a hash of its name, never by
// the name itself: "x" + FNV-1a (32 bit) of the name in small letters. The page builds the same key (ui/src/nameKey.js),
// and the icon file carries it (Resources/x........_icon.png). On the day the name is public: put it back in plain
// letters (OldVersionCleaner::isOurs, OsCrashScanner::isRoneName, glyphs.jsx, the icon) and delete both files.
namespace UnnamedProduct
{
    inline constexpr juce::uint32 hash = 0x80372b7du;
    inline constexpr int length = 9;

    inline juce::uint32 hashOf (const juce::String& s)
    {
        juce::uint32 h = 0x811c9dc5u;
        for (auto t = s.getCharPointer(); ! t.isEmpty();)
        {
            auto c = (juce::uint32) t.getAndAdvance();
            if (c >= 'A' && c <= 'Z') c += 32;
            h = (h ^ (c & 0xffu)) * 0x01000193u;
        }
        return h;
    }

    // "<its name>.vst3", "<its name>.component" ... in any case of letters
    inline bool startsWithName (const juce::String& fileName)
    {
        return fileName.length() >= length && hashOf (fileName.substring (0, length)) == hash;
    }

    // an id -> the key its icon file is kept under
    inline juce::String key (const juce::String& id)
    {
        return "x" + juce::String::toHexString ((int) hashOf (id)).paddedLeft ('0', 8);
    }
}
