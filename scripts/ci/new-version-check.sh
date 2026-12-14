#!/usr/bin/env bash
# Every update a customer sees carries a NEW version (Liran 13.12.2026).
# Stops this product's leg when its project(VERSION) is the base (X.Y.Z) of the version this
# platform's customers already have in versions.json: the Center would offer it as "1.9.4 -> 1.9.4",
# and a customer who sees that every few days reads it as an update loop (elkrismusic, 27.11.2026).
# A failed leg keeps that product's previous installer and entry; every other product still ships.
#
# Way out for a rebuild that has to go out under the same number (an AAX packed in again, an
# emergency with the iLok away): [same-version: id,...] or [same-version: all] in the subject.
#
# usage: new-version-check.sh <folder> <plugin_id> <manifest id> <windows|macos>
set -euo pipefail
folder=$1; id=$2; manifest_id=$3; platform=$4

base=$(grep -oE 'VERSION +[0-9]+\.[0-9]+\.[0-9]+' "$folder/CMakeLists.txt" | head -1 | grep -oE '[0-9]+\.[0-9]+\.[0-9]+' || true)
if [ "$platform" = macos ]; then
  # the Mac build that is live, as release-guard.sh reads it: no .pkg yet = nothing to compare with
  live=$(jq -r --arg id "$manifest_id" '[.plugins[]? | select(.id == $id) | (.version_mac // (if (.sha256_mac // "") == "" then "" else .version end))][0] // ""' versions.json)
else
  # no Windows installer yet (sha256 empty: a new product's first release) = nothing to compare with, as on the Mac
  live=$(jq -r --arg id "$manifest_id" '[.plugins[]? | select(.id == $id) | (if (.sha256 // "") == "" then "" else .version end)][0] // ""' versions.json)
fi
live_base=$(printf '%s' "$live" | cut -d. -f1-3)
echo "$id: project(VERSION) ${base:-?}, customers on $platform have ${live:-nothing yet}"

if [ -z "$base" ] || [ -z "$live" ] || [ "$base" != "$live_base" ]; then
  exit 0
fi

msg=$(git log -1 --format=%s)
same=" $(printf '%s' "$msg" | { grep -oiE '\[same-version:[^]]*\]' || true; } | sed -E 's/^\[same-version://I; s/\]$//' | tr ',' ' ' | tr 'A-Z' 'a-z' | xargs -r echo) "
case "$same" in
  *" all "*|*" $id "*)
    echo "::warning::$id goes out again as $base (allowed by [same-version:]) - customers see \"$base -> $base\""
    exit 0 ;;
esac

echo "::error::$id: project(VERSION) is still $base, the version customers already have ($live). Bump it in $folder/CMakeLists.txt and write a what's-new line for the new number - or put [same-version: $id] in the subject if it really has to go out under the same number. $id was NOT released; everything else in this run still ships."
exit 1
