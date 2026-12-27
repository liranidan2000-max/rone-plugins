#!/bin/bash
# On a Mac, after a Ninja build of the Center: the whole install path when osascript cannot open AppleScript.
# usage: mac_install_no_applescript.sh <build dir> <plugin.pkg> [keep-binary-here]
# With a third argument it only builds the test program there, for a run by hand with a real password.
# Opens the Mac's Installer app for a few seconds and closes it; installs nothing. Needs the plugin system-wide already
# (or a user folder that cannot be written), so that the Center takes the password route.
set -e -o pipefail
B=$(cd "$1" && pwd); PKG=$2; HERE=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d /tmp/rone-noas.XXXXXX)
pgrep -x Installer >/dev/null && { echo "the Installer app is already open - close it first"; exit 9; }
mkdir -p "$W/bin" "$W/home/Library/Caches"
printf '#!/bin/sh\necho "$@" >> %s/calls\necho "osascript: no such component \\"AppleScript\\"." >&2\nexit 1\n' "$W" > "$W/bin/osascript"; chmod +x "$W/bin/osascript"
cd "$B"
CC=$(ninja -t commands RonePluginsCenter | grep "MainComponent.cpp.o" | head -1 | sed -E "s# -o [^ ]+ -c .*##; s# -MD.*-MF [^ ]+##")
eval "$CC -o $W/t.o -c $HERE/mac_install_no_applescript.cpp"
LD=$(ninja -t commands RonePluginsCenter | grep -E "Main.cpp.o" | grep -v -- " -c " | head -1 | sed -E "s#^: && ##; s# && :?.*##")
LD=$(echo "$LD" | sed -E "s#CMakeFiles/RonePluginsCenter.dir/Source/Main.cpp.o#$W/t.o#; s#-o \"[^\"]+\"#-o $W/t#")
eval "$LD"
if [ -n "$3" ]; then cp "$W/t" "$3"; rm -rf "$W"; echo "built $3"; exit 0; fi
SHA=$(shasum -a 256 "$PKG" | cut -d' ' -f1)
set +e
( for i in $(seq 40); do sleep 1; pgrep -x Installer >/dev/null && { echo "Installer app is open"; sleep 5; pkill -x Installer; echo "closed it"; break; }; done ) &
CFFIXED_USER_HOME="$W/home" HOME="$W/home" PATH="$W/bin:$PATH" "$W/t" "$PKG" "$SHA"; echo "exit $?"; wait
echo "--- osascript was asked:"; cut -c1-90 "$W/calls"
rm -rf "$W"
