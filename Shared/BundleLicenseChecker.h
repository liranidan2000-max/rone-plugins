#pragma once

// juce_core only — so this header also compiles in plugins that include
// JUCE modules directly instead of a generated JuceHeader.h (e.g. Flanger).
#include <juce_core/juce_core.h>
#include <atomic>
#include "RoneEntitlement.h"
#include "RemoteLicenseGate.h"

#if JUCE_WINDOWS
 // windows.h must not leak min/max macros into JUCE headers included after
 // this one (std::numeric_limits<>::max() turns into a syntax error).
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#endif

// ============================================================================
// BundleLicenseChecker — lightweight, read-only license check for plugins
//
// Each RONE plugin includes this header to ask what the user is entitled to.
// The Center writes the license state to a shared XML file; plugins just
// read it.
//
// Usage:
//   if (BundleLicenseChecker::isProductLicensed ("RoneStutter"))
//       enableProFeatures();
//
// ----------------------------------------------------------------------------
// TWO WAYS TO OWN A PLUGIN
// ----------------------------------------------------------------------------
// RONE ALL ACCESS ($20/mo) covers every plugin — that is `licensed="1"` in
// the file. A per-plugin LIFETIME licence covers exactly one product and is
// listed in the `products` attribute. isProductLicensed() answers both - it
// is the only check a plugin should call.
//
// isBundleLicensed() is ALL-ACCESS-only, so a lifetime buyer never passes it.
// No product calls it any more; it is [[deprecated]] so that a new caller
// shows up as a compiler warning, and it goes in a later Shared rebuild
// (audit R267). A lifetime-only customer gets `licensed="0"`, which is what
// keeps the builds shipped before lifetime licences existed locked: they only
// know how to read `licensed`.
//
// ----------------------------------------------------------------------------
// OPEN / LOCKED STATE
// ----------------------------------------------------------------------------
// The old compile-time RONE_BETA_MODE flag is gone. "Everything runs free"
// is now controlled REMOTELY via RemoteLicenseGate (the `license_mode` field
// of versions.json). Plugins combine the two:
//
//     unlocked = RemoteLicenseGate::isOpenMode() || isProductLicensed ("<id>")
//
// so flipping license_mode to "enforced" on GitHub locks every install that
// has this build, without recompiling anything.
// ============================================================================

class BundleLicenseChecker
{
public:
    // ---- ALL ACCESS check: read the shared XML file ------------------------
    // True only while an ALL ACCESS subscription is active. Owning a plugin
    // outright does NOT make this true — see the note above.
    [[deprecated ("ALL ACCESS only - a lifetime buyer is locked out. Use isProductLicensed (\"<id>\")")]]
    static bool isBundleLicensed()
    {
        const auto state = readLicenseState();

        if (! state.valid)
            return false;

        if (! state.bundle)
        {
            DBG ("BundleLicenseChecker: licensed = false in XML");
            return false;
        }

        // 8 days = the Center's 7-day offline grace plus a day of buffer.
        return passLive (state);
    }

    // ---- Per-plugin check: ALL ACCESS, or this one product owned outright --
    // `productId` is the canonical id from versions.json ("RoneStutter",
    // "RoneStucker", ...) — the same token the Center writes into `products`.
    static bool isProductLicensed (const juce::String& productId)
    {
        const auto state = readLicenseState();

        if (! state.valid)
            return false;

        // ALL ACCESS covers everything, but on its own 8-day window: a
        // subscriber must not inherit the perpetual grace below.
        if (passLive (state))
            return true;

        // The pass ended at its signed `exp` while the Center was not there to
        // say so (closed, or this computer offline): ask it to check now, so a
        // customer who has paid is open again within seconds - and one who has
        // not stays closed.
        if (passEnded (state))
            wakeCenterToCheck();

        if (! ownsProduct (state.products, productId))
            return false;

        // 90 days for a perpetual licence. It has nothing to expire; the only
        // reason to re-check at all is a refund, and the Center re-validates
        // every 24h anyway. Locking a paying owner out of a plugin he bought
        // after 8 offline days would be wrong.
        return withinGrace (state, PERPETUAL_GRACE_MS);
    }

