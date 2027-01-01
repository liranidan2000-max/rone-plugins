#pragma once
#include <juce_core/juce_core.h>

/** The catalog (versions.json) as the plugins on this system should read it. Its "version" is the Windows build's
    number; a Mac build has its own, "version_mac". The plugins' "version X is available" bar compares itself with the
    number the Center leaves in LatestVersions.xml, and until 2.1.82 that was the Windows number on a Mac too: a customer
    was offered RONE Sidechain 2.0.1, which only Windows had, and the Center then had nothing to install (support, 1.1.2027).
    Plugins that are out already are helped as well: while the Center reads the catalog they do not fetch it themselves. */
inline juce::var catalogForSystem (const juce::var& root, bool mac)
{
    if (! mac)
        return root;

    auto copy = root.clone();
    if (auto* plugins = copy.getProperty ("plugins", {}).getArray())
        for (auto& plugin : *plugins)
            if (const auto own = plugin.getProperty ("version_mac", {}).toString(); own.isNotEmpty())
                if (auto* entry = plugin.getDynamicObject())
                    entry->setProperty ("version", own);
    return copy;
}
