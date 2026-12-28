#include "AccountClient.h"
#include <cstring>

// Brings the guarded <windows.h> with it; the registry mirror this file used
// to own now lives there, next to the file it describes.
#include "BundleLicenseFile.h"
#include "DawDetector.h"
#include "../../Shared/RemoteLicenseGate.h"   // signedLicencesRequired() (R004 Stage 1c)
#include "../../Shared/RoneEntitlement.h"     // verifies the signed copy this computer holds

#ifndef RONE_API_BASE
 #define RONE_API_BASE "https://roneaudio.com/api/v1"
#endif

// ============================================================================
// Construction
// ============================================================================

AccountClient::AccountClient() = default;

AccountClient::~AccountClient()
{
    stopTimer();

    // Answers still on their way must not land in a destroyed client: callbacks
    // are dropped from here on, and the network threads (sign-in, Google, the
    // refresh) get a moment to finish - they all touch this object's state.
    alive->store (false);
    googleCancel = true;
    for (int waited = 0; inFlight.load() > 0 && waited < 3000; waited += 20)
        juce::Thread::sleep (20);
}

// Runs fn on the message thread unless this client is gone by then.
void AccountClient::postToMessageThread (std::function<void()> fn)
{
    juce::MessageManager::callAsync ([flag = alive, fn = std::move (fn)]
    {
        if (flag->load())
            fn();
    });
}

AccountClient::State AccountClient::getState() const
{
    const juce::ScopedLock sl (lock);
    return state;
}

bool AccountClient::hasStoredToken() const
{
    const juce::ScopedLock sl (lock);
    return token.isNotEmpty();
}

std::function<juce::var()> AccountClient::authorizedGet (const juce::String& path) const
{
    juce::String bearer;
    {
        const juce::ScopedLock sl (lock);
        bearer = token;
    }
    return [bearer, path]() -> juce::var
    {
        if (bearer.isEmpty())
            return {};
        juce::URL url (juce::String (RONE_API_BASE) + path);
        auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                           .withConnectionTimeoutMs (10000)
                           .withExtraHeaders ("Accept: application/json\r\nAuthorization: Bearer " + bearer);
        auto stream = url.createInputStream (options);
        if (stream == nullptr)
            return {};                                  // offline / unreachable
        auto parsed = juce::JSON::parse (stream->readEntireStreamAsString());
        return parsed.isObject() ? parsed : juce::var();
    };
}

std::function<juce::var()> AccountClient::authorizedPost (const juce::String& path, const juce::var& body) const
{
    juce::String bearer;
    {
        const juce::ScopedLock sl (lock);
        bearer = token;
    }
    const auto json = juce::JSON::toString (body, true);
    return [bearer, path, json]() -> juce::var
    {
        if (bearer.isEmpty())
            return {};
        auto url = juce::URL (juce::String (RONE_API_BASE) + path).withPOSTData (json);
        auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inPostData)
                           .withConnectionTimeoutMs (10000)
                           .withExtraHeaders ("Content-Type: application/json\r\nAccept: application/json\r\nAuthorization: Bearer " + bearer);
        auto stream = url.createInputStream (options);
        if (stream == nullptr)
            return {};                                  // offline / unreachable
        auto parsed = juce::JSON::parse (stream->readEntireStreamAsString());
        return parsed.isObject() ? parsed : juce::var();
    };
}

std::function<juce::var()> AccountClient::openPost (const juce::String& path, const juce::var& body, int timeoutMs) const
{
    juce::String bearer;
    {
        const juce::ScopedLock sl (lock);
        bearer = token;
    }
    const auto json = juce::JSON::toString (body, true);
    return [bearer, path, json, timeoutMs]() -> juce::var
    {
        juce::String headers ("Content-Type: application/json\r\nAccept: application/json");
        if (bearer.isNotEmpty())
            headers << "\r\nAuthorization: Bearer " << bearer;

        // WebInputStream itself (not createInputStream), so a 4xx answer's words still reach the page.
        juce::WebInputStream stream (juce::URL (juce::String (RONE_API_BASE) + path).withPOSTData (json), true);
        stream.withExtraHeaders (headers).withConnectionTimeout (timeoutMs);
        const bool connected = stream.connect (nullptr);
        const int status = stream.getStatusCode();

        juce::var parsed;
        if (status > 0)
            parsed = juce::JSON::parse (stream.readEntireStreamAsString());

        if (! parsed.isObject())
        {
            auto* o = new juce::DynamicObject();
            o->setProperty ("ok", false);
            if (! connected && status <= 0) o->setProperty ("offline", true);
            parsed = juce::var (o);
        }
        if (auto* o = parsed.getDynamicObject())
            o->setProperty ("status", status);
        return parsed;
    };
}

// ============================================================================
// The device token at rest (Center 2.0)
//
// Before 2.0 Account.xml held the token in plain text: copied to another
// machine it signed that machine in as this account. Windows: the token is
// sealed with DPAPI for this Windows user (CryptProtectData), so a copy of the
// file is useless elsewhere - and refresh now also sends the machine id, which
// the server checks. macOS: the file is readable by this user only (0600); the
// Keychain waits for code signing, since an unsigned app's Keychain entry asks
// the user for permission again after every update.
// ============================================================================
#if JUCE_WINDOWS
 #include <wincrypt.h>
 #pragma comment (lib, "crypt32.lib")

static const char* const kTokenEntropy = "RONE Plugins Center device token";

static juce::String sealToken (const juce::String& token)
{
    if (token.isEmpty())
        return {};
    const auto utf8 = token.toStdString();
    DATA_BLOB in { (DWORD) utf8.size(), (BYTE*) utf8.data() };
    DATA_BLOB entropy { (DWORD) std::strlen (kTokenEntropy), (BYTE*) kTokenEntropy };
    DATA_BLOB out {};
    if (! CryptProtectData (&in, L"RONE", &entropy, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out))
        return {};
    const auto sealed = juce::Base64::toBase64 (out.pbData, out.cbData);
    LocalFree (out.pbData);
    return sealed;
}

