// ChildProcess double-close stress test (business audit D19, RONE Hook #178 / #240).
// Built twice on macOS from the same JUCE 8.0.4 juce_core: as it comes, and with
// Shared/juce-patches/childprocess-double-close.patch. Three kinds of thread:
//   closer : juce::ChildProcess "/bin/echo hi", read all of its output, destroy it - the
//            unpatched destructor closes the pipe's descriptor twice.
//   victim : plain pipe() in a loop; checks its own descriptors are still open before it
//            closes them. "stolen" = a descriptor this thread owned was closed by someone else.
//   python : juce::ChildProcess python3 printing 300 bytes, read it all, wait, exit code;
//            "exit120" = python could not flush its stdout at exit (HOOK's yt-dlp symptom).
// Usage: cpstress <seconds>
#include <juce_core/juce_core.h>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <cstdio>
#include <fcntl.h>
#include <thread>
#include <unistd.h>
#include <vector>

static std::atomic<bool> stop { false };
static std::atomic<long> closerRuns { 0 }, victimRuns { 0 }, stolen { 0 };
static std::atomic<long> pyRuns { 0 }, pyExit120 { 0 }, pyOtherFail { 0 }, pyShort { 0 };

static void closer()
{
    while (! stop)
    {
        juce::ChildProcess p;
        if (p.start (juce::StringArray { "/bin/echo", "hi" }, juce::ChildProcess::wantStdOut))
        {
            p.readAllProcessOutput();
            p.waitForProcessToFinish (5000);
        }
        ++closerRuns;
    }
}

static void victim()
{
    while (! stop)
    {
        int fds[2];
        if (pipe (fds) != 0) continue;
        for (volatile int i = 0; i < 2000; ++i) {}
        for (int k = 0; k < 2; ++k)
        {
            if (fcntl (fds[k], F_GETFD) == -1 && errno == EBADF)
                ++stolen;               // somebody closed OUR descriptor; it may be reused already - leave it
            else
                close (fds[k]);
        }
        ++victimRuns;
    }
}

static void python()
{
    while (! stop)
    {
        juce::ChildProcess p;
        if (! p.start (juce::StringArray { "/usr/bin/python3", "-c", "import sys; sys.stdout.write('x' * 300)" },
                       juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr))
            continue;
        const auto out = p.readAllProcessOutput();
        p.waitForProcessToFinish (20000);
        const auto code = p.getExitCode();
        ++pyRuns;
        if (code == 120) ++pyExit120;
        else if (code != 0) ++pyOtherFail;
        if (out.length() != 300) ++pyShort;
    }
}

int main (int argc, char** argv)
{
    const int seconds = argc > 1 ? atoi (argv[1]) : 60;
    std::vector<std::thread> t;
    for (int i = 0; i < 2; ++i) t.emplace_back (closer);
    for (int i = 0; i < 2; ++i) t.emplace_back (victim);
    t.emplace_back (python);
    std::this_thread::sleep_for (std::chrono::seconds (seconds));
    stop = true;
    // No join: in the unpatched build a thread can be left reading a descriptor that now
    // belongs to someone else, and never return. Give the rest 2 s, report, leave.
    std::this_thread::sleep_for (std::chrono::seconds (2));
    std::printf ("closer runs %ld | victim pipes %ld, STOLEN %ld | python runs %ld, EXIT120 %ld, other fail %ld, short output %ld\n",
                 closerRuns.load(), victimRuns.load(), stolen.load(),
                 pyRuns.load(), pyExit120.load(), pyOtherFail.load(), pyShort.load());
    std::fflush (stdout);
    _exit (0);
}
