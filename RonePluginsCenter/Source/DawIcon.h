#pragma once

#include <JuceHeader.h>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <shlobj.h>
 #include <vector>
#endif

// ============================================================================
// DawIcon - the DAW's own icon, for the key at the top of the page (Liran
// 21.12.2026: "bring the icon of the DAW itself").
//
// Read from the DAW on this computer (its exe on Windows, its .app on the Mac),
// so it is always the version the person has and no brand files ship with the
// Center. The page gets it as a data: URL; empty = the page shows its own mark.
// Same reader as RONE VST MANAGER's DawIcon.h.
// ============================================================================
namespace DawIcon
{
    constexpr int size = 64;

   #if JUCE_MAC
    /** Source/DawIconMac.mm: the .app's icon as PNG bytes. */
    juce::MemoryBlock pngOfApp (const juce::String& path);
   #endif

   #if JUCE_WINDOWS
    inline juce::MemoryBlock pngOfExe (const juce::File& exe)
    {
        juce::MemoryBlock out;
        HICON icon = nullptr;
        if (SHDefExtractIconW (exe.getFullPathName().toWideCharPointer(), 0, 0, &icon, nullptr, MAKELONG (size, 16)) != S_OK || icon == nullptr)
            return out;

        ICONINFO info {};
        if (GetIconInfo (icon, &info))
        {
            BITMAP bm {};
            if (info.hbmColor != nullptr)
                GetObject (info.hbmColor, sizeof (bm), &bm);

            const int w = bm.bmWidth, h = bm.bmHeight;
            if (w > 0 && h > 0 && w <= 256 && h <= 256)
            {
                BITMAPINFO bi {};
                bi.bmiHeader.biSize        = sizeof (BITMAPINFOHEADER);
                bi.bmiHeader.biWidth       = w;
                bi.bmiHeader.biHeight      = -h;   // top-down
                bi.bmiHeader.biPlanes      = 1;
                bi.bmiHeader.biBitCount    = 32;
                bi.bmiHeader.biCompression = BI_RGB;

                std::vector<juce::uint32> px ((size_t) (w * h));
                HDC dc = GetDC (nullptr);
                if (GetDIBits (dc, info.hbmColor, 0, (UINT) h, px.data(), &bi, DIB_RGB_COLORS) == h)
                {
                    bool hasAlpha = false;
                    for (auto p : px)
                        if ((p >> 24) != 0) { hasAlpha = true; break; }

                    juce::Image img (juce::Image::ARGB, w, h, true);
                    for (int y = 0; y < h; ++y)
                        for (int x = 0; x < w; ++x)
                        {
                            const auto p = px[(size_t) (y * w + x)];
                            img.setPixelAt (x, y, juce::Colour ((juce::uint8) (p >> 16), (juce::uint8) (p >> 8), (juce::uint8) p,
                                                                hasAlpha ? (juce::uint8) (p >> 24) : (juce::uint8) 255));
                        }

                    juce::MemoryOutputStream os (out, false);
                    juce::PNGImageFormat().writeImageToStream (img, os);
                }
                ReleaseDC (nullptr, dc);
            }
            if (info.hbmColor != nullptr) DeleteObject (info.hbmColor);
            if (info.hbmMask  != nullptr) DeleteObject (info.hbmMask);
        }
        DestroyIcon (icon);
        return out;
    }
   #endif

    /** "data:image/png;base64,..." of the DAW at `app`, or empty. */
    inline juce::String dataUrl (const juce::File& app)
    {
        if (! app.exists())
            return {};

       #if JUCE_WINDOWS
        const auto png = pngOfExe (app);
       #elif JUCE_MAC
        const auto png = pngOfApp (app.getFullPathName());
       #else
        const juce::MemoryBlock png;
       #endif

        return png.isEmpty() ? juce::String()
                             : "data:image/png;base64," + juce::Base64::toBase64 (png.getData(), png.getSize());
    }
}