static juce::String openToken (const juce::String& sealed)
{
    juce::MemoryOutputStream raw;
    if (sealed.isEmpty() || ! juce::Base64::convertFromBase64 (raw, sealed))
        return {};
    DATA_BLOB in { (DWORD) raw.getDataSize(), (BYTE*) raw.getData() };
    DATA_BLOB entropy { (DWORD) std::strlen (kTokenEntropy), (BYTE*) kTokenEntropy };
    DATA_BLOB out {};
    if (! CryptUnprotectData (&in, nullptr, &entropy, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out))
        return {};
    const auto token = juce::String::fromUTF8 ((const char*) out.pbData, (int) out.cbData);
    LocalFree (out.pbData);
    return token;
}
#endif

// ============================================================================
// Files
// ============================================================================

juce::File AccountClient::getAccountFile() const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("RonePlugins")
               .getChildFile ("Account.xml");
}

void AccountClient::saveAccountFile()
{
    const juce::ScopedLock sl (lock);

    juce::XmlElement xml ("RoneAccount");
   #if JUCE_WINDOWS
    // Sealed for this Windows user. If sealing fails (it should not), the token
    // is kept in the clear rather than lost - losing it signs the user out.
    if (const auto sealed = sealToken (token); sealed.isNotEmpty())
        xml.setAttribute ("tokenSealed", sealed);
    else
        xml.setAttribute ("token", token);
   #else
    xml.setAttribute ("token",              token);
   #endif
    xml.setAttribute ("email",              state.email);
    xml.setAttribute ("name",               state.name);
    xml.setAttribute ("plan",               state.plan);
    xml.setAttribute ("licensed",           state.licensed);
    xml.setAttribute ("expiresAt",          juce::String (state.expiresAt));
    xml.setAttribute ("renewsAt",           juce::String (state.renewsAt));
    xml.setAttribute ("deviceLimit",        state.deviceLimit);
    xml.setAttribute ("ownedProducts",      state.ownedProducts.joinIntoString (","));
    xml.setAttribute ("passSource",         state.passSource);
    xml.setAttribute ("lastValidationTime", juce::String (lastValidationTime));
    xml.setAttribute ("ent",                signedEntitlement);
    xml.setAttribute ("sig",                signedEntitlementSig);

    auto file = getAccountFile();
    file.getParentDirectory().createDirectory();
    LicenceFolder::writeInto (file.getParentDirectory(), [&] { return xml.writeTo (file, {}); });
   #if JUCE_MAC || JUCE_LINUX
    std::system (("/bin/chmod 600 " + file.getFullPathName().quoted ('\'')).toRawUTF8());
   #endif
}

bool AccountClient::loadAccountFile()
{
    auto file = getAccountFile();
    if (! file.existsAsFile())
        return false;

    auto xml = juce::parseXML (file);
    if (xml == nullptr || xml->getTagName() != "RoneAccount")
        return false;

    const juce::ScopedLock sl (lock);
   #if JUCE_WINDOWS
    // A file from before 2.0 has the token in the clear: read it, and the next
    // save (the refresh right after start-up) seals it.
    token              = xml->hasAttribute ("tokenSealed") ? openToken (xml->getStringAttribute ("tokenSealed"))
                                                           : xml->getStringAttribute ("token");
   #else
    token              = xml->getStringAttribute ("token");
   #endif

    // Audit R125, stage 1 (observe only): a sealed token this Windows account
    // cannot open (the file came from another user or machine, or DPAPI failed)
    // leaves `licensed` and the owned plugins read from the file with
    // signedIn = false - exactly as in 2.1.3, so the Center's install buttons keep
    // working on the cached claim and nobody is locked out by a passing DPAPI
    // failure. It is only reported (CENTER_NOTE, MainComponent) so the field shows
    // how often it happens before anything stricter is decided. The files are
    // left alone; a fresh sign-in (or DEACTIVATE, then sign in) overwrites them.
   #if JUCE_WINDOWS
    //
    // Support #73 (4.11 - 23.11.2026): one computer said it three times for the same file, each time as a
    // new report. One sealed sign-in is told once (its hash in a small file beside Account.xml); a new one
    // that cannot be opened either is told again.
    if (const auto sealed = xml->getStringAttribute ("tokenSealed"); token.isEmpty() && sealed.isNotEmpty())
    {
        const auto told = file.getSiblingFile ("Account.sealed-note.txt");
        const auto mark = juce::String::toHexString (sealed.hashCode64());
        if (told.loadFileAsString().trim() != mark)
        {
            told.replaceWithText (mark);
            startupNote = "Account.xml holds a sealed sign-in this Windows account cannot open - the cached licence"
                          " is still used (start-up, audit R125 stage 1, observe only)";
        }
    }
   #endif

    state.email        = xml->getStringAttribute ("email");
    state.name         = xml->getStringAttribute ("name");
    state.plan         = xml->getStringAttribute ("plan", "none");
    state.licensed     = xml->getBoolAttribute   ("licensed", false);
    state.expiresAt    = xml->getStringAttribute ("expiresAt", "0").getLargeIntValue();
    state.renewsAt     = xml->getStringAttribute ("renewsAt",  "0").getLargeIntValue();
    state.deviceLimit  = xml->getIntAttribute    ("deviceLimit", 2);
    state.ownedProducts = juce::StringArray::fromTokens (xml->getStringAttribute ("ownedProducts"), ",", "");
    state.ownedProducts.trim();
    state.ownedProducts.removeEmptyStrings();
    // Cached so the page knows a gift pass before /app/refresh answers. A file
    // from before 1.5.1 has no such attribute: empty, until the server says.
    state.passSource   = xml->getStringAttribute ("passSource").trim();
    lastValidationTime = xml->getStringAttribute ("lastValidationTime", "0").getLargeIntValue();
    signedEntitlement    = xml->getStringAttribute ("ent");
    signedEntitlementSig = xml->getStringAttribute ("sig");
    state.signedIn     = token.isNotEmpty();

    return state.signedIn;
}

void AccountClient::clearAccountFile()
{
    getAccountFile().deleteFile();

    // A fresh State drops everything the server told us, passSource included,
    // so the next account on this machine starts with no gift to inherit.
    const juce::ScopedLock sl (lock);
    token = {};
    state = State{};
    signedEntitlement = {};
    signedEntitlementSig = {};
}

// ============================================================================
// BundleLicense.xml — the contract with every plugin
//
// Written through BundleLicenseFile, which merges these two attributes into
// whatever the Lemon Squeezy path has already claimed in the same file. This
// class must not compose the document: doing so used to wipe a pre-accounts
// customer's serial every time the account re-validated.
// ============================================================================