    // ---- A product sold apart: owned outright, ALL ACCESS does NOT cover it --
    // (KALIFONIC is its own product.) Same parse, same token rule and the same
    // perpetual window as an owned product above; only the bundle shortcut is gone.
    static bool isProductOwnedApart (const juce::String& productId)
    {
        const auto state = readLicenseState();
        return state.valid && ownsProduct (state.products, productId) && withinGrace (state, PERPETUAL_GRACE_MS);
    }

    // Helper: get the license file path (shared with Center app)
    static juce::File getLicenseFile()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("RonePlugins")
                   .getChildFile ("BundleLicense.xml");
    }

    // ---- Quick registry check (Windows only) -------------------------------
    // Nothing reads it (the Center still writes BundleStatus); goes with
    // isBundleLicensed() in a later Shared rebuild (audit R267).
    [[deprecated ("unused - the licence lives in BundleLicense.xml")]]
    static juce::String getRegistryStatus()
    {
    #if JUCE_WINDOWS
        HKEY hKey = nullptr;

        if (RegOpenKeyExW (HKEY_CURRENT_USER,
                           L"Software\\RONE\\License",
                           0, KEY_READ, &hKey) == ERROR_SUCCESS)
        {
            wchar_t buf[64] = {};
            DWORD bufSize = sizeof (buf);
            DWORD type    = REG_SZ;

            if (RegQueryValueExW (hKey, L"BundleStatus", nullptr, &type,
                                  reinterpret_cast<LPBYTE> (buf), &bufSize) == ERROR_SUCCESS)
            {
                RegCloseKey (hKey);
                return juce::String (buf);
            }

            RegCloseKey (hKey);
        }
    #endif

        return {};
    }

