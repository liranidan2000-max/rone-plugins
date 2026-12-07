#!/bin/bash
# The ChildProcess double-close stress test on the Mac (business audit D19; Shared/juce-patches).
# Builds cpstress.cpp twice from the same JUCE juce_core - as it comes, and with
# childprocess-double-close.patch - and runs each for <seconds>. Expected:
#   unpatched: STOLEN > 0 (another thread's descriptor closed by ChildProcess), often EXIT120 > 0
#   patched:   STOLEN 0 and EXIT120 0
# From the PC (the Mac answers `ssh mac`):
#   tar -C "<rone-plugins>/Shared" -cf - juce-patches tests/juce-childprocess | ssh mac \
#     'rm -rf ~/RONE/_dev/cpstress && mkdir -p ~/RONE/_dev/cpstress && tar -C ~/RONE/_dev/cpstress -xf - &&
#      bash ~/RONE/_dev/cpstress/tests/juce-childprocess/run-mac.sh 60'
# The JUCE folder is only read (copied): ~/RONE/_dev/juce-8.0.4 (the DEV builds' cache) or a fresh clone.
set -euo pipefail
SEC="${1:-60}"
TAG="${JUCE_TAG:-8.0.4}"
HERE="$(cd "$(dirname "$0")" && pwd)"
PATCHES="$(cd "$HERE/../../juce-patches" && pwd)"
W="$HERE/work"
rm -rf "$W"; mkdir -p "$W"

J="$HOME/RONE/_dev/juce-$TAG"
if [ ! -f "$J/modules/juce_core/juce_core.h" ]; then
  J="$W/juce-$TAG"
  git clone -q --depth 1 --branch "$TAG" https://github.com/juce-framework/JUCE.git "$J"
fi
echo "JUCE $TAG from $J"

for v in unpatched patched; do
  mkdir -p "$W/$v/modules"
  cp -R "$J/modules/juce_core" "$W/$v/modules/"
done
if grep -q "RONE (Shared/juce-patches" "$W/unpatched/modules/juce_core/native/juce_SharedCode_posix.h"; then
  echo "the JUCE at $J already carries the patch - no unpatched build to compare with"; exit 3
fi
(cd "$W/patched" && cmake -DPATCH="$PATCHES/childprocess-double-close.patch" -P "$PATCHES/apply-juce-patch.cmake")

FLAGS=(-std=c++17 -O2 -DNDEBUG=1 -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 -DJUCE_STANDALONE_APPLICATION=1 -DJUCE_USE_CURL=0)
for v in unpatched patched; do
  M="$W/$v/modules"
  clang++ "${FLAGS[@]}" -I"$M" -x objective-c++ -c "$M/juce_core/juce_core.mm" -o "$W/$v/core.o"
  clang++ "${FLAGS[@]}" -I"$M" -c "$M/juce_core/juce_core_CompilationTime.cpp" -o "$W/$v/ctime.o"
  clang++ "${FLAGS[@]}" -I"$M" -c "$HERE/cpstress.cpp" -o "$W/$v/main.o"
  clang++ "$W/$v/core.o" "$W/$v/ctime.o" "$W/$v/main.o" \
    -framework Cocoa -framework Foundation -framework IOKit -framework Security -o "$W/cpstress-$v"
done

for v in unpatched patched; do
  echo "== $v ($SEC s)"
  "$W/cpstress-$v" "$SEC"
done