void AccountClient::clearLicenseFile()
{
    // The account's claim goes; a legacy serial on the same machine was never
    // part of it and stays. BundleLicenseFile removes the file only once
    // nothing is left, which is still what the plugins read as "not licensed".
    BundleLicenseFile::clearAccount();
}

void AccountClient::writeLicenseFile()
{
    bool licensed = false;
    juce::String products, ent, sig;
    juce::int64 validatedAt = 0;
    {
        const juce::ScopedLock sl (lock);
        licensed    = state.licensed;
        products    = state.ownedProducts.joinIntoString (",");
        validatedAt = lastValidationTime;
        ent         = signedEntitlement;
        sig         = signedEntitlementSig;
    }

    // `licensed` here is the ALL ACCESS pass and nothing else. Widening it to
    // cover a lifetime plugin would hand the whole bundle to anyone who bought
    // one, because every already-shipped build reads only that attribute — so
    // products travels beside it, never folded into it.
    //
    // `validatedAt` is the last time the SERVER said yes, never the moment of
    // writing: that stamp is the clock every plugin's offline grace runs on
    // (8 days for the pass, 90 for a plugin bought outright), and re-stamping
    // it on a launch that never reached the internet would leave a refunded
    // licence working forever.
    //
    // Nothing held? writeAccount() still runs, and BundleLicenseFile deletes
    // the file if the serial path has nothing in it either.
    BundleLicenseFile::writeAccount (licensed, products, validatedAt, ent, sig);
}

// ============================================================================
// Machine identity
// ============================================================================

juce::String AccountClient::getMachineId()
{
    auto raw = juce::SystemStats::getUniqueDeviceID();

    if (raw.isEmpty())
    {
        // Fall back to a random id kept beside the account file, so the same
        // computer keeps its device slot across reinstalls.
        auto idFile = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                          .getChildFile ("RonePlugins").getChildFile ("machine-id.txt");
        raw = idFile.existsAsFile() ? idFile.loadFileAsString().trim() : juce::String();

        if (raw.isEmpty())
        {
            raw = juce::Uuid().toDashedString();
            idFile.getParentDirectory().createDirectory();
            idFile.replaceWithText (raw);
        }
    }

    // Hashed: the server never needs the real hardware id, only something
    // stable and unique.
    return juce::SHA256 (("rone-device:" + raw).toUTF8()).toHexString();
}

juce::String AccountClient::getMachineName()
{
    auto name = juce::SystemStats::getComputerName();
    if (name.isEmpty()) name = "Unknown computer";
    return name + " (" + juce::SystemStats::getOperatingSystemName() + ")";
}

// ============================================================================
// HTTP
// ============================================================================

juce::var AccountClient::post (const juce::String& path, const juce::var& body,
                               const juce::String& bearer, int& statusCodeOut)
{
    statusCodeOut = 0;

    juce::URL url (juce::String (RONE_API_BASE) + path);
    url = url.withPOSTData (juce::JSON::toString (body));

    juce::String headers = "Content-Type: application/json\r\nAccept: application/json";
    if (bearer.isNotEmpty())
        headers += "\r\nAuthorization: Bearer " + bearer;

    juce::StringPairArray responseHeaders;
    auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inPostData)
                       .withConnectionTimeoutMs (15000)
                       .withExtraHeaders (headers)
                       .withResponseHeaders (&responseHeaders)
                       .withStatusCode (&statusCodeOut);

    auto stream = url.createInputStream (options);
    if (stream == nullptr)
        return {};                                  // offline / unreachable

    auto parsed = juce::JSON::parse (stream->readEntireStreamAsString());
    return parsed.isObject() ? parsed : juce::var();
}

juce::String AccountClient::getText (const juce::String& path, const juce::String& bearer, int& statusCodeOut)
{
    statusCodeOut = 0;
    juce::URL url (juce::String (RONE_API_BASE) + path);
    juce::String headers = "Accept: application/json";
    if (bearer.isNotEmpty())
        headers += "\r\nAuthorization: Bearer " + bearer;
    auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                       .withConnectionTimeoutMs (15000)
                       .withExtraHeaders (headers)
                       .withStatusCode (&statusCodeOut);
    auto stream = url.createInputStream (options);
    return stream != nullptr ? stream->readEntireStreamAsString() : juce::String();
}

void AccountClient::fetchDevChannelAsync (std::function<void (juce::String)> done)
{
    juce::String current;
    {
        const juce::ScopedLock sl (lock);
        current = token;
    }
    if (current.isEmpty())
    {
        postToMessageThread ([done] { done ({}); });
        return;
    }
    juce::Thread::launch ([this, current, done]
    {
        const InFlight scope (inFlight);
        int status = 0;
        auto body = getText ("/app/dev", current, status);
        if (status != 200) body.clear();          // 404 = not on the channel (every customer), anything else = no channel now
        postToMessageThread ([done, body] { done (body); });
    });
}

// ============================================================================
// Pending logouts (audit R126)
// ============================================================================

static juce::File pendingLogoutFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("RonePlugins").getChildFile ("pending-logout.xml");
}

static juce::CriticalSection& pendingLogoutLock()
{
    static juce::CriticalSection l;
    return l;
}

static juce::StringArray readPendingLogouts()
{
    juce::StringArray tokens;
    if (auto xml = juce::parseXML (pendingLogoutFile()))
        for (auto* t : xml->getChildWithTagNameIterator ("T"))
        {
           #if JUCE_WINDOWS
            const auto tok = openToken (t->getStringAttribute ("sealed"));
           #else
            const auto tok = t->getStringAttribute ("token");
           #endif
            if (tok.isNotEmpty())
                tokens.addIfNotAlreadyThere (tok);
        }
    return tokens;
}

static void writePendingLogouts (const juce::StringArray& tokens)
{
    const auto file = pendingLogoutFile();
    if (tokens.isEmpty())
    {
        file.deleteFile();
        return;
    }

    juce::XmlElement xml ("RonePendingLogout");
    for (const auto& tok : tokens)
    {
       #if JUCE_WINDOWS
        const auto sealed = sealToken (tok);
        if (sealed.isEmpty())
            continue;              // never in the clear on Windows; the slot is then released on the website
        xml.createNewChildElement ("T")->setAttribute ("sealed", sealed);
       #else
        xml.createNewChildElement ("T")->setAttribute ("token", tok);
       #endif
    }
    file.getParentDirectory().createDirectory();
    xml.writeTo (file, {});
   #if JUCE_MAC || JUCE_LINUX
    std::system (("/bin/chmod 600 " + file.getFullPathName().quoted ('\'')).toRawUTF8());
   #endif
}

