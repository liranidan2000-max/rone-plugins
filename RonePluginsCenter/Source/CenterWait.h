#pragma once
#include "VersionChecker.h"
#include <vector>

// ============================================================================
// What the Center's own update is waiting for, in words.
//
// It used to say "as soon as the installs finish" whatever the reason was. A customer on a
// Mac read that with nothing installing at all (4.12.2026): the work the Center saw was its
// own download. Now the message names the plugin and what it is doing, or says that the
// Center itself is on its way down.
//
// `code` + `params` are what the page translates (i18n.js 'msg.<code>'); `text` is the same
// line in English. Tested by tests/center_wait.
// ============================================================================
namespace CenterWait
{
struct Line
{
    juce::String code, text;
    juce::NamedValueSet params;
};

// What needs the user's hand comes first (a DAW to close), then what is moving now.
inline int rank (PluginStatus s) noexcept
{
    switch (s)
    {
        case PluginStatus::WaitingForHost:  return 0;
        case PluginStatus::Installing:      return 1;
        case PluginStatus::Downloading:     return 2;
        case PluginStatus::Uninstalling:    return 3;
        case PluginStatus::ReadyToInstall:  return 4;
        case PluginStatus::Queued:          return 5;
        default:                            return 99;
    }
}

// `ownDownload` = the Center's own file is in the download queue; `progress` of it, 0..1.
inline Line describe (const std::vector<PluginInfo>& plugins, const juce::String& centerVersion,
                      bool ownDownload, double progress)
{
    const PluginInfo* first = nullptr;
    for (auto& p : plugins)
        if (rank (p.status) < (first != nullptr ? rank (first->status) : 99))
            first = &p;

    Line out;
    const auto version = juce::StringArray::fromTokens (centerVersion, ".", {});
    const auto shortVersion = version.joinIntoString (".", 0, 3);
    out.params.set ("version", shortVersion);

    if (first == nullptr)
    {
        if (ownDownload)
        {
            const int percent = juce::jlimit (0, 99, (int) (progress * 100.0));
            out.code = "center_update_getting";
            out.params.set ("percent", percent);
            out.text = "Center " + shortVersion + " is downloading (" + juce::String (percent)
                     + "%). It updates by itself when the download is done.";
            return out;
        }
        out.code = "center_update_waiting";
        out.text = "The Center updates itself as soon as the installs finish.";
        return out;
    }

    const auto name = first->name.isNotEmpty() ? first->name : first->id;
    const auto host = first->waitingFor;
    const juce::String start ("The Center updates itself when the installs finish. ");
    out.params.set ("name", name);

    switch (first->status)
    {
        case PluginStatus::WaitingForHost:
            if (host.isNotEmpty())
            {
                out.params.set ("host", host);
                out.code = "center_update_wait_host";
                out.text = start + name + " is loaded in " + host + ". Close " + host + " and it installs by itself.";
            }
            else
            {
                out.code = "center_update_wait_own";
                out.text = start + name + " is still open. Close it and it installs by itself.";
            }
            break;
        case PluginStatus::Installing:
            out.code = "center_update_wait_install";
            out.text = start + name + " is installing now.";
            break;
        case PluginStatus::Downloading:
            out.code = "center_update_wait_download";
            out.text = start + name + " is downloading now.";
            break;
        case PluginStatus::Uninstalling:
            out.code = "center_update_wait_uninstall";
            out.text = "The Center updates itself when " + name + " is uninstalled.";
            break;
        default:
            out.code = "center_update_wait_next";
            out.text = start + name + " is next.";
            break;
    }
    return out;
}
} // namespace CenterWait
