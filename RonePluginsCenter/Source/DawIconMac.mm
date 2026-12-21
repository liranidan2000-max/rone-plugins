// The Mac half of DawIcon.h: the icon Finder shows for an app, as PNG bytes.
#import <AppKit/AppKit.h>
#include "DawIcon.h"

juce::MemoryBlock DawIcon::pngOfApp (const juce::String& path)
{
    juce::MemoryBlock out;

    @autoreleasepool
    {
        NSString* file = [NSString stringWithUTF8String: path.toRawUTF8()];
        NSImage* icon = file != nil ? [[NSWorkspace sharedWorkspace] iconForFile: file] : nil;
        if (icon == nil)
            return out;

        NSBitmapImageRep* rep = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes: nullptr
                                                                         pixelsWide: size
                                                                         pixelsHigh: size
                                                                      bitsPerSample: 8
                                                                    samplesPerPixel: 4
                                                                           hasAlpha: YES
                                                                           isPlanar: NO
                                                                     colorSpaceName: NSDeviceRGBColorSpace
                                                                        bytesPerRow: 0
                                                                       bitsPerPixel: 0];
        if (rep == nil)
            return out;

        [NSGraphicsContext saveGraphicsState];
        [NSGraphicsContext setCurrentContext: [NSGraphicsContext graphicsContextWithBitmapImageRep: rep]];
        [icon drawInRect: NSMakeRect (0, 0, size, size) fromRect: NSZeroRect operation: NSCompositingOperationCopy fraction: 1.0];
        [NSGraphicsContext restoreGraphicsState];

        if (NSData* png = [rep representationUsingType: NSBitmapImageFileTypePNG properties: @{}])
            out.append ([png bytes], (size_t) [png length]);

       #if ! __has_feature (objc_arc)
        [rep release];
       #endif
    }

    return out;
}
