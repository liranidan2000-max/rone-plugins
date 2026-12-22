// ============================================================================
// PoolEditorHost - many different RONE plug-ins in one process, their windows
// opened and closed in any order: the test of Shared/RoneWebViewPool.h.
//
//   PoolEditorHost <script.txt> <out folder>
//
// One command a line. A window is <plug-in letter><instance number>:
//   plugin A <path.vst3>     load a plug-in
//   open A1 B1 ...           editors + windows, all in ONE message-loop turn
//   build A1 ...             the editors only: made, not on a window yet (a host that prepares the next window first)
//   show A1 ...              and now their windows
//   close A1 ...             window + editor deleted
//   drop A1 ...              and the instance (the last one unloads the DLL's statics)
//   unload                   every instance and every module gone
//   wait <ms>
//   killbrowser              ends every WebView2 browser process of this host
//   ctrlwheel A1 <n>        n notches of ctrl + wheel over the page (the browser's own zoom)
//   snap <name>              one picture per open window: <out>/<name>-A1.png
//   count                    browser processes, all WebView2 processes and their private MB
// After an open, each window is watched until its picture is no longer one flat
// colour: PAINTED <window> <ms>, or WHITE after 25 s. Run it on a hidden desktop
// with RONE_WEBVIEW_TEST_ROOT set (run_pool.mjs).
// ============================================================================
#include <JuceHeader.h>

#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <map>
#include <set>
#include <iostream>

static double nowMs() { return juce::Time::getMillisecondCounterHiRes(); }
static void pump (double ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil ((int) ms); }

struct Win
{
    std::unique_ptr<juce::AudioPluginInstance> inst;
    std::unique_ptr<juce::AudioProcessorEditor> ed;
    std::unique_ptr<juce::DocumentWindow> win;
    double openedAt = 0; bool painted = false;
};
static std::map<juce::String, Win> wins;
static std::map<juce::String, juce::PluginDescription> plugs;

static juce::Image grab (juce::Component& c)
{
    auto h = (HWND) c.getPeer()->getNativeHandle();
    RECT r {}; GetClientRect (h, &r);
    const int w = r.right, hh = r.bottom;
    if (w < 8 || hh < 8) return {};
    HDC dc = GetDC (h), mem = CreateCompatibleDC (dc);
    BITMAPINFO bi {}; bi.bmiHeader = { sizeof (BITMAPINFOHEADER), w, -hh, 1, 32, BI_RGB };
    void* bits = nullptr;
    HBITMAP bm = CreateDIBSection (mem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    auto old = SelectObject (mem, bm);
    juce::Image img (juce::Image::ARGB, w, hh, true);
    if (PrintWindow (h, mem, 2 | 1))
    {
        juce::Image::BitmapData d (img, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < hh; ++y)
            for (int x = 0; x < w; ++x)
            {
                const auto p = ((juce::uint32*) bits)[y * w + x];
                d.setPixelColour (x, y, juce::Colour ((juce::uint32) (0xff000000u | (p & 0xffffffu))));
            }
    }
    SelectObject (mem, old); DeleteObject (bm); DeleteDC (mem); ReleaseDC (h, dc);
    return img;
}

// a page is there when no single colour owns the window
static bool hasPicture (juce::Component& c)
{
    const auto img = grab (c);
    if (! img.isValid()) return false;
    std::map<juce::uint32, int> seen; int n = 0, top = 0;
    for (int y = 4; y < img.getHeight(); y += 7)
        for (int x = 4; x < img.getWidth(); x += 7) { top = juce::jmax (top, ++seen[img.getPixelAt (x, y).getARGB()]); ++n; }
    return n > 0 && top < n * 0.93 && seen.size() > 20;
}

static std::vector<std::pair<DWORD, bool>> webviews()      // our WebView2 processes; true = a browser process (our direct child)
{
    std::multimap<DWORD, DWORD> kids; std::set<DWORD> wv;
    HANDLE snap = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0); PROCESSENTRY32W e { sizeof (e) };
    for (BOOL ok = Process32FirstW (snap, &e); ok; ok = Process32NextW (snap, &e))
        if (_wcsicmp (e.szExeFile, L"msedgewebview2.exe") == 0) { kids.emplace (e.th32ParentProcessID, e.th32ProcessID); wv.insert (e.th32ProcessID); }
    CloseHandle (snap);
    std::vector<std::pair<DWORD, bool>> out; auto r = kids.equal_range (GetCurrentProcessId());
    for (auto i = r.first; i != r.second; ++i) { out.push_back ({ i->second, true }); auto q = kids.equal_range (i->second); for (auto j = q.first; j != q.second; ++j) out.push_back ({ j->second, false }); }
    return out;
}

