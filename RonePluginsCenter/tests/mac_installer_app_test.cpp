// MacInstallerApp (support #206, #283, #325): the wait for the Mac's own Installer app, on a pretend Mac,
// and with "live <file.pkg>" the real commands on a real one (it opens the Installer; close it by hand or by the caller).
#include "../Source/MacInstallerApp.h"
#include <cstdio>

using namespace MacInstallerApp;
static int failed = 0;
static void check (bool ok, const char* what) { std::printf ("%s %s\n", ok ? "ok  " : "FAIL", what); if (! ok) ++failed; }

struct Pretend
{
    int now = 0, opens = 0;
    int receiptAt = -1, startsAt = 0, endsAt = 1 << 30, quitAt = 1 << 30;
    bool openOk = true;
    juce::int64 old = 0;
    Mac mac()
    {
        return { [this] { ++opens; return openOk; },
                 [this] { return receiptAt >= 0 && now >= receiptAt ? old + 100 : old; },
                 [this] { return now >= startsAt && now < endsAt; },
                 [this] { return now >= quitAt; },
                 [this] (int ms) { now += ms; } };
    }
};

int main()
{
    check (newestInstallTime ("volume: /\npath: /x\n\npkgid: a\ninstall-time: 1798054943\nuid: 0\n\npkgid: b\ninstall-time: 1798054999\n") == 1798054999, "newest receipt of two");
    check (newestInstallTime ("volume: /\npath: /x\n") == 0, "no receipt");

    { Pretend p; p.receiptAt = 40000;                       check (installAndWait (p.mac()) == Outcome::installed && p.opens == 1, "installed"); }
    { Pretend p; p.old = 1798054943; p.receiptAt = 40000;   check (installAndWait (p.mac()) == Outcome::installed && p.now >= 40000, "an update waits for a NEW receipt, not the old one"); }
    { Pretend p; p.startsAt = 5000; p.endsAt = 20000;       check (installAndWait (p.mac()) == Outcome::closed && p.now < 30000, "closed by the user: no long wait"); }
    { Pretend p; p.endsAt = 20000; p.receiptAt = 21000;     check (installAndWait (p.mac()) == Outcome::installed, "receipt right after the Installer closed"); }
    { Pretend p; p.startsAt = 1 << 29;                      check (installAndWait (p.mac()) == Outcome::timedOut && p.now >= 900000, "never seen: gives up after 15 minutes"); }
    { Pretend p; p.openOk = false;                          check (installAndWait (p.mac()) == Outcome::couldNotOpen && p.now == 0, "could not open"); }
    { Pretend p; p.quitAt = 3000;                           check (installAndWait (p.mac()) == Outcome::quitting && p.now <= 4000, "the Center quits"); }
    std::printf ("%d failed\n", failed);
    return failed;
}
