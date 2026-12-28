#pragma once

#include <JuceHeader.h>
#include "MacAdmin.h"

#if JUCE_MAC || JUCE_LINUX
 #include <cerrno>
 #include <cstdio>
 #include <cstring>
 #include <sys/stat.h>
 #include <unistd.h>
#endif
#if JUCE_MAC
 #include <atomic>
 #include <sys/acl.h>
#endif

// ============================================================================
// LicenceFolder - ~/Library/RonePlugins must take what the Center writes (Mac)
//
// Support 7244E74B (28.12.2026): a buyer on a Mac signed in, the Center said
// "your lifetime plugins are unlocked", and nothing ever opened: no app on that
// computer once read a licence. The sign-in (Account.xml) and the licence
// (BundleLicense.xml) sit in one folder, and a folder that refuses to be written
// lost both without a word: every write was tried again for ever and nobody was
// told.
//
// So: a folder that refuses is put right. Ours: its permissions, its lock and its
// access list are opened. Something else in its place (a file): it steps aside,
// whole, and a folder takes its place.
//
// Somebody else's folder (made by a program that ran as the administrator) can NOT
// be moved aside, although ~/Library is the person's own: macOS does not rename a
// folder the caller may not write into (measured on macOS 26.3, 28.12.2026). That
// one needs the Mac's password, once: openWithPassword(), right after a sign-in
// and never by itself in the background. Nothing is ever deleted.
//
// Windows: nothing here does anything. %APPDATA% folders do not end up this way,
// and a held file there is BundleLicenseFile's own business.
// ============================================================================
namespace LicenceFolder
{
    enum class Result
    {
        fine,        // it could be written all along
        repaired,    // it could not, and now it can
        refused      // it still cannot
    };

    namespace detail
    {
        inline juce::CriticalSection& lock()
        {
            static juce::CriticalSection cs;
            return cs;
        }

        inline juce::String& note()
        {
            static juce::String n;
            return n;
        }

        inline void say (const juce::String& s)
        {
            if (note().isEmpty())     // the first one says what was wrong
                note() = s;
        }

        /** Asked of the disk itself: permission bits alone know nothing of access
            lists, locked folders or a full disk. */
        inline bool takesAFile (const juce::File& folder)
        {
            const auto probe = folder.getChildFile (".rone-write-" + juce::Uuid().toString());
            const bool ok = probe.replaceWithData ("1", 1);
            probe.deleteFile();
            return ok;
        }
    }

    /** What had to be put right (or could not be), handed out once, for the
        diagnostic report. No name and no path of the person in it. */
    inline juce::String takeNote()
    {
        const juce::ScopedLock sl (detail::lock());
        return std::exchange (detail::note(), {});
    }

    /** Makes `folder` exist and take files. Blocks for a moment at most. */
    inline Result ensureWritable (const juce::File& folder)
    {
       #if JUCE_MAC || JUCE_LINUX
        const juce::ScopedLock sl (detail::lock());

        const auto path = folder.getFullPathName();
        struct stat info {};
        const bool there = lstat (path.toRawUTF8(), &info) == 0;

        if (! there)
        {
            const auto made = folder.createDirectory();
            if (made.wasOk() && detail::takesAFile (folder))
                return Result::fine;
            detail::say ("The licence folder could not be made: " + juce::String (std::strerror (errno)));
            return Result::refused;
        }

        if (folder.isDirectory() && detail::takesAFile (folder))     // a link to a folder that works is fine too
            return Result::fine;

        // A full disk refuses as well, and there is nothing wrong with the folder.
        if (folder.getParentDirectory().getBytesFreeOnVolume() < 1024 * 1024)
        {
            detail::say ("The licence folder could not be written: the disk is full");
            return Result::refused;
        }

        const bool ours = info.st_uid == geteuid();
        const auto what = juce::String (S_ISDIR (info.st_mode) ? "folder" : "file in the folder's place")
                            + ", mode " + juce::String::toHexString ((int) (info.st_mode & 07777))
                            + " (hex), owner " + (ours ? "the person" : info.st_uid == 0 ? "root" : "another user")
                           #if JUCE_MAC
                            + ", flags " + juce::String::toHexString ((int) info.st_flags)
                           #endif
                            ;

        if (ours && S_ISDIR (info.st_mode))
        {
           #if JUCE_MAC
            if ((info.st_flags & (UF_IMMUTABLE | UF_APPEND)) != 0)
                chflags (path.toRawUTF8(), info.st_flags & ~(unsigned int) (UF_IMMUTABLE | UF_APPEND));
           #endif
            chmod (path.toRawUTF8(), (info.st_mode & 07777) | S_IRWXU);
           #if JUCE_MAC
            if (! detail::takesAFile (folder))          // an access list says no whatever the permissions say
                if (auto empty = acl_init (0))
                {
                    acl_set_file (path.toRawUTF8(), ACL_TYPE_EXTENDED, empty);
                    acl_free (empty);
                }
           #endif
            if (detail::takesAFile (folder))
            {
                detail::say ("The licence folder refused to be written and was opened again: " + what);
                return Result::repaired;
            }
        }

        // Aside, whole, and a new one in its place. A folder of somebody else's stays
        // where it is (see the top): then this says no, and openWithPassword() is next.
        const auto aside = folder.getSiblingFile (folder.getFileName() + ".old").getNonexistentSibling();
        if (std::rename (path.toRawUTF8(), aside.getFullPathName().toRawUTF8()) != 0)
        {
            detail::say ("The licence folder refuses to be written and to step aside ("
                           + juce::String (std::strerror (errno)) + "): " + what);
            return Result::refused;
        }

        if (! folder.createDirectory().wasOk() || ! detail::takesAFile (folder))
        {
            folder.deleteFile();                                    // empty, or never made
            std::rename (aside.getFullPathName().toRawUTF8(), path.toRawUTF8());
            detail::say ("The licence folder refuses to be written, a new one too: " + what);
            return Result::refused;
        }

        int copied = 0, left = 0;
        if (aside.isDirectory())
            for (const auto& entry : juce::RangedDirectoryIterator (aside, true, "*", juce::File::findFiles, juce::File::FollowSymlinks::no))
            {
                const auto to = folder.getChildFile (entry.getFile().getRelativePathFrom (aside));
                to.getParentDirectory().createDirectory();
                if (entry.getFile().copyFileTo (to))
                {
                    // The copy is ours, but it may have taken the old one's lock and "read only" along.
                   #if JUCE_MAC
                    chflags (to.getFullPathName().toRawUTF8(), 0);
                   #endif
                    chmod (to.getFullPathName().toRawUTF8(), S_IRUSR | S_IWUSR);
                    ++copied;
                }
                else
                    ++left;
            }

        detail::say ("The licence folder refused to be written and was replaced (" + juce::String (copied) + " files taken along, "
                       + juce::String (left) + " unreadable): " + what);
        return Result::repaired;
       #else
        juce::ignoreUnused (folder);
        return Result::fine;
       #endif
    }

