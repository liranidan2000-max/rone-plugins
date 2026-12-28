#pragma once

#include <JuceHeader.h>
#include "LicenceFolder.h"

#if JUCE_WINDOWS
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#else
 #include <cerrno>
 #include <cstdio>
 #include <sys/stat.h>
 #include <unistd.h>
#endif

#include <optional>
#include <utility>

// ============================================================================
// BundleLicenseFile — the ONE read-modify-write path to BundleLicense.xml
//
// Two things inside the Center claim that file. LicenseHandler puts a Lemon
// Squeezy bundle serial in it — that is how everyone who bought before
// accounts existed is still unlocked. AccountClient puts a roneaudio.com
// account in it: the ALL ACCESS pass, and the plugins bought outright as
// one-off LIFETIME licences.
//
// Both used to compose the whole document out of their own fields, so
// whichever wrote last erased the other. A pre-accounts customer who later
// bought one lifetime plugin lost his serial or his plugin on every
// re-validation, and a failed Lemon Squeezy check deleted the file outright —
// revoking a perpetual licence that had nothing to do with it and cannot
// expire. Those were lockouts of people who had paid.
//
// So neither of them writes a document any more. Each hands over ONLY the
// attributes it owns, and everything else is carried across from what is
// already on disk:
//
//     LicenseHandler   serialLicensed, licenseKey, instanceId, customerName
//     AccountClient    accountLicensed, products
//
// `licensed` and `lastValidationTime` belong to NEITHER of them. They are
// derived here, because they are what every already-shipped plugin build
// reads and neither writer knows the whole truth on its own:
//
//     licensed           = serialLicensed OR accountLicensed
//     lastValidationTime = the newest stamp either side has ever earned
//
// `licensed` therefore keeps meaning "ALL ACCESS is active, or a genuine
// legacy serial is". Owning a plugin outright must NEVER flip it: the builds
// already sitting in people's DAWs read that one attribute and nothing else,
// so a lifetime-only customer who saw licensed="1" would be handed the whole
// catalogue. That is why `products` is a separate attribute and why nothing
// in here ever folds it into `licensed`.
//
// One stamp, two clocks — a deliberate trade. Whichever side validated most
// recently sets `lastValidationTime` for both, so a live account can carry a
// serial's 8-day window (and vice versa) a little further than that side
// earned on its own. The alternative — letting the older stamp win — locks a
// paying customer out the moment one of the two servers is unreachable, which
// is the failure mode this file exists to end. The stamp only ever moves
// forward for that reason.
//
// A FILE THAT CANNOT BE READ IS NOT AN EMPTY FILE (27.12.2026). A virus scan, a
// backup or a sync tool holds a file for a moment now and then. That used to
// read as "nothing claimed", and the next write put it on disk: the other
// side's claim was gone, or the whole file was deleted. So a change first waits
// here (detail::Pending), and goes out only on top of a file that was really
// read, or is really not there. If neither is so, the file stays untouched and
// the change is tried again: flushPending(), once a minute and at quit. A
// sign-out that is still waiting when the Center ends leaves a marker file.
//
// A FOLDER THAT REFUSES (Mac, 28.12.2026, support 7244E74B) is not a moment that
// passes: it is put right first (LicenceFolder.h). Should even that fail, the
// licence is written to a second place RONE VST MANAGER reads (spareFile), and
// the account page says so instead of "your plugins are unlocked".
// ============================================================================
namespace BundleLicenseFile
{

/** Everything the file holds, both groups, already migrated out of the older
    single-writer shapes. */
struct Contents
{
    // ---- LicenseHandler's group: a Lemon Squeezy bundle serial -------------
    bool         serialLicensed = false;
    juce::String licenseKey;
    juce::String instanceId;
    juce::String customerName;

    // ---- AccountClient's group: the roneaudio.com account ------------------
    bool         accountLicensed = false;   // the ALL ACCESS pass is active
    juce::String products;                  // comma-separated canonical ids

    // The same account claim, signed by roneaudio.com (Center 2.0): base64 JSON
    // + base64 Ed25519 signature. Plugins built with Shared/RoneEntitlement.h
    // trust this copy and not the plain attributes above, which a text editor
    // can change. Empty until the server signs (ENTITLEMENT_SIGNING_KEY).
    juce::String entitlement;
    juce::String entitlementSig;