static void watch (double limitMs)
{
    const double until = nowMs() + limitMs;
    for (;;)
    {
        bool open = false;
        for (auto& [k, w] : wins)
            if (w.win != nullptr && ! w.painted)
            {
                if (hasPicture (*w.win)) { w.painted = true; std::cout << "PAINTED " << k << " " << (int) (nowMs() - w.openedAt) << std::endl; }
                else open = true;
            }
        if (! open) return;
        if (nowMs() > until) break;
        pump (15);
    }
    for (auto& [k, w] : wins) if (w.win != nullptr && ! w.painted) std::cout << "WHITE " << k << std::endl;
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 3) { std::cout << "usage: PoolEditorHost <script.txt> <out folder>" << std::endl; return 2; }
    const juce::File out (juce::String::fromUTF8 (argv[2])); out.createDirectory();
    juce::AudioPluginFormatManager fm; fm.addDefaultFormats();
    juce::VST3PluginFormat vst3; juce::String err; int spot = 0;

    for (auto line : juce::StringArray::fromLines (juce::File (juce::String::fromUTF8 (argv[1])).loadFileAsString()))
    {
        auto t = juce::StringArray::fromTokens (line.trim(), " ", "\""); if (t.isEmpty() || t[0].isEmpty() || t[0].startsWith ("#")) continue;
        const auto cmd = t[0]; t.remove (0);
        if (cmd == "plugin")
        {
            juce::OwnedArray<juce::PluginDescription> d; vst3.findAllTypesForFile (d, line.trim().fromFirstOccurrenceOf (t[0] + " ", false, false));
            if (d.isEmpty()) { std::cout << "FAIL load " << line << std::endl; return 2; }
            plugs[t[0]] = *d[0]; std::cout << "LOADED " << t[0] << " " << d[0]->name << " " << d[0]->version << std::endl;
        }
        else if (cmd == "open" || cmd == "build" || cmd == "show")
        {
            for (auto& k : t)
            {
                auto& w = wins[k];
                if (w.inst == nullptr) { w.inst = fm.createPluginInstance (plugs[k.substring (0, 1)], 48000.0, 512, err); if (w.inst == nullptr) { std::cout << "FAIL " << k << " " << err << std::endl; return 2; } w.inst->prepareToPlay (48000.0, 512); }
            }
            for (auto& k : t)
            {
                auto& w = wins[k]; w.openedAt = nowMs(); w.painted = false;
                if (cmd != "show") w.ed.reset (w.inst->createEditorIfNeeded());
                if (cmd == "build") { std::cout << "BUILT " << k << std::endl; continue; }
                w.win = std::make_unique<juce::DocumentWindow> (k, juce::Colours::magenta, 0);
                w.win->setUsingNativeTitleBar (true); w.win->setContentNonOwned (w.ed.get(), true);
                w.win->setTopLeftPosition (20 + (spot % 6) * 40, 20 + (spot % 6) * 30); ++spot; w.win->setVisible (true);
                std::cout << "OPEN " << k << " " << (int) (nowMs() - w.openedAt) << std::endl;
            }
            if (cmd != "build") watch (25000);
        }
        else if (cmd == "close" || cmd == "drop") for (auto& k : t) { auto& w = wins[k]; const auto a = nowMs(); w.win.reset(); w.ed.reset(); if (cmd == "drop") w.inst.reset(); std::cout << (cmd == "drop" ? "DROP " : "CLOSE ") << k << " " << (int) (nowMs() - a) << std::endl; }
        else if (cmd == "unload") { wins.clear(); std::cout << "UNLOADED" << std::endl; }
        else if (cmd == "wait") pump (t[0].getDoubleValue());
        else if (cmd == "killbrowser") { for (auto [id, browser] : webviews()) if (browser) { HANDLE h = OpenProcess (PROCESS_TERMINATE, FALSE, id); TerminateProcess (h, 1); CloseHandle (h); std::cout << "KILLED " << id << std::endl; } }
        else if (cmd == "ctrlwheel")
        {
            HWND page = nullptr;
            EnumChildWindows ((HWND) wins[t[0]].win->getPeer()->getNativeHandle(), [] (HWND h, LPARAM p) -> BOOL { wchar_t c[64] {}; GetClassNameW (h, c, 63); if (wcscmp (c, L"Chrome_RenderWidgetHostHWND") == 0) { *(HWND*) p = h; return FALSE; } return TRUE; }, (LPARAM) &page);
            RECT r {}; GetWindowRect (page, &r); const int n = t[1].getIntValue();
            for (int i = 0; i < std::abs (n); ++i) { PostMessageW (page, WM_MOUSEWHEEL, MAKEWPARAM (MK_CONTROL, n > 0 ? 120 : -120), MAKELPARAM ((r.left + r.right) / 2, (r.top + r.bottom) / 2)); pump (120); }
            std::cout << "WHEEL " << t[0] << " " << (page != nullptr ? "sent" : "NO PAGE") << std::endl;
        }
        else if (cmd == "snap")
        {
            for (auto& [k, w] : wins) if (w.win != nullptr)
            {
                const auto f = out.getChildFile (t[0] + "-" + k + ".png"); f.deleteFile(); juce::FileOutputStream s (f); juce::PNGImageFormat().writeImageToStream (grab (*w.win), s);
                std::cout << "SNAP " << k << " " << (hasPicture (*w.win) ? "picture" : "FLAT") << std::endl;
            }
        }
        else if (cmd == "count")
        {
            int browsers = 0, all = 0; double mb = 0;
            for (auto [id, b] : webviews()) { ++all; browsers += b ? 1 : 0; HANDLE h = OpenProcess (PROCESS_QUERY_LIMITED_INFORMATION, FALSE, id); PROCESS_MEMORY_COUNTERS_EX2 m { sizeof (m) }; if (h != nullptr && GetProcessMemoryInfo (h, (PROCESS_MEMORY_COUNTERS*) &m, sizeof (m))) mb += m.PrivateWorkingSetSize / 1048576.0; CloseHandle (h); }
            std::cout << "COUNT browsers " << browsers << " processes " << all << " MB " << (int) mb << std::endl;
        }
        else { std::cout << "FAIL what is " << cmd << std::endl; return 2; }
    }
    wins.clear(); pump (300);
    std::cout << "END" << std::endl;
    return 0;
}