static void forgetPendingLogout (const juce::String& oldToken)
{
    const juce::ScopedLock sl (pendingLogoutLock());
    auto tokens = readPendingLogouts();
    if (tokens.contains (oldToken))
    {
        tokens.removeString (oldToken);
        writePendingLogouts (tokens);
    }
}

void AccountClient::rememberPendingLogout (const juce::String& oldToken)
{
    if (oldToken.isEmpty())
        return;
    const juce::ScopedLock sl (pendingLogoutLock());
    auto tokens = readPendingLogouts();
    tokens.addIfNotAlreadyThere (oldToken);
    while (tokens.size() > 5)      // a handful is plenty; the oldest is the one most likely gone already
        tokens.remove (0);
    writePendingLogouts (tokens);
}

void AccountClient::retryPendingLogoutsAsync()
{
    {
        const juce::ScopedLock sl (pendingLogoutLock());
        if (! pendingLogoutFile().existsAsFile())
            return;
    }
    if (logoutRetrying.exchange (true))
        return;

    juce::Thread::launch ([this, flag = alive]
    {
        const InFlight scope (inFlight);

        juce::StringArray tokens;
        {
            const juce::ScopedLock sl (pendingLogoutLock());
            tokens = readPendingLogouts();
        }

        juce::String current;
        {
            const juce::ScopedLock sl (lock);
            current = token;
        }

        juce::StringArray done;
        for (const auto& tok : tokens)
        {
            if (tok == current)
            {
                done.add (tok);         // the token in use is never logged out - drop it from the list
                continue;
            }
            int status = 0;
            post ("/app/logout", juce::var (new juce::DynamicObject()), tok, status);
            // 2xx: released. 401: the server no longer knows it - nothing left to release.
            if ((status >= 200 && status < 300) || status == 401)
                done.add (tok);
            else if (status == 0)
                break;                   // offline: the rest waits for the next try as well
        }

        {
            const juce::ScopedLock sl (pendingLogoutLock());
            auto left = readPendingLogouts();
            for (const auto& d : done)
                left.removeString (d);
            writePendingLogouts (left);
        }
        if (flag->load())
            logoutRetrying = false;
    });
}

juce::String AccountClient::takeStartupNote()
{
    const juce::ScopedLock sl (lock);
    const auto note = startupNote;
    startupNote.clear();
    return note;
}

bool AccountClient::claimsLicenceWithoutSignedCopy() const
{
    const juce::ScopedLock sl (lock);
    return (state.licensed || ! state.ownedProducts.isEmpty())
        && (signedEntitlement.isEmpty() || signedEntitlementSig.isEmpty());
}

// ============================================================================
// State from a server response
// ============================================================================

void AccountClient::applyServerState (const juce::var& response)
{
    auto user  = response.getProperty ("user", juce::var());
    auto ent   = response.getProperty ("entitlements", juce::var());
    auto owned = ent.getProperty ("owned", juce::var());

    const juce::ScopedLock sl (lock);

    // What this computer held before the answer, for the R004 Stage 1c check below.
    const bool previousPass = state.licensed;
    const auto previousOwned = state.ownedProducts;
    state.signedIn    = true;
    state.email       = user.getProperty ("email", state.email).toString();
    state.name        = user.getProperty ("name", "").toString();
    state.licensed    = (bool) ent.getProperty ("licensed", false);
    state.plan        = ent.getProperty ("plan", "none").toString();
    state.expiresAt   = (juce::int64) (double) ent.getProperty ("expiresAt", 0.0);
    state.renewsAt    = (juce::int64) (double) ent.getProperty ("renewsAt", 0.0);
    passEndsAt        = (juce::int64) (double) ent.getProperty ("passEndsAt", 0.0);
    state.deviceLimit = (int) ent.getProperty ("deviceLimit", 2);

    // Read afresh on every answer, like `owned`: the server sends null when
    // there is no live pass (and for a giveaway trial), and a gift that ended
    // must stop reading as one. An older worker that sends nothing leaves it
    // empty, which is the pre-1.5.1 behaviour.
    const auto source = ent.getProperty ("passSource", juce::var());
    state.passSource  = source.isString() ? source.toString().trim() : juce::String();

    // Rebuilt from scratch every time: a refund that removes a product has to
    // remove it here too, and a server that says nothing about `owned` (an
    // older worker) must leave nobody holding a plugin.
    state.ownedProducts.clear();
    if (auto* ids = owned.getArray())
        for (const auto& id : *ids)
            state.ownedProducts.addIfNotAlreadyThere (id.toString().trim());
    state.ownedProducts.removeEmptyStrings();

    lastValidationTime = juce::Time::currentTimeMillis();

    // Replaced on every answer, like `owned`: a server that stopped signing must
    // not leave an old signed copy behind (its time would outlive a refund).
    const auto signedEnt = response.getProperty ("signedEntitlement", juce::var());
    const auto newEnt = signedEnt.getProperty ("payload", "").toString();
    const auto newSig = signedEnt.getProperty ("sig", "").toString();

    // Licence cut-over R004, Stage 1c (Shared/licence/docs/LICENCE-CUTOVER.md). Once only a
    // signed licence unlocks a plugin, an "ok" that arrives UNSIGNED (a signing
    // hiccup on the site) would replace the last signed copy with one no plugin
    // accepts, and lock a paying customer for nothing. So, while signed licences
    // are required, the previous signed copy stays - unless the answer took
    // something away (the pass ended, a plugin was refunded): then the old copy
    // would claim more than the server now says, and it goes like before.
    // Before the switch nothing changes: every answer replaces the copy.
    const bool unsignedAnswer = newEnt.isEmpty() || newSig.isEmpty();
    bool narrowed = previousPass && ! state.licensed;
    for (const auto& id : previousOwned)
        if (! state.ownedProducts.contains (id))
            narrowed = true;

    if (unsignedAnswer && ! narrowed && RemoteLicenseGate::signedLicencesRequired()
        && signedEntitlement.isNotEmpty() && signedEntitlementSig.isNotEmpty())
        return;   // keep the signed copy this computer already has

    signedEntitlement    = newEnt;
    signedEntitlementSig = newSig;
}