    // ---- Derived, owned by neither ----------------------------------------
    // The newest moment either server said yes. Every plugin's offline grace
    // is measured from it (8 days for the pass, 90 for a plugin bought
    // outright), so it may only ever move forward.
    juce::int64  lastValidationTime = 0;

    /** What every shipped plugin build reads. True for an active pass or a
        genuine serial — never for a plugin owned outright. */
    bool isBundleLicensed() const noexcept   { return serialLicensed || accountLicensed; }

    /** False when the file would claim nothing at all. That is the only case
        in which it may be deleted: its absence is what the plugins read as
        "not licensed", and deleting it while a claim survives is how a paid
        licence used to disappear. */
    bool holdsSomething() const noexcept
    {
        return isBundleLicensed() || products.isNotEmpty();
    }
};

inline juce::File getFile()
{
   #ifdef RONE_LICENCE_FILE_FOR_TESTS   // tests/licence_file only: never the real licence
    return RONE_LICENCE_FILE_FOR_TESTS;
   #else
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("RonePlugins")
               .getChildFile ("BundleLicense.xml");
   #endif
}

/** Mac: where RONE VST MANAGER (every version) looks when the file above is not
    there. Written only while the real place refuses, gone as soon as it takes the
    file again or somebody signs out. Elsewhere: no such file. */
inline juce::File spareFile()
{
   #if JUCE_MAC
    #ifdef RONE_LICENCE_FILE_FOR_TESTS
    return getFile().getParentDirectory().getSiblingFile ("rone-licence-spare-test").getChildFile ("BundleLicense.xml");
    #else
    return juce::File ("~/Library/Application Support/RonePlugins/BundleLicense.xml");
    #endif
   #else
    return {};
   #endif
}

namespace detail
{
    /** The two writers answer on different threads — LicenseHandler on the
        message thread, AccountClient on its network thread — and a
        read-modify-write is only safe if they take turns. */
    inline juce::CriticalSection& fileLock()
    {
        static juce::CriticalSection cs;
        return cs;
    }

    /** The registry value mirrors the PASS and nothing else: anything reading
        it reads it as "the bundle is active", so a lifetime-only account must
        never leave an "active" behind. */
    inline void mirrorToRegistry (bool bundleActive)
    {
       #if JUCE_WINDOWS && ! defined (RONE_LICENCE_FILE_FOR_TESTS)
        HKEY hKey = nullptr;

        if (! bundleActive)
        {
            if (RegOpenKeyExW (HKEY_CURRENT_USER, L"Software\\RONE\\License", 0, KEY_SET_VALUE, &hKey)
                == ERROR_SUCCESS)
            {
                RegDeleteValueW (hKey, L"BundleStatus");
                RegCloseKey (hKey);
            }
            return;
        }

        DWORD disposition = 0;
        if (RegCreateKeyExW (HKEY_CURRENT_USER, L"Software\\RONE\\License", 0, nullptr,
                             REG_OPTION_NON_VOLATILE, KEY_WRITE, nullptr, &hKey, &disposition)
            == ERROR_SUCCESS)
        {
            // sizeof, not wcslen: the array carries its own terminator and this
            // header must not depend on <cwchar> reaching it.
            static const wchar_t value[] = L"active";
            RegSetValueExW (hKey, L"BundleStatus", 0, REG_SZ,
                            reinterpret_cast<const BYTE*> (value),
                            (DWORD) sizeof (value));
            RegCloseKey (hKey);
        }
       #else
        juce::ignoreUnused (bundleActive);
       #endif
    }

    enum class Found
    {
        read,     // the whole file, and it is ours
        absent,   // there is positively no file
        broken,   // the whole file was read and it is not a licence
        held      // there is a file and it could not be read: says NOTHING about its claims
    };

    /** Only "no such file" is an absent file. File::existsAsFile() also answers
        false when the system would not say. */
    inline bool isPositivelyAbsent (const juce::File& file)
    {
       #if JUCE_WINDOWS
        if (GetFileAttributesW (file.getFullPathName().toWideCharPointer()) != INVALID_FILE_ATTRIBUTES)
            return false;
        const auto error = GetLastError();
        return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
       #else
        struct stat info;
        return stat (file.getFullPathName().toRawUTF8(), &info) != 0 && (errno == ENOENT || errno == ENOTDIR);
       #endif
    }

