# RONE plugins for Pro Tools (AAX)

## The whole round in one command (8.12.2026)

```
& "D:\RONE PLUGINS\rone-plugins\scripts\aax\aax-sign-all.ps1" -Only Rone2A,Rone1176 -Ref origin/main
```

Builds Windows here and the Mac over SSH at the same time (the released commits go to the Mac as git
bundles), signs on whichever machine holds the iLok, says MOVE THE iLok and waits until the other machine
sees it, signs there and uploads both to `AAX-signed`. Before the release commit is pushed, pass its sha as
`-Ref`. One-time on the Mac, in its own Terminal: `scripts/aax/mac/setup-remote-signing-mac.sh` (a keychain
used only for signing, so codesign and wraptool work over SSH). Asked PACE for AAX Cloud Signing (signing
inside CI, no iLok) on 8.12.2026 - when it comes, this script is what it replaces.

Pro Tools loads only AAX plugins signed with PACE's tools, and PACE signing needs the
physical iLok. So AAX is built and signed **on this PC**, not in CI:

```
build-aax.ps1   ->  D:\RONE PLUGINS\_build\aax\unsigned\*.aaxplugin   (any time, no iLok)
sign-aax.ps1    ->  D:\RONE PLUGINS\_build\aax\signed\*.aaxplugin     (iLok + PACE tools)
RONE_AAX.iss    ->  D:\RONE PLUGINS\_build\aax\installer\RONE_AAX_Installer_v<date>.exe
```

`aax-products.json` lists the products (folder, JUCE target, bundle name, Pro Tools
category, PACE wcguid).

## Build (no iLok needed)

```
& "D:\RONE PLUGINS\rone-plugins\scripts\aax\build-aax.ps1"
& "D:\RONE PLUGINS\rone-plugins\scripts\aax\build-aax.ps1" -Only RoneClipper,RoneDelay
```

It builds the **released** code: for each product it exports the commit the monorepo points
at (`git ls-tree HEAD <folder>`, the commit CI releases), plus `Shared/` from the same commit,
into `_build\aax\src`, appends `AAX` to the `juce_add_plugin` FORMATS line and sets
`AAX_CATEGORY` there, and builds only `<target>_AAX`. No plugin repo or working copy is
touched, so DEV branches (rack-dev) never leak into the AAX build. JUCE 8.0.4 and 8.0.12 both
carry the AAX SDK, so no SDK download is needed. Logs: `_build\aax\logs\<id>.log`.

## One-time PACE setup (needs the iLok USB)

1. iLok License Manager, signed in as `lirankalifa`, iLok plugged in: drag **PACE Central
   Access** from the right onto the iLok. Sign out, sign in again: a **PACE CENTRAL** button
   appears.
2. PACE Central > DEVELOPER > SDK Download: `PACECodeSigningForAAXSDK` for Windows (and Mac,
   for later). Install it; `sign-aax.ps1` finds `wraptool.exe` under Program Files or
   Downloads, or pass `-WrapTool`.
3. PACE Central: create one product (wrap configuration) per plugin and paste each
   **wcguid** into `aax-products.json`.
4. Certificate: the real one (SSL.com, key in Azure Key Vault) with the `az login` session of
   this PC. wraptool runs `signtool-akv.cs` as its signtool, which hands the file to
   `scripts/ci/sign-windows.ps1`. `-SelfSigned` is only for a test without Azure.

## Sign and pack

```
& "D:\RONE PLUGINS\rone-plugins\scripts\aax\sign-aax.ps1"
& "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe" "D:\RONE PLUGINS\rone-plugins\installer\RONE_AAX.iss"
```

The first `wraptool sign` asks for the iLok password. `/DUNSIGNED` packs the unsigned bundles
instead (for the Pro Tools Developer build only; ordinary Pro Tools refuses them).

## The rule (Liran, 7.12.2026)

**No plugin and no new version goes out without its PACE-signed AAX, on Windows AND Mac.**
Every plugin has a row in `aax-products.json` from day one. Every version bump is signed again
(CI packs an AAX only when its version equals the build's), on this PC and then on the Mac
(`mac/HANDOFF.md`; the iLok is one key, it moves between them). CI turns the run red when an
installer went out without its AAX, and `release-check` shows the `aax` station red. The release
machine (skill `rone-release`) has it as a station before T0.

Build the released code once the pointer is pushed: `build-aax.ps1 -Ref origin/main -Only <Id>`,
then `sign-aax.ps1 -Only <Id>`, `publish-aax.ps1 -Only <Id>`, and build the product again in CI.