// R004 Stage 1c: while signed licences are required, a licence this computer
// claims but cannot prove (no signed copy, or one that does not verify) unlocks
// no plugin. Say so, without blocking anything: signing in again fetches a
// fresh signed copy. Empty when there is nothing to say. Caller holds `lock`.
juce::String AccountClient::signatureNoticeLocked() const
{
    if (! (state.licensed || ! state.ownedProducts.isEmpty()))
        return {};
    if (! RemoteLicenseGate::signedLicencesRequired())
        return {};
    if (RoneEntitlement::read (signedEntitlement, signedEntitlementSig).has_value())
        return {};
    return "Sign in again to keep your plugins unlocked on this computer.";
}

bool AccountClient::hasPaidLicence() const
{
    juce::String ent, sig;
    {
        const juce::ScopedLock sl (lock);
        ent = signedEntitlement;
        sig = signedEntitlementSig;
    }

    // Verified first; the claim is then read from the same signed bytes.
    if (! RoneEntitlement::read (ent, sig).has_value())
        return false;
    juce::MemoryOutputStream json;
    if (! juce::Base64::convertFromBase64 (json, ent.trim()))
        return false;
    // "vstm" (30.10): VST MANAGER opens - a purchase, a pass Liran gave, or a story
    // that tagged RONE. "paid" stays for the licences signed before that claim.
    const auto claims = juce::JSON::parse (json.toString());
    return (bool) claims.getProperty ("vstm", false) || (bool) claims.getProperty ("paid", false);
}

// Mac, support 7244E74B: the folder belongs to the administrator, and only the Mac's
// password opens it. Asked right after a sign-in and nowhere else. The window may stay open
// for as long as the person likes, so this thread holds nothing of this object: an answer
// that comes after the Center has quit is dropped.
void AccountClient::openLicenceFolderAsync()
{
    const auto folder = getAccountFile().getParentDirectory();
    if (! LicenceFolder::needsPassword (folder))
        return;

    juce::Thread::launch ([folder, flag = alive, this]
    {
        if (! LicenceFolder::openWithPassword (folder))
            return;

        juce::MessageManager::callAsync ([flag, this]
        {
            if (! flag->load() || ! getState().signedIn)
                return;
            saveAccountFile();
            BundleLicenseFile::flushPending (true);
            validateAsync ({});                 // and the line under the account says so
        });
    });
}

void AccountClient::notifyChanged()
{
    if (onStateChanged)
        postToMessageThread ([cb = onStateChanged] { cb(); });
}

// Someone who bought a plugin outright and holds no pass is not "unlicensed" —
// saying so would read like the sign-in failed. `lead` carries its own dash so
// both sign-in paths keep the wording they already had.
static const char* const licenceNotSavedMessage =
    "Signed in, but this Mac did not let the Center save your licence, so nothing is unlocked yet. "
    "Sign out, sign in again and type your Mac password when it asks, or write to us from Support.";

static juce::String signedInMessage (const AccountClient::State& s, const juce::String& lead)
{
    // The apps and plugins read a file. While it is not there nothing is unlocked, and
    // saying that it is sent a buyer round in circles for days (support 7244E74B).
    if (BundleLicenseFile::licenceNotSaved())
        return licenceNotSavedMessage;

    if (s.licensed)
        return lead + " all plugins unlocked";

    if (! s.ownedProducts.isEmpty())
        return lead + (s.ownedProducts.size() == 1 ? " your lifetime plugin is unlocked"
                                                   : " your lifetime plugins are unlocked");

    return "Signed in, but this account has no active pass";
}

// ============================================================================
// Sign in / out
// ============================================================================

juce::String AccountClient::getLastSignInError() const
{
    const juce::ScopedLock sl (lock);
    return lastSignInError;
}

// The answers that keep the sign-in on the code step (worker/_lib/device-code.js): the page shows its own words
// for them, so they are not written into the account's message line (that line is for a refusal).
static bool isCodeStep (const juce::String& error)
{
    return error == "code_required" || error == "code_wait" || error == "code_wrong" || error == "code_expired" || error == "code_locked" || error == "code_many";
}

void AccountClient::signIn (const juce::String& email, const juce::String& password, Callback cb, const juce::String& code)
{
    if (busy.exchange (true))
    {
        if (cb) cb (false, "A sign-in is already in progress");
        return;
    }

    juce::Thread::launch ([this, email, password, cb, code]
    {
        const InFlight scope (inFlight);
        auto* payload = new juce::DynamicObject();
        payload->setProperty ("email",       email.trim());
        payload->setProperty ("password",    password);
        payload->setProperty ("machineId",   getMachineId());
        payload->setProperty ("machineName", getMachineName());
        payload->setProperty ("platform",    juce::SystemStats::getOperatingSystemName());
        // This Center can show the code field, so the site may ask a new computer for the mailed code.
        payload->setProperty ("mailCode",    true);
        if (code.trim().isNotEmpty())
            payload->setProperty ("code",    code.trim());

        int status = 0;
        auto response = post ("/app/login", juce::var (payload), {}, status);

        bool success = false;
        juce::String message;
        juce::String error;

        if (! response.isObject())
        {
            message = "Cannot reach roneaudio.com. Check your internet connection.";
        }
        else if ((bool) response.getProperty ("ok", false))
        {
            {
                const juce::ScopedLock sl (lock);
                token = response.getProperty ("token", "").toString();
            }
            applyServerState (response);
            saveAccountFile();

            writeLicenseFile();

            success = true;
            message = signedInMessage (getState(), juce::String (juce::CharPointer_UTF8 ("Signed in \xe2\x80\x94")));
            startTimer (VALIDATION_INTERVAL_MS);
            retryPendingLogoutsAsync();
            openLicenceFolderAsync();
        }
        else
        {
            // The server's own wording is the useful one here: wrong password,
            // no pass on the account, or the device limit with what to do next.
            message = response.getProperty ("message", "Sign-in failed").toString();
            error   = response.getProperty ("error", "").toString();
        }

        {
            const juce::ScopedLock sl (lock);
            lastSignInError = error;
            state.message   = isCodeStep (error) ? juce::String() : message;
        }

        busy = false;
        notifyChanged();

        if (cb)
            postToMessageThread ([cb, success, message] { cb (success, message); });
    });
}

