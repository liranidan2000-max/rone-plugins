#!/bin/bash
# ONE-TIME, in a Terminal on the Mac that YOU type in (not over SSH): lets the PC sign the Mac AAX
# bundles over SSH, so a release needs no Terminal on the Mac any more (Liran 8.12.2026: "a script,
# a system, one button"). Only the iLok still has to be on the Mac while it signs.
#
# Why: over SSH the login keychain is locked, so codesign fails ("errSecInternalComponent") and
# wraptool cannot read the iLok password it stored there. This makes a SEPARATE keychain that holds
# only the code-signing identities and the iLok password, locked with a random password kept in
# ~/.rone/signing-keychain.pass (mode 600, readable by this Mac user only). sign-aax-mac.sh unlocks
# it by itself when RONE_SIGN_KEYCHAIN=1 (aax-sign-all.ps1 on the PC sets it).
#
# What it asks: macOS may ask once to allow exporting the signing key from the login keychain
# (your Mac password / "Allow"), and the iLok account password (read hidden, never printed).
# Undo: security delete-keychain rone-signing.keychain-db; rm -rf ~/.rone
#
#   scripts/aax/mac/setup-remote-signing-mac.sh
set -uo pipefail
ACCOUNT="${ACCOUNT:-lirankalifa}"
TEAM_ID="AN9FQN75QW"
KC_NAME="rone-signing.keychain-db"
KC="$HOME/Library/Keychains/$KC_NAME"
PASSDIR="$HOME/.rone"; PASSFILE="$PASSDIR/signing-keychain.pass"
LOGIN="$HOME/Library/Keychains/login.keychain-db"

if [ -n "${SSH_CONNECTION:-}" ]; then
  echo "Run this in Terminal on the Mac itself, not over SSH (the login keychain is locked over SSH)." >&2; exit 2; fi
WT="${WRAPTOOL:-$(ls /Applications/PACEAntiPiracy/Eden/Fusion/Versions/*/bin/wraptool 2>/dev/null | tail -1)}"
[ -x "$WT" ] || { echo "wraptool not found - install PACECodeSigningForAAXSDK (macOS) first" >&2; exit 2; }
security find-identity -v -p codesigning "$LOGIN" | grep -q "Developer ID Application: .*($TEAM_ID)" \
  || { echo "no 'Developer ID Application ($TEAM_ID)' in the login keychain" >&2; exit 2; }

echo ""
echo "1/4  a keychain only for signing: $KC_NAME"
mkdir -p "$PASSDIR"; chmod 700 "$PASSDIR"
if [ -f "$KC" ]; then
  echo "     it exists already - keeping it (delete it first to start over)"
  [ -f "$PASSFILE" ] || { echo "     but $PASSFILE is missing: security delete-keychain $KC_NAME and run again" >&2; exit 1; }
else
  umask 077; openssl rand -hex 24 > "$PASSFILE"; chmod 600 "$PASSFILE"
  security create-keychain -p "$(cat "$PASSFILE")" "$KC_NAME" || exit 1
fi
KCPW="$(cat "$PASSFILE")"
security unlock-keychain -p "$KCPW" "$KC" || exit 1
security set-keychain-settings -lut 21600 "$KC"             # locks itself again after 6 hours

echo "2/4  copy the signing identities into it (macOS may ask to allow the export once)"
TMP="$(mktemp -d)"; P12="$TMP/id.p12"; P12PW="$(openssl rand -hex 16)"
security export -k "$LOGIN" -t identities -f pkcs12 -P "$P12PW" -o "$P12" || { rm -rf "$TMP"; exit 1; }
security import "$P12" -k "$KC" -P "$P12PW" -T /usr/bin/codesign -T /usr/bin/productsign -T "$WT" >/dev/null || { rm -rf "$TMP"; exit 1; }
rm -rf "$TMP"; P12PW=""
security set-key-partition-list -S apple-tool:,apple:,codesign: -s -k "$KCPW" "$KC" >/dev/null || exit 1
# search list: keep what is there, add ours at the end (login stays first for everything else;
# sign-aax-mac.sh moves ours to the front only while it signs)
LIST=$(security list-keychains -d user | tr -d '"' | xargs)
case " $LIST " in *"$KC_NAME"*) ;; *) security list-keychains -d user -s $LIST "$KC" ;; esac

echo "3/4  the iLok account password ($ACCOUNT), stored only in this keychain"
printf "     iLok password (hidden): "
IFS= read -rs PW </dev/tty; echo
security delete-generic-password -s rone-ilok -a "$ACCOUNT" "$KC" >/dev/null 2>&1
security add-generic-password -s rone-ilok -a "$ACCOUNT" -w "$PW" -T /usr/bin/security "$KC" || { PW=""; exit 1; }
PW=""; unset PW

echo "4/4  test: sign a scratch binary with the keychain only"
ID=$(security find-identity -v -p codesigning "$KC" | sed -n "s/.*\"\(Developer ID Application: .*($TEAM_ID)\)\".*/\1/p" | head -1)
printf 'int main(void){return 0;}\n' > "$TMP.c" 2>/dev/null || { TMP="$(mktemp -d)"; printf 'int main(void){return 0;}\n' > "$TMP.c"; }
cc "$TMP.c" -o "$TMP.bin" 2>/dev/null
if codesign -s "$ID" --keychain "$KC" -f "$TMP.bin" 2>/dev/null && codesign --verify "$TMP.bin" 2>/dev/null; then
  echo ""; echo "OK - the PC can now sign the Mac AAX over SSH. Plug the iLok into the Mac when it asks."
  rm -f "$TMP.c" "$TMP.bin"; exit 0
fi
rm -f "$TMP.c" "$TMP.bin"
echo ""; echo "The test signature failed - tell Claude what this window says." >&2; exit 1