    /** Can files be put into it, as far as its permissions say? Costs nothing. */
    inline bool looksWritable (const juce::File& folder)
    {
       #if JUCE_MAC || JUCE_LINUX
        const auto path = folder.getFullPathName();
        return access (path.toRawUTF8(), W_OK | X_OK) == 0 || errno == ENOENT;
       #else
        juce::ignoreUnused (folder);
        return true;
       #endif
    }

    /** The folder is there, it refuses, and only the Mac's password opens it. */
    inline bool needsPassword (const juce::File& folder)
    {
       #if JUCE_MAC
        return folder.isDirectory() && ! looksWritable (folder);
       #else
        juce::ignoreUnused (folder);
        return false;
       #endif
    }

    /** Asks for the Mac's password and gives the person their own folder back: the folder and
        the folders in it, not one file. BLOCKS until the window is answered, so never on the
        message thread. True when the folder takes files afterwards. */
    inline bool openWithPassword (const juce::File& folder)
    {
       #if JUCE_MAC
        static std::atomic<bool> asking { false };
        if (asking.exchange (true))
            return false;

        // The path is an argument, never a part of the script. Folders only (-type d), and no link
        // is followed (-P, -h): the administrator's hand touches nothing outside this folder.
        const juce::String find = "/usr/bin/find -P \" & p & \" -xdev -type d ";
        const juce::String admin =
           #ifdef RONE_LICENCE_FILE_FOR_TESTS
            "";                                      // the test's own folder: the same commands, no password
           #else
            " with prompt \"RONE Plugins Center needs to open its own folder on this Mac, so it can keep you signed in and save your licence.\""
            " with administrator privileges";
           #endif
        const auto args = "-e 'on run argv' -e 'set p to quoted form of (item 1 of argv)' -e 'do shell script \""
                            + find + "-exec /usr/bin/chflags -h noschg,nouchg,nosappnd,nouappnd {} + ; "
                            + find + "-exec /bin/chmod -h -N {} + ; "
                            + find + "-exec /usr/sbin/chown -h " + juce::String ((int) getuid()) + " {} + ; "
                            + find + "-exec /bin/chmod -h u+rwx {} +\"" + admin + "' -e 'end run' '"
                            + folder.getFullPathName().replace ("'", "'\\''") + "'";

        const auto errFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                 .getChildFile ("rone-folder-" + juce::Uuid().toString().substring (0, 8) + ".err.txt");
        errFile.getParentDirectory().createDirectory();
        const bool canCapture = ! errFile.getFullPathName().containsAnyOf ("'\"\\$`");
        const auto ran = MacAdmin::run (args, canCapture ? errFile : juce::File());
        const bool open = detail::takesAFile (folder);
        asking = false;

        const juce::ScopedLock sl (detail::lock());
        detail::note() = open ? "The licence folder belonged to somebody else and was opened with the Mac's password"
                              : "The licence folder is still closed after asking for the Mac's password (code " + juce::String (ran.code)
                                    + (ran.err.contains ("-128") ? ", the person said no)" : ")");
        return open;
       #else
        juce::ignoreUnused (folder);
        return false;
       #endif
    }

    /** `write` puts one file into `folder`. Refused, the folder is put right and it is asked once more. */
    template <typename Write>
    bool writeInto (const juce::File& folder, Write&& write)
    {
        if (write())
            return true;
        return ensureWritable (folder) == Result::repaired && write();
    }
}