    inline Contents parse (const juce::XmlElement&);

    inline Found readOnce (Contents& c)
    {
        c = {};
        const auto file = getFile();

        if (isPositivelyAbsent (file))
            return Found::absent;

        juce::MemoryBlock data;
        {
            juce::FileInputStream in (file);
            if (in.failedToOpen())
                return Found::held;

            const auto size = in.getTotalLength();
            in.readIntoMemoryBlock (data);
            if (in.getStatus().failed() || (juce::int64) data.getSize() != size)
                return Found::held;
        }

        const auto xml = juce::parseXML (data.toString());
        if (xml == nullptr || xml->getTagName() != "RoneBundleLicense")
            return Found::broken;

        c = parse (*xml);
        return Found::read;
    }

    /** The last contents this process read or wrote. */
    inline std::optional<Contents>& lastKnown()
    {
        static std::optional<Contents> c;
        return c;
    }

   #ifndef RONE_LICENCE_RETRY_WAIT
    #define RONE_LICENCE_RETRY_WAIT() juce::Thread::sleep (20)
   #endif

    /** Caller holds fileLock(). Anything but a good read is asked again for a
        moment (80 ms at most): most holds are over by then. */
    inline Found readLocked (Contents& c)
    {
        auto found = readOnce (c);

        // A computer that never had a licence has no file: one more look is enough.
        const int tries = found == Found::absent && ! lastKnown().has_value() ? 1 : 4;

        for (int i = 0; i < tries && found != Found::read; ++i)
        {
            RONE_LICENCE_RETRY_WAIT();
           #if ! JUCE_WINDOWS
            // Here a file does not get held, it gets the wrong permissions. If it
            // is ours, that is put right and every claim in it is kept.
            if (found == Found::held)
                chmod (getFile().getFullPathName().toRawUTF8(), S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
           #endif
            found = readOnce (c);
        }

        if (found == Found::read)
            lastKnown() = c;

        return found;
    }

    inline Contents parse (const juce::XmlElement& element)
    {
        Contents c;
        const auto* xml = &element;

        c.licenseKey         = xml->getStringAttribute ("licenseKey",   "");
        c.instanceId         = xml->getStringAttribute ("instanceId",   "");
        c.customerName       = xml->getStringAttribute ("customerName", "");
        c.products           = xml->getStringAttribute ("products",     "");
        c.lastValidationTime = xml->getStringAttribute ("lastValidationTime", "0").getLargeIntValue();
        c.entitlement        = xml->getStringAttribute ("ent", "");
        c.entitlementSig     = xml->getStringAttribute ("sig", "");

        if (xml->hasAttribute ("serialLicensed") || xml->hasAttribute ("accountLicensed"))
        {
            c.serialLicensed  = xml->getBoolAttribute ("serialLicensed",  false);
            c.accountLicensed = xml->getBoolAttribute ("accountLicensed", false);
            return c;
        }

        // A file from a Center that still had a single writer. It carries one
        // merged `licensed` and no idea whose it was, so read it off the shape
        // the writer left behind: the account path stamped "account:<email>"
        // where a serial belongs, and only ever wrote the file when it held
        // something. Guessing wrong here would sign the customer out, so both
        // branches keep the claim rather than dropping it.
        const bool legacyLicensed = xml->getBoolAttribute ("licensed", false);
        const bool looksLikeSerial = c.licenseKey.isNotEmpty()
                                       && ! c.licenseKey.startsWith ("account:");

        if (looksLikeSerial)
        {
            c.serialLicensed = legacyLicensed;
        }
        else
        {
            c.accountLicensed = legacyLicensed;

            // The account never owned these; they were shape-filler. Leaving
            // "account:<email>" in licenseKey would only confuse the serial
            // side, which now reads its own group.
            c.licenseKey.clear();
            c.instanceId.clear();
        }

        return c;
    }

    /** The new text takes the old one's place in one step. JUCE uses ReplaceFile on
        Windows, which moves the old file away first: met by a scanner in between,
        there was no licence file at all for a moment. */
    inline bool replaceFile (const juce::XmlElement& xml, const juce::File& file)
    {
       #if JUCE_WINDOWS
        const juce::TemporaryFile temp (file);
        {
            juce::FileOutputStream out (temp.getFile());
            if (! out.openedOk())
                return false;
            xml.writeTo (out, {});
            out.flush();
            if (out.getStatus().failed())
                return false;
        }

        const auto from = temp.getFile().getFullPathName(), to = file.getFullPathName();
        for (int i = 0; i < 5; ++i)
        {
            if (i > 0)
                juce::Thread::sleep (20);
            if (MoveFileExW (from.toWideCharPointer(), to.toWideCharPointer(),
                             MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
                return true;
        }

        // Older Windows refuses that while a plugin has the file open for reading.
        return temp.overwriteTargetFileWithTemporary();
       #else
        return xml.writeTo (file, {});
       #endif
    }

    /** The document as the plugins read it. */
    inline juce::XmlElement compose (const Contents&);

    inline void dropSpare()
    {
        if (const auto spare = spareFile(); spare != juce::File() && spare.existsAsFile())
            spare.deleteFile();
    }

    /** Caller holds fileLock(). Writes the merged document, or removes it when
        nothing is left to claim. False when the disk did not take it: the old
        file is then still there. */
    inline bool commitLocked (const Contents& c)
    {
        auto file = getFile();

        if (! c.holdsSomething())
        {
            dropSpare();
            if (! file.deleteFile())
                return false;

            lastKnown().reset();
            mirrorToRegistry (false);
            return true;
        }

        file.getParentDirectory().createDirectory();
        const auto xml = compose (c);
        if (! LicenceFolder::writeInto (file.getParentDirectory(), [&] { return replaceFile (xml, file); }))
            return false;

        dropSpare();
        lastKnown() = c;
        mirrorToRegistry (c.isBundleLicensed());
        return true;
    }

    inline juce::XmlElement compose (const Contents& c)
    {
        const bool bundle = c.isBundleLicensed();

        juce::XmlElement xml ("RoneBundleLicense");
        xml.setAttribute ("licensed",           bundle ? 1 : 0);
        xml.setAttribute ("products",           c.products);
        xml.setAttribute ("customerName",       c.customerName);
        xml.setAttribute ("lastValidationTime", juce::String (c.lastValidationTime));
        xml.setAttribute ("licenseKey",         c.licenseKey);
        xml.setAttribute ("instanceId",         c.instanceId);

        // Whose claim `licensed` came from. Plugins ignore these two; they
        // exist so that the next write by either side can leave the other's
        // claim exactly as it found it.
        xml.setAttribute ("serialLicensed",     c.serialLicensed  ? 1 : 0);
        xml.setAttribute ("accountLicensed",    c.accountLicensed ? 1 : 0);

        if (c.entitlement.isNotEmpty() && c.entitlementSig.isNotEmpty())
        {
            xml.setAttribute ("ent", c.entitlement);
            xml.setAttribute ("sig", c.entitlementSig);
        }

        return xml;
    }
}

/** Audit R170: the stamp the two writers keep is the newest of the stored one
    and the incoming one. A stamp from a clock that was once ahead stayed in the
    future forever, and every plugin fails a future stamp closed. A value more
    than five minutes ahead of now - stored or incoming - is not trusted: it
    counts as no validation at all (which the plugins already treat it as), so
    the next real answer from the server heals the file. A past stamp is never
    lowered, and nothing here moves a stamp forward. */
inline juce::int64 mergeValidationTime (juce::int64 stored, juce::int64 incoming,
                                        juce::int64 now = juce::Time::currentTimeMillis())
{
    constexpr juce::int64 slack = 5LL * 60 * 1000;
    if (stored > now + slack)   stored = 0;
    if (incoming > now + slack) incoming = 0;
    return juce::jmax (stored, incoming);
}

namespace detail
{
    struct SerialClaim
    {
        bool licensed = false;
        juce::String licenseKey, instanceId, customerName;
        std::optional<juce::int64> validatedAt;    // nothing: leave the stamp alone
    };

    struct AccountClaim
    {
        bool licensed = false;
        juce::String products, entitlement, entitlementSig;
        std::optional<juce::int64> validatedAt;
    };

    /** What the two sides want on disk and is not there yet. The newest wish of
        each side replaces its older one. */
    struct Pending
    {
        std::optional<SerialClaim>  serial;
        std::optional<AccountClaim> account;

        int          failedWrites = 0;
        juce::uint32 notBefore    = 0;   // flushPending() rests until then

        bool any() const noexcept    { return serial.has_value() || account.has_value(); }
        bool grants() const noexcept
        {
            return (serial.has_value() && serial->licensed)
                || (account.has_value() && (account->licensed || account->products.isNotEmpty()));
        }
    };

    inline Pending& pending()
    {
        static Pending p;
        return p;
    }

    /** A sign-out must outlive the Center: Account.xml is gone by then, so the
        next start would have no reason left to drop the account's claim. (A
        revoked serial needs no marker: the next start asks its server again.) */
    inline juce::File signOutMarker()    { return getFile().getSiblingFile ("BundleLicense.signed-out"); }

    inline bool& markerWasChecked()
    {
        static bool checked = false;
        return checked;
    }

    inline void pickUpSignOut()
    {
        if (std::exchange (markerWasChecked(), true))
            return;

        if (! pending().account.has_value() && signOutMarker().existsAsFile())
            pending().account = AccountClaim {};
    }

    /** Mac only: a file of another user (an installer that ran as root) that this
        one may not read. It would stay so forever, and the write used to replace
        it. It still does, but the old file is kept beside it. On Windows such a
        file could never be replaced, and a held one must not be moved. */
    inline juce::File setAsideLocked()
    {
       #if ! JUCE_WINDOWS
        const auto file = getFile();
        if (pending().grants()
            && access (file.getFullPathName().toRawUTF8(), R_OK) != 0 && errno == EACCES)
        {
            const auto aside = file.getSiblingFile ("BundleLicense.unreadable.xml").getNonexistentSibling();
            if (std::rename (file.getFullPathName().toRawUTF8(), aside.getFullPathName().toRawUTF8()) == 0)
                return aside;
        }
       #endif
        return {};
    }

    /** Caller holds fileLock(). The real place did not take the account's claim: a
        copy where VST MANAGER looks next. Only what the site signed: that copy cannot
        be typed in by hand, wherever it lies. */
    inline void writeSpareLocked()
    {
        const auto spare = spareFile();
        const auto& account = pending().account;
        if (spare == juce::File() || ! account.has_value())
            return;

        if (account->entitlement.isEmpty() || account->entitlementSig.isEmpty())
        {
            dropSpare();          // signed out
            return;
        }

        Contents c;
        c.accountLicensed    = account->licensed;
        c.products           = account->products;
        c.entitlement        = account->entitlement;
        c.entitlementSig     = account->entitlementSig;
        c.lastValidationTime = mergeValidationTime (0, account->validatedAt.value_or (0));
        spare.getParentDirectory().createDirectory();
        replaceFile (compose (c), spare);
    }

    /** Caller holds fileLock(). True when nothing is left waiting. */
    inline bool flushLocked()
    {
        pickUpSignOut();

        auto& p = pending();
        if (! p.any())
            return true;

        // Before the reading: a folder that is closed to us hides what is in it too.
        if (const auto folder = getFile().getParentDirectory(); ! LicenceFolder::looksWritable (folder))
            LicenceFolder::ensureWritable (folder);

        Contents c;
        const auto found = readLocked (c);

        juce::File aside;
        if (found == Found::held)
        {
            aside = setAsideLocked();
            if (aside == juce::File())
            {
                writeSpareLocked();
                return false;
            }
        }

        // Nothing to carry over from the file itself, but this process may still
        // know what was in it. A file that is simply gone is a file without claims -
        // unless it went in our own write that failed half way.
        if (found == Found::held || found == Found::broken
            || (found == Found::absent && p.failedWrites > 0))
            c = lastKnown().value_or (Contents{});

        if (p.serial.has_value())
        {
            c.serialLicensed = p.serial->licensed;
            c.licenseKey     = p.serial->licenseKey;
            c.instanceId     = p.serial->instanceId;
            c.customerName   = p.serial->customerName;
            if (p.serial->validatedAt.has_value())
                c.lastValidationTime = mergeValidationTime (c.lastValidationTime, *p.serial->validatedAt);
        }

        if (p.account.has_value())
        {
            c.accountLicensed = p.account->licensed;
            c.products        = p.account->products;
            // Kept exactly as the server signed it: the plugins measure their grace from
            // the time inside it, so an offline Center rewriting the file changes nothing.
            c.entitlement     = p.account->entitlement;
            c.entitlementSig  = p.account->entitlementSig;
            if (p.account->validatedAt.has_value())
                c.lastValidationTime = mergeValidationTime (c.lastValidationTime, *p.account->validatedAt);
        }

        if (! commitLocked (c))
        {
            if (aside != juce::File())
                aside.moveFileTo (getFile());
            writeSpareLocked();

            // A refused write blocks for half a second: again in 1, 2, 4 ... 32 minutes.
            // Somebody who signed out is not kept waiting: every minute.
            const bool clears = (p.serial.has_value()  && ! p.serial->licensed)
                             || (p.account.has_value() && ! p.account->licensed && p.account->products.isEmpty());
            const int doublings = clears ? 0 : juce::jmin (p.failedWrites, 5);
            ++p.failedWrites;
            p.notBefore = juce::Time::getMillisecondCounter()
                            + (juce::uint32) (60 * 1000 * (1 << doublings));
            return false;
        }

        if (p.account.has_value())
            signOutMarker().deleteFile();

        p = {};
        return true;
    }
}

/** Tries again what a held file kept from being written. Costs nothing when
    nothing is waiting. MainComponent calls it once a minute and at quit
    (`atQuit`: now, however often it was refused). */
inline bool flushPending (bool atQuit = false)
{
    const juce::ScopedLock sl (detail::fileLock());

    const auto& p = detail::pending();
    if (! atQuit && p.any() && p.failedWrites > 0
        && (juce::int32) (juce::Time::getMillisecondCounter() - p.notBefore) < 0)
        return false;

    return detail::flushLocked();
}

/** Somebody is signed in and the licence is still not where the plugins look (a
    claim that reached the disk no longer waits). Mac only: on Windows a refusal is
    a file somebody holds for a moment, and it is written a minute later. */
inline bool licenceNotSaved()
{
   #if JUCE_WINDOWS
    return false;
   #else
    const juce::ScopedLock sl (detail::fileLock());
    return detail::pending().grants();
   #endif
}

/** The whole file, for a caller that wants to read back its own group.
    `couldNotRead`: there is a file and it would not open, so an empty answer
    means "ask again", not "no licence". */
inline Contents load (bool* couldNotRead = nullptr)
{
    const juce::ScopedLock sl (detail::fileLock());
    detail::flushLocked();   // a sign-out the last session could not write

    Contents c;
    const auto found = detail::readLocked (c);
    if (couldNotRead != nullptr)
        *couldNotRead = found == detail::Found::held;
    return c;
}

/** LicenseHandler's group. `validatedAt` is the last time Lemon Squeezy said
    yes — never the moment of writing. */
inline void writeSerial (bool licensed,
                         const juce::String& licenseKey,
                         const juce::String& instanceId,
                         const juce::String& customerName,
                         juce::int64 validatedAt)
{
    const juce::ScopedLock sl (detail::fileLock());
    detail::pending().serial = detail::SerialClaim { licensed, licenseKey, instanceId, customerName, validatedAt };
    detail::flushLocked();
}

/** Drops the serial and everything that describes it, and NOTHING else. A
    revoked or deactivated serial says nothing about a plugin the same person
    bought outright. */
inline void clearSerial()
{
    const juce::ScopedLock sl (detail::fileLock());
    detail::pending().serial = detail::SerialClaim {};
    detail::flushLocked();
}

/** AccountClient's group. `validatedAt` is the last time roneaudio.com
    answered — never the moment of writing, or an offline launch would restart
    every plugin's grace clock and a refund could never be enforced. */
inline void writeAccount (bool licensed,
                          const juce::String& products,
                          juce::int64 validatedAt,
                          const juce::String& entitlement = {},
                          const juce::String& entitlementSig = {})
{
    const juce::ScopedLock sl (detail::fileLock());
    detail::signOutMarker().deleteFile();   // somebody is signed in: an older sign-out is over
    detail::pending().account = detail::AccountClaim { licensed, products, entitlement, entitlementSig, validatedAt };
    detail::flushLocked();
}

/** Signing out drops the account and its plugins, and NOTHING else. A legacy
    serial on the same machine was never part of the account. */
inline void clearAccount()
{
    const juce::ScopedLock sl (detail::fileLock());
    detail::pending().account = detail::AccountClaim {};
    if (! detail::flushLocked())
        detail::signOutMarker().replaceWithText ("signed out");
}

}