// ============================================================================
// Google sign-in: browser hand-off
//
// The Center cannot show Google's page itself (Google blocks sign-in inside
// embedded views), so it listens on a random localhost port, opens the system
// browser on roneaudio.com/api/v1/app/google with that port + a nonce, and
// the website - after Google confirmed the e-mail - sends the browser to
// http://127.0.0.1:<port>/callback?code=...&nonce=... . The code is single
// use and 5 minutes old at most; exchanging it returns the same device token
// a password sign-in returns, so everything after this point is shared.
// ============================================================================

static const char* const kBrowserReply =
    "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\n\r\n"
    "<!doctype html><html><head><meta charset=\"utf-8\"><title>RONE Plugins Center</title></head>"
    "<body style=\"background:#0E0F12;color:#E8EAED;font-family:Segoe UI,Arial,sans-serif;text-align:center;padding:60px\">"
    "<h2 style=\"font-weight:800\">Signed in to the RONE Plugins Center</h2>"
    "<p style=\"color:#9AA0A8\">You can close this tab and go back to the Center.</p></body></html>";

// A browser tab from an earlier attempt (another nonce) - audit R288: it used to
// be told "Signed in" while the Center went on waiting and then gave up.
static const char* const kStaleReply =
    "HTTP/1.1 400 Bad Request\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\n\r\n"
    "<!doctype html><html><head><meta charset=\"utf-8\"><title>RONE Plugins Center</title></head>"
    "<body style=\"background:#0E0F12;color:#E8EAED;font-family:Segoe UI,Arial,sans-serif;text-align:center;padding:60px\">"
    "<h2 style=\"font-weight:800\">This sign-in link is from an earlier attempt</h2>"
    "<p style=\"color:#9AA0A8\">Go back to the RONE Plugins Center and press Continue with Google again.</p></body></html>";

void AccountClient::cancelGoogleSignIn()
{
    googleCancel = true;
}

void AccountClient::signInWithGoogle (Callback cb)
{
    if (busy.exchange (true))
    {
        if (cb) cb (false, "A sign-in is already in progress");
        return;
    }
    googleCancel = false;

    juce::Thread::launch ([this, cb]
    {
        const InFlight scope (inFlight);
        auto finish = [this, cb] (bool success, juce::String message)
        {
            {
                const juce::ScopedLock sl (lock);
                state.message = message;
            }
            busy = false;
            notifyChanged();
            if (cb)
                postToMessageThread ([cb, success, message] { cb (success, message); });
        };

        // 1. A listener on localhost, on whatever high port is free.
        juce::StreamingSocket server;
        int port = 0;
        juce::Random rng;
        for (int attempt = 0; attempt < 25 && port == 0; ++attempt)
        {
            const int candidate = 49152 + rng.nextInt (16000);
            if (server.createListener (candidate, "127.0.0.1"))
                port = candidate;
        }
        if (port == 0)
        {
            finish (false, "Could not open a local port for the browser hand-off.");
            return;
        }

        // 2. Open the browser on roneaudio.com with our nonce + machine details.
        const juce::String nonce = juce::SHA256 (juce::Uuid().toDashedString().toUTF8()).toHexString().substring (0, 32);
        juce::URL start (juce::String (RONE_API_BASE) + "/app/google");
        start = start.withParameter ("port",        juce::String (port))
                     .withParameter ("nonce",       nonce)
                     .withParameter ("machineId",   getMachineId())
                     .withParameter ("machineName", getMachineName())
                     .withParameter ("platform",    juce::SystemStats::getOperatingSystemName());
        juce::MessageManager::callAsync ([start] { start.launchInDefaultBrowser(); });

        // 3. Wait (up to four minutes) for the browser to come back with the code.
        juce::String code;
        const auto deadline = juce::Time::currentTimeMillis() + 4 * 60 * 1000;

        while (code.isEmpty() && ! googleCancel && juce::Time::currentTimeMillis() < deadline)
        {
            if (server.waitUntilReady (true, 500) != 1)
                continue;

            std::unique_ptr<juce::StreamingSocket> conn (server.waitForNextConnection());
            if (conn == nullptr)
                continue;

            char buf[4096] = {};
            int got = 0;
            if (conn->waitUntilReady (true, 3000) == 1)
                got = conn->read (buf, (int) sizeof (buf) - 1, false);

            const juce::String request   = juce::String::fromUTF8 (buf, juce::jmax (0, got));
            const juce::String firstLine = request.upToFirstOccurrenceOf ("\r\n", false, false);
            const juce::String path      = firstLine.fromFirstOccurrenceOf ("GET ", false, false)
                                                    .upToFirstOccurrenceOf (" ", false, false);

            if (path.startsWith ("/callback?"))
            {
                juce::URL cbUrl ("http://127.0.0.1" + path);
                auto names  = cbUrl.getParameterNames();
                auto values = cbUrl.getParameterValues();
                juce::String gotCode, gotNonce;
                for (int i = 0; i < names.size(); ++i)
                {
                    if (names[i] == "code")  gotCode  = values[i];
                    if (names[i] == "nonce") gotNonce = values[i];
                }
                if (gotNonce == nonce && gotCode.isNotEmpty())
                {
                    conn->write (kBrowserReply, (int) std::strlen (kBrowserReply));
                    code = gotCode;
                }
                else
                    conn->write (kStaleReply, (int) std::strlen (kStaleReply));   // and keep waiting
            }
            else
            {
                static const char* const notFound = "HTTP/1.1 404 Not Found\r\nConnection: close\r\nContent-Length: 0\r\n\r\n";
                conn->write (notFound, (int) std::strlen (notFound));
            }
        }
        server.close();

        if (code.isEmpty())
        {
            finish (false, googleCancel ? "Google sign-in cancelled."
                                        : "The browser did not come back in time. Please try again.");
            return;
        }

        // 4. Swap the code for a device token - the same response shape as /app/login.
        auto* payload = new juce::DynamicObject();
        payload->setProperty ("code",        code);
        payload->setProperty ("nonce",       nonce);
        payload->setProperty ("machineId",   getMachineId());
        payload->setProperty ("machineName", getMachineName());
        payload->setProperty ("platform",    juce::SystemStats::getOperatingSystemName());

        int status = 0;
        auto response = post ("/app/google/exchange", juce::var (payload), {}, status);

        if (! response.isObject())
        {
            finish (false, "Cannot reach roneaudio.com. Check your internet connection.");
            return;
        }
        if (! (bool) response.getProperty ("ok", false))
        {
            finish (false, response.getProperty ("message", "Sign-in failed").toString());
            return;
        }

        {
            const juce::ScopedLock sl (lock);
            token = response.getProperty ("token", "").toString();
        }
        applyServerState (response);
        saveAccountFile();

        writeLicenseFile();
        startTimer (VALIDATION_INTERVAL_MS);
        retryPendingLogoutsAsync();
        openLicenceFolderAsync();

        finish (true, signedInMessage (getState(), "Signed in with Google -"));
    });
}