private:
    friend struct BundleLicenseCheckerTest;   // Shared/tests/licence_sim

    // Accept if validated within 8 days (7-day grace + 1-day buffer)
    static constexpr juce::int64 BUNDLE_GRACE_MS    =  8LL * 24 * 60 * 60 * 1000;
    static constexpr juce::int64 PERPETUAL_GRACE_MS = 90LL * 24 * 60 * 60 * 1000;

    // A validation stamp a few minutes ahead of the clock is an NTP
    // correction, not a forgery — see withinGrace().
    static constexpr juce::int64 CLOCK_SKEW_SLACK_MS = 5LL * 60 * 1000;

    // A signed stamp ahead of the local clock by up to this much is a slow PC
    // (or a dual-boot RTC offset, <= 14 h) - not a clock wound back.
    static constexpr juce::int64 SIGNED_CLOCK_BEHIND_MAX_MS = 24LL * 60 * 60 * 1000;

    // Everything both public checks need out of ONE parse. Two copies of this
    // parse would eventually drift, and a drifted copy is a free licence.
    struct LicenseState
    {
        bool         valid          = false;  // file exists, parsed, is ours
        bool         bundle         = false;  // licensed="1" — ALL ACCESS
        juce::String products;                // comma-separated canonical ids
        juce::int64  lastValidation = 0;      // ms since epoch, 0 when absent
        juce::int64  passEndsAt     = 0;      // signed `exp`: the pass ends here (0 = no end)
    };

    // The pass, live right now: claimed, inside its 8-day window from the last
    // server answer, and not past the moment the server said it ends. `exp`
    // (1.12.2026) is what locks a subscription that ended or failed ON TIME
    // with the Center closed or the computer offline (Liran: "whoever did not
    // pay - everything closes until he pays"). Checked here, never in the
    // parse: the parse is cached per file version and the clock moves on.
    static bool passEnded (const LicenseState& state)
    {
        return state.bundle && state.passEndsAt > 0
            && juce::Time::currentTimeMillis() >= state.passEndsAt;
    }

    static bool passLive (const LicenseState& state)
    {
        return state.bundle && ! passEnded (state) && withinGrace (state, BUNDLE_GRACE_MS);
    }

    // Starts the Plugins Center in the tray (or tells the running one) to ask
    // roneaudio.com now: "--tray --refresh" (RonePluginsCenter/Source/Main.cpp).
    // A Center from 2.1.57 asks without showing anything; an older one that is
    // already running comes to the front, and the focus makes it ask - which is
    // what opens a customer who has paid within seconds. It happens once: the
    // answer either moves `exp` on or drops the pass, and then nothing here has
    // ended any more. At most once every 15 minutes per plugin module, off the
    // calling thread. Nothing happens when the Center is not installed.
    static void wakeCenterToCheck()
    {
        static std::atomic<juce::int64> lastWake { 0 };
        const auto now = juce::Time::currentTimeMillis();
        auto last = lastWake.load();
        if (now - last < 15LL * 60 * 1000 || ! lastWake.compare_exchange_strong (last, now))
            return;

        juce::Thread::launch ([]
        {
           #if JUCE_WINDOWS
            juce::File center;
            const auto location = juce::WindowsRegistry::getValue (
                "HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\{A1B2C3D4-E5F6-7890-ABCD-EF1234567890}_is1\\InstallLocation",
                {}, juce::WindowsRegistry::WoW64_64bit);
            if (location.isNotEmpty())
                center = juce::File (location).getChildFile ("RONE Plugins Center.exe");
            if (! center.existsAsFile())
                center = juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory)
                             .getChildFile ("RONE Plugins").getChildFile ("RONE Plugins Center.exe");
            if (center.existsAsFile())
                center.startAsProcess ("--tray --refresh");
           #elif JUCE_MAC
            juce::File app ("/Applications/RONE Plugins Center.app");
            if (! app.exists())
                app = juce::File ("/Applications/RONE Plugins/RONE Plugins Center.app");
            if (app.exists())
            {
                // Not -g: macOS hands the arguments only to a fresh launch, so a
                // running Center learns of it by being brought forward (its
                // window coming to the front makes it ask the server).
                juce::ChildProcess open;
                open.start (juce::StringArray { "/usr/bin/open", "-a", app.getFullPathName(),
                                                "--args", "--tray", "--refresh" }, 0);
                open.waitForProcessToFinish (5000);
            }
           #endif
        });
    }

    // ---- Signed entitlements (Center 2.0) ----------------------------------
    // The Center writes the server's signed copy (ent= / sig=) beside the plain
    // attributes. When it is there it is the ONLY truth: a signature that does
    // not verify means the file was edited, and the file then claims nothing.
    // Without it the plain attributes still count - until signed licences are
    // required (RemoteLicenseGate::signedLicencesRequired), after which a file
    // without a valid signature claims nothing either. The verdict is cached
    // per file version (size + modification time): verifying costs ~2 ms.
    static LicenseState readLicenseState()
    {
        const auto file = getLicenseFile();
        const bool required = RemoteLicenseGate::signedLicencesRequired();
        const auto stamp = file.existsAsFile()
                             ? juce::String (file.getLastModificationTime().toMilliseconds()) + ":" + juce::String (file.getSize())
                                 + (required ? ":req" : "")
                             : juce::String();

        static juce::CriticalSection cacheLock;
        static juce::String cachedStamp;
        static LicenseState cached;
        {
            const juce::ScopedLock sl (cacheLock);
            if (stamp.isNotEmpty() && stamp == cachedStamp)
                return cached;
        }

        auto state = parseLicenseFile (file, required);

        const juce::ScopedLock sl (cacheLock);
        cachedStamp = stamp;
        cached = state;
        return state;
    }

    static LicenseState parseLicenseFile (const juce::File& file, bool signedRequired,
                                          const unsigned char* publicKey = RoneEntitlement::kPublicKey)
    {
        LicenseState state;

        DBG ("BundleLicenseChecker: checking file -> " + file.getFullPathName());

        if (! file.existsAsFile())
        {
            DBG ("BundleLicenseChecker: file does NOT exist");
            return state;
        }

        DBG ("BundleLicenseChecker: file EXISTS, size = " + juce::String (file.getSize()) + " bytes");

        auto xml = juce::parseXML (file);
        if (xml == nullptr)
        {
            // Fail closed: an unparseable file is not proof of a license. A
            // corrupted file self-heals on the next Center validation, which
            // rewrites it; treating garbage as LICENSED means any hand-made
            // file unlocks the bundle.
            DBG ("BundleLicenseChecker: XML parse returned nullptr — NOT licensed");
            return state;
        }

        DBG ("BundleLicenseChecker: XML tag = " + xml->getTagName());

        if (xml->getTagName() != "RoneBundleLicense")
        {
            DBG ("BundleLicenseChecker: unexpected tag name — NOT licensed");
            return state;
        }

        // Check licensed attribute — accept "1", "true", "yes"
        bool licensed = xml->getBoolAttribute ("licensed", false);
        DBG ("BundleLicenseChecker: licensed attribute = " + juce::String (licensed ? "true" : "false"));

        if (! licensed)
        {
            // Double-check: maybe the attribute value is "1" stored as string
            auto licensedStr = xml->getStringAttribute ("licensed", "");
            DBG ("BundleLicenseChecker: licensed raw string = '" + licensedStr + "'");
            if (licensedStr == "1" || licensedStr.equalsIgnoreCase ("true") || licensedStr.equalsIgnoreCase ("yes"))
                licensed = true;
        }

        const auto ent = xml->getStringAttribute ("ent");
        const auto sig = xml->getStringAttribute ("sig");

        if (ent.isNotEmpty() || sig.isNotEmpty())
        {
            const auto signedState = RoneEntitlement::read (ent, sig, publicKey);
            if (! signedState)
            {
                DBG ("BundleLicenseChecker: signed entitlement does NOT verify — NOT licensed");
                return state;   // edited: claims nothing
            }

            // The payload names the machine the Center signed in on. A file
            // copied to another computer still verifies, and it still counts:
            // this only notes (at most once a month per computer, no ids in
            // it) that the name is not this computer's, so the fleet shows how
            // often a genuine owner's DAW disagrees with his Center before
            // anything is ever enforced (audit R014, docs/LICENCE-CUTOVER.md).
            if (isOtherMachine (signedState->machine, RoneEntitlement::localMachineIds()))
                RemoteLicenseGate::observeOnce ("LICENCE_MACHINE_MISMATCH",
                                                "A signed licence names another computer than this host's",
                                                "host=" + RemoteLicenseGate::hostName()
                                                  + "; local ids=" + juce::String (RoneEntitlement::localMachineIds().size()));

            state.valid          = true;
            state.bundle         = signedState->pass;
            state.passEndsAt     = signedState->passEndsAt;
            state.products       = signedState->owned.joinIntoString (",");
            // Signed: no endless grace by editing a number. The stamp is the
            // server's clock, so on a PC running slow it lands in the local
            // future - a signed stamp cannot be forged, so that only means the
            // clock is behind: up to a day, count it from now instead of
            // failing closed. Further ahead than that is a clock wound back, and
            // withinGrace() still fails it closed.
            const auto nowMs = juce::Time::currentTimeMillis();
            const auto iat   = signedState->issuedAt;
            state.lastValidation = (iat > nowMs && iat - nowMs <= SIGNED_CLOCK_BEHIND_MAX_MS) ? nowMs : iat;

            // A Lemon Squeezy serial is not part of the account and is never
            // signed; until signed licences are required it still counts.
            if (! signedRequired && ! state.bundle && xml->getBoolAttribute ("serialLicensed", false))
            {
                const auto serialStamp = xml->getStringAttribute ("lastValidationTime", "0").getLargeIntValue();
                LicenseState serial;
                serial.valid = true;
                serial.lastValidation = serialStamp;
                if (withinGrace (serial, BUNDLE_GRACE_MS))
                {
                    state.bundle = true;
                    state.passEndsAt = 0;
                    state.lastValidation = juce::jmax (state.lastValidation, serialStamp);
                }
            }

            DBG ("BundleLicenseChecker: signed entitlement OK, products = '" + state.products + "'");
            return state;
        }

        if (signedRequired)
        {
            DBG ("BundleLicenseChecker: no signed entitlement and one is required — NOT licensed");
            return state;
        }

        state.valid          = true;
        state.bundle         = licensed;
        state.products       = xml->getStringAttribute ("products");
        state.lastValidation = xml->getStringAttribute ("lastValidationTime", "0").getLargeIntValue();

        DBG ("BundleLicenseChecker: products = '" + state.products + "'");

        return state;
    }

    // A machine id is signed, and this computer has one, and they differ.
    // An unknown on either side is not a difference.
    static bool isOtherMachine (const juce::String& signedMachine, const juce::StringArray& localIds)
    {
        return signedMachine.trim().isNotEmpty() && ! localIds.isEmpty()
            && ! localIds.contains (signedMachine.trim(), true);
    }

    // Whole-token, case-insensitive compare. A substring match here would be
    // a licence give-away: products="RoneStutter" must not unlock "RoneStut",
    // and a plugin called "RoneStuckerX" must not ride in on "RoneStucker".
    static bool ownsProduct (const juce::String& products, const juce::String& productId)
    {
        const auto wanted = productId.trim();

        if (wanted.isEmpty() || products.isEmpty())
            return false;

        juce::StringArray owned;
        owned.addTokens (products, ",", "");
        owned.trim();                 // tolerate "a, b , c"
        owned.removeEmptyStrings();

        const bool found = owned.contains (wanted, true);

        DBG ("BundleLicenseChecker: product '" + wanted + "' in '" + products + "' -> "
             + juce::String (found ? "OWNED" : "not owned"));

        return found;
    }

    // The one grace test, so the two windows cannot drift apart.
    static bool withinGrace (const LicenseState& state, juce::int64 graceMs)
    {
        const auto now = juce::Time::currentTimeMillis();

        // Absent, zero or negative means no validation ever happened. A stamp
        // in the future means the clock moved — or a hand-written file is
        // buying itself an endless grace. Neither is evidence of a licence,
        // so both fail closed. The few minutes of slack keep an NTP
        // correction landing just after a validation from locking an owner
        // out. (Checked before the subtraction so a nonsense stamp cannot
        // overflow it.)
        if (state.lastValidation <= 0 || state.lastValidation > now + CLOCK_SKEW_SLACK_MS)
        {
            DBG ("BundleLicenseChecker: lastValidationTime = " + juce::String (state.lastValidation)
                 + " is not a past validation — NOT licensed");
            return false;
        }

        const auto elapsed = now - state.lastValidation;

        DBG ("BundleLicenseChecker: lastValidationTime = " + juce::String (state.lastValidation)
             + ", now = " + juce::String (now)
             + ", elapsed = " + juce::String (elapsed) + " ms"
             + ", grace = " + juce::String (graceMs / (1000 * 60 * 60 * 24)) + " days");

        if (elapsed >= graceMs)
        {
            DBG ("BundleLicenseChecker: EXPIRED — elapsed "
                 + juce::String (elapsed / (1000 * 60 * 60 * 24)) + " days");
            return false;
        }

        DBG ("BundleLicenseChecker: LICENSED — all checks passed!");
        return true;
    }

    BundleLicenseChecker() = delete; // static-only class
};