void AccountClient::signOut (Callback cb)
{
    juce::String current;
    {
        const juce::ScopedLock sl (lock);
        current = token;
    }

    // Local state is cleared immediately: signing out must work offline too.
    // Everything goes, lifetime plugins included — they come back with the
    // next sign-in, and this machine is no longer claiming the account.
    //
    // The old token is written down first (audit R126): until roneaudio.com has
    // taken the logout, the device slot is still held. It goes at once when the
    // server is reachable, otherwise at the next start, sign-in or refresh.
    rememberPendingLogout (current);

    // Under the account lock (audit R124): a refresh already on its way checks
    // the token under the same lock before it writes anything, so it can no
    // longer bring the cleared files back.
    stopTimer();
    {
        const juce::ScopedLock sl (lock);
        clearAccountFile();
        clearLicenseFile();
    }
    notifyChanged();

    if (cb) cb (true, "Signed out");

    if (current.isNotEmpty())
    {
        juce::Thread::launch ([this, current]
        {
            const InFlight scope (inFlight);
            int status = 0;
            post ("/app/logout", juce::var (new juce::DynamicObject()), current, status);
            // Released (2xx), or unknown to the server (401): nothing left to retry.
            if ((status >= 200 && status < 300) || status == 401)
                forgetPendingLogout (current);
        });
    }
}

// ============================================================================
// Validation
// ============================================================================

// Said to someone whose pass could not be confirmed but who owns plugins
// outright: nothing of theirs stopped working, so nothing should sound alarming.
// Audit R287: but not forever - every plugin asks for one check-in in 90 days
// (BundleLicenseChecker PERPETUAL_GRACE), so the line counts the days down.
static juce::String offlineOwnedMessage (juce::int64 lastValidationTime)
{
    constexpr juce::int64 dayMs = 24LL * 60 * 60 * 1000;
    const auto elapsed  = juce::Time::currentTimeMillis() - lastValidationTime;
    const auto daysLeft = 90 - (int) (juce::jmax ((juce::int64) 0, elapsed) / dayMs);

    if (lastValidationTime > 0 && daysLeft > 0)
        return juce::String (juce::CharPointer_UTF8 ("Offline \xe2\x80\x94 your lifetime plugins keep working for "))
             + juce::String (daysLeft) + (daysLeft == 1 ? " more day" : " more days") + ". Connect once to reset this.";

    return juce::String (juce::CharPointer_UTF8 ("Offline for more than 90 days \xe2\x80\x94 connect to the internet once to unlock your plugins."));
}

// The lines the offline paths leave in the account panel (audit R286).
static bool isOfflineMessage (const juce::String& m)
{
    return m.startsWith ("Offline")
        || m == "Could not verify your pass. Connect to the internet."
        || m == "Please connect to the internet to verify your pass.";
}

// Audit R204: only this answer signs a computer out. Any other 401 (an endpoint
// saying "unauthenticated", a proxy) keeps the token, like a network failure.
static bool isDeviceRevoked (int status, const juce::var& response)
{
    return status == 401 && response.isObject()
        && response.getProperty ("error", "").toString() == "device_revoked";
}

void AccountClient::validateAsync (std::function<void (bool)> done)
{
    juce::String current;
    {
        const juce::ScopedLock sl (lock);
        current = token;
    }

    if (current.isEmpty())
    {
        if (done) done (false);
        return;
    }

    // A check is already on its way: its answer is this call's answer too.
    bool idle = false;
    if (! validating.compare_exchange_strong (idle, true))
    {
        if (done)
            postToMessageThread ([done, licensed = getState().licensed] { done (licensed); });
        return;
    }

    juce::Thread::launch ([this, current, done]
    {
        const InFlight scope (inFlight);
        int status = 0;
        // The machine travels with the token: a token copied to another computer
        // is signed out there (worker/api/v1/app/refresh.js).
        auto* body = new juce::DynamicObject();
        body->setProperty ("machineId", getMachineId());
        body->setProperty ("system", systemInfo());
        juce::String installedJson;
        {
            const juce::ScopedLock sl (lock);
            if (installedVersions.isObject())
            {
                body->setProperty ("installed", installedVersions);
                body->setProperty ("center", centerVersion);
                installedJson = juce::JSON::toString (installedVersions, true) + centerVersion;
            }
        }
        auto response = post ("/app/refresh", juce::var (body), current, status);

        bool licensed = false;
        bool refreshed = false;

        if (response.isObject() && (bool) response.getProperty ("ok", false))
        {
            // Audit R124: the answer is for the token it was asked with. A sign-out
            // (or a new sign-in) while it was on its way makes it nobody's answer:
            // nothing is written, so the files a sign-out cleared stay cleared.
            const juce::ScopedLock sl (lock);
            if (token == current)
            {
                applyServerState (response);
                licensed = state.licensed;

                // Audit R286: back online, the offline line goes.
                if (isOfflineMessage (state.message))
                    state.message = signedInMessage (state, juce::String (juce::CharPointer_UTF8 ("Signed in \xe2\x80\x94")));

                // R004 Stage 1c: a licence that cannot be proven says so (and the line goes once it can).
                const auto notice = signatureNoticeLocked();
                if (notice.isNotEmpty())
                    state.message = notice;
                else if (state.message == "Sign in again to keep your plugins unlocked on this computer.")
                    state.message = signedInMessage (state, juce::String (juce::CharPointer_UTF8 ("Signed in \xe2\x80\x94")));

                saveAccountFile();
                writeLicenseFile();

                // The licence did not reach the disk, or it does now: the line under the account says so.
                if (BundleLicenseFile::licenceNotSaved() || state.message == licenceNotSavedMessage)
                    state.message = signedInMessage (state, juce::String (juce::CharPointer_UTF8 ("Signed in \xe2\x80\x94")));

                refreshed = true;
                if (installedJson.isNotEmpty())
                    installedSent = installedJson;
            }
        }
        else if (isDeviceRevoked (status, response))
        {
            // The server positively says this device is gone (released from the
            // account page, or the account was deleted). Only THIS answer
            // clears the token — a network failure must not.
            const juce::ScopedLock sl (lock);
            if (token == current)
            {
                clearAccountFile();
                clearLicenseFile();
                state.message = "This computer was signed out. Please sign in again.";
            }
        }
        else
        {
            // Offline: the PASS keeps working until the grace period runs out.
            const auto elapsed = juce::Time::currentTimeMillis() - lastValidationTime;
            licensed = getState().licensed && elapsed < OFFLINE_GRACE_MS;

            if (! licensed && getState().signedIn)
            {
                {
                    const juce::ScopedLock sl (lock);
                    state.licensed = false;
                    state.message  = state.ownedProducts.isEmpty()
                                         ? juce::String ("Could not verify your pass. Connect to the internet.")
                                         : offlineOwnedMessage (lastValidationTime);
                }

                // Rewritten, not deleted: this drops the pass and keeps every
                // plugin bought outright. A lifetime licence has nothing to
                // expire, so no amount of downtime may take it away.
                writeLicenseFile();
            }
        }

        validating = false;
        notifyChanged();

        if (refreshed)
        {
            retryPendingLogoutsAsync();

            // The catalog changed what is installed while this check was on its way: one more, with the new list.
            bool stale = false;
            {
                const juce::ScopedLock sl (lock);
                stale = installedVersions.isObject()
                     && installedSent != juce::JSON::toString (installedVersions, true) + centerVersion;
            }
            if (stale)
                postToMessageThread ([this] { validateAsync(); });
        }

        postToMessageThread ([this] { scheduleNextCheck(); });

        if (done)
            postToMessageThread ([done, licensed] { done (licensed); });
    });
}

void AccountClient::scheduleNextCheck()
{
    juce::int64 end = 0;
    {
        const juce::ScopedLock sl (lock);
        if (token.isEmpty())
            return;
        end = passEndsAt;
    }

    const auto now = juce::Time::currentTimeMillis();
    juce::int64 next = VALIDATION_INTERVAL_MS;
    if (end > 0)
        for (const auto at : { end + 2LL * 60 * 1000, end + 16LL * 60 * 1000 })
            if (at > now)
                next = juce::jmin (next, at - now);

    startTimer ((int) juce::jmax ((juce::int64) 30 * 1000, next));
}

juce::var AccountClient::systemInfo()
{
    // Which DAWs and which OS, for the admin console (how many customers a DAW or macOS bug reaches). Read once:
    // DawDetector walks folders and the registry, and none of it changes while the Center runs.
    static const juce::var info = []
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("os", juce::SystemStats::getOperatingSystemName());
        o->setProperty ("arch", juce::SystemStats::getCpuModel().containsIgnoreCase ("Apple") ? "arm64"
                                  : (juce::SystemStats::isOperatingSystem64Bit() ? "x64" : "x86"));
        o->setProperty ("daws", DawDetector::toVar (DawDetector::find()));
        return juce::var (o);
    }();
    return info;
}

void AccountClient::setInstalledVersions (const juce::var& installed, const juce::String& center)
{
    bool changed = false;
    {
        const juce::ScopedLock sl (lock);
        installedVersions = installed;
        centerVersion = center;
        changed = token.isNotEmpty() && installedSent != juce::JSON::toString (installed, true) + center;
    }
    // A check already on its way picks the new list up when it lands (validateAsync).
    if (changed && ! validating)
        validateAsync();
}

void AccountClient::timerCallback()
{
    validateAsync();
}

// ============================================================================
// Startup
// ============================================================================

void AccountClient::initialize()
{
    // A folder that is closed to us would read as "nobody is signed in".
    if (const auto folder = getAccountFile().getParentDirectory(); ! LicenceFolder::looksWritable (folder))
        LicenceFolder::ensureWritable (folder);

    const bool haveAccount = loadAccountFile();

    // A sign-out that never reached the server - also when nobody is signed in
    // now. After the load, so the token in use is known (and never sent).
    retryPendingLogoutsAsync();

    if (! haveAccount)
        return;

    const auto elapsed = juce::Time::currentTimeMillis() - lastValidationTime;

    if (elapsed < OFFLINE_GRACE_MS)
    {
        // Trust the cached verdict so the UI and the plugins are correct
        // instantly, then confirm with the server in the background. The stamp
        // that goes out is still the last one the server gave us, so this
        // rewrite hands nobody a fresh grace period.
        //
        // Audit R285, stage 1 (observe): every answer the site gives carries its
        // signed copy, so an Account.xml without one was not written from a
        // server answer. It is reported, and - in this release - still trusted.
        // Stage 2 writes BundleLicense.xml here only from a signed copy.
        {
            const juce::ScopedLock sl (lock);
            if ((state.licensed || ! state.ownedProducts.isEmpty())
                && (signedEntitlement.isEmpty() || signedEntitlementSig.isEmpty()))
                startupNote = "Account.xml claims a licence but holds no signed entitlement (start-up, audit R285 stage 1)";

            const auto notice = signatureNoticeLocked();   // R004 Stage 1c
            if (notice.isNotEmpty())
                state.message = notice;
        }
        writeLicenseFile();
    }
    else
    {
        // Too long since the server last confirmed the pass to go on claiming
        // it here. The file on disk is deliberately left as it is rather than
        // rewritten: it already carries that same stale stamp, and each plugin
        // runs its own clock off it — 8 days for the pass, 90 for a plugin
        // bought outright. validateAsync() below corrects the file the moment
        // it learns anything, online or offline.
        const juce::ScopedLock sl (lock);
        state.licensed = false;
        state.message  = state.ownedProducts.isEmpty()
                             ? juce::String ("Please connect to the internet to verify your pass.")
                             : offlineOwnedMessage (lastValidationTime);
    }

    validateAsync();
    startTimer (VALIDATION_INTERVAL_MS);
}
