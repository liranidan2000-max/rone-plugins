<#
.SYNOPSIS
  ONE command for the whole AAX (Pro Tools) round of a release: Windows AND Mac, built from the released code,
  PACE-signed, uploaded to the AAX-signed pre-release that CI packs from. Liran 8.12.2026: "a script, a system,
  something that turns the iLok round into one button".

.DESCRIPTION
  1. Builds the Windows AAX here (build-aax.ps1) and the Mac AAX over SSH at the same time: the released
     commits travel to the Mac as git bundles (the Mac cannot fetch the private plugin repos), then
     build-aax-mac.sh runs there with REF = the monorepo commit.
  2. Signs wherever the iLok is right now (Windows: sign-aax.ps1; Mac: sign-aax-mac.sh over SSH from the separate
     signing keychain - one-time setup: scripts/aax/mac/setup-remote-signing-mac.sh in Terminal on the Mac).
  3. Says "move the iLok to the Mac / PC" and WAITS until that machine sees it, then signs the other side.
  4. Uploads: Windows by publish-aax.ps1; Mac zips are made on the Mac (DRY_RUN publish-aax-mac.sh), copied here
     and uploaded with gh (the Mac has no GitHub login).
  The only hands-on step left is moving the iLok once (none at all if PACE's AAX Cloud Signing comes through).

.EXAMPLE
  & "D:\RONE PLUGINS\rone-plugins\scripts\aax\aax-sign-all.ps1" -Only Rone2A,Rone1176 -Ref origin/main
  # before the release commit is pushed: -Ref <local monorepo sha>; one side only: -SkipMac / -SkipWindows
  # bundles already built from this -Ref (an earlier round that could not sign yet): -NoBuild = sign + upload only
#>
param(
    [Parameter(Mandatory = $true)] [string[]] $Only,
    [string] $Ref       = "origin/main",                      # monorepo commit whose submodule pointers are released
    [string] $Repo      = "D:\RONE PLUGINS\rone-plugins",     # the monorepo (main checkout; worktrees share its objects)
    [string] $MacHost   = "mac",
    [string] $MacRepo   = "~/RONE/rone-plugins",
    [int]    $WaitMinutes = 30,                               # how long to wait for the iLok to be moved
    [switch] $SkipWindows,
    [switch] $SkipMac,
    [switch] $NoBuild                                         # sign + upload the bundles an earlier round built
)
$ErrorActionPreference = 'Continue'   # native git/ssh write to stderr; every step checks its exit code itself
$here = $PSScriptRoot
$cfg  = (Get-Content (Join-Path $here "aax-products.json") -Raw | ConvertFrom-Json).products
foreach ($id in $Only) { if (-not ($cfg | Where-Object id -eq $id)) { throw "unknown product id: $id (scripts/aax/aax-products.json)" } }
$rows = $cfg | Where-Object { $Only -contains $_.id }
$scratch = Join-Path $env:TEMP "rone-aax-round"; New-Item -ItemType Directory -Force $scratch | Out-Null
$macPath = 'export PATH=/opt/homebrew/bin:/usr/local/bin:$PATH; '

function Say([string]$m, [string]$c = "Cyan") { Write-Host ""; Write-Host ">> $m" -ForegroundColor $c }
function Mac([string]$cmd) {
    $out = & ssh -o BatchMode=yes -o ConnectTimeout=10 $MacHost ($macPath + $cmd) 2>&1
    $code = $LASTEXITCODE
    return [pscustomobject]@{ code = $code; text = ($out | Out-String) }
}
function IlokOnPC  { [bool](Get-PnpDevice -PresentOnly -ErrorAction SilentlyContinue | Where-Object { $_.InstanceId -match 'VID_088E' }) }
function IlokOnMac { $r = Mac "ioreg -p IOUSB -l -w0 | grep -ci ilok"; return ($r.code -eq 0 -and [int]("0" + ($r.text.Trim() -replace '\D', '')) -gt 0) }
function WaitIlok([string]$where) {
    $deadline = (Get-Date).AddMinutes($WaitMinutes)
    Say "MOVE THE iLok TO THE $where NOW - waiting up to $WaitMinutes min (it continues by itself)" "Yellow"
    while ((Get-Date) -lt $deadline) {
        $there = if ($where -eq "MAC") { IlokOnMac } else { IlokOnPC }
        if ($there) { Say "the $where sees the iLok" "Green"; Start-Sleep -Seconds 3; return $true }
        Start-Sleep -Seconds 5
    }
    return $false
}

# ---- 0. the released commits ----
if ($Ref -like "origin/*") { & git -C $Repo fetch -q origin; if ($LASTEXITCODE) { throw "git fetch failed" } }
$monoSha = (& git -C $Repo rev-parse $Ref).Trim()
if ($LASTEXITCODE) { throw "unknown ref $Ref in $Repo" }
$subs = @{}
foreach ($p in $rows) {
    $e = ((& git -C $Repo ls-tree $monoSha -- $p.folder) -split "\s+", 4)
    if ($e[1] -ne 'commit') { throw "$($p.folder) is not a submodule in $Ref" }
    $subs[$p.id] = $e[2]
}
Say ("monorepo {0}: " -f $monoSha.Substring(0, 7) + (($rows | ForEach-Object { "$($_.id) $($subs[$_.id].Substring(0,7))" }) -join ", "))

$doWin = -not $SkipWindows; $doMac = -not $SkipMac
$results = @()

# ---- 1. Mac: send the code, start the build in the background ----
$macJob = $null
if ($doMac -and $NoBuild) { $r = Mac "echo ok"; if ($r.code -ne 0) { throw "the Mac does not answer over SSH ($MacHost): $($r.text)" }; Say "Mac: no build (-NoBuild) - signing the bundles in ~/RONE/_build/aax/unsigned" }
if ($doMac -and -not $NoBuild) {
    $r = Mac "echo ok"; if ($r.code -ne 0) { throw "the Mac does not answer over SSH ($MacHost): $($r.text)" }
    Say "Mac: sending the released code as git bundles"
    # the Mac runs THIS copy of the mac scripts and the product list (they may be newer than its clone)
    # LF copies: a Windows checkout (core.autocrlf) holds the .sh files with CRLF, and bash on the Mac refuses them
    $lf = Join-Path $scratch "mac-scripts"; New-Item -ItemType Directory -Force $lf | Out-Null
    foreach ($f in Get-ChildItem (Join-Path $here "mac") -Filter *.sh) {
        [IO.File]::WriteAllText((Join-Path $lf $f.Name), ([IO.File]::ReadAllText($f.FullName) -replace "`r`n", "`n"))
    }
    & scp -q (Join-Path $here "aax-products.json") "${MacHost}:$MacRepo/scripts/aax/aax-products.json"
    foreach ($f in Get-ChildItem $lf -Filter *.sh) {
        & scp -q $f.FullName "${MacHost}:$MacRepo/scripts/aax/mac/$($f.Name)"
        if ($LASTEXITCODE) { throw "could not copy $($f.Name) to the Mac" }
    }
    # monorepo bundle, against what the Mac already has when we have it too
    if ((Mac "git -C $MacRepo cat-file -e $monoSha^{commit} && git -C $MacRepo update-ref refs/aax/mono $monoSha").code -ne 0) {
        $have = (Mac "git -C $MacRepo rev-parse -q --verify HEAD; git -C $MacRepo rev-parse -q --verify refs/aax/mono 2>/dev/null").text -split "\s+" | Where-Object { $_ }
        & git -C $Repo update-ref refs/aax/mono $monoSha
        $basis = @(); foreach ($h in $have) { & git -C $Repo cat-file -e "$h^{commit}" 2>$null; if ($LASTEXITCODE -eq 0) { $basis += "^$h" } }
        & git -C $Repo bundle create (Join-Path $scratch "mono.bundle") refs/aax/mono @basis 2>$null
        if ($LASTEXITCODE) { throw "git bundle (monorepo) failed" }
        & scp -q (Join-Path $scratch "mono.bundle") "${MacHost}:/tmp/rone-mono.bundle"
        $r = Mac "git -C $MacRepo fetch -q --no-recurse-submodules /tmp/rone-mono.bundle +refs/aax/mono:refs/aax/mono && git -C $MacRepo rev-parse refs/aax/mono"
        if ($r.code -ne 0) { throw "the Mac could not take the monorepo bundle: $($r.text)" }
    }
    # the licence chain (Shared/licence, private repo rone-licence since 27.12.2026): build-aax-mac.sh exports it from its own
    # bare cache repo, and the Mac cannot fetch a private repo over SSH - it travels as a bundle too (1.1.2027)
    $le = ((& git -C $Repo ls-tree $monoSha -- "Shared/licence") -split "\s+", 4)
    if ($le[1] -eq 'commit') {
        $lsha = $le[2]; $lsub = Join-Path $Repo "Shared\licence"; $lmac = "~/RONE/_build/aax/_cache/repos/rone-licence.git"
        if (-not (Test-Path (Join-Path $lsub ".git"))) { $lsub = Join-Path $here "..\..\Shared\licence" }   # this script's own checkout
        & git -C $lsub cat-file -e "$lsha^{commit}" 2>$null
        if ($LASTEXITCODE) { throw "Shared/licence $lsha is not on this PC (git submodule update --init Shared/licence)" }
        if ((Mac "[ -d $lmac ] || git init -q --bare $lmac; git -C $lmac cat-file -e $lsha^{commit}").code -ne 0) {
            # a submodule is often cloned shallow, and a bundle of a shallow clone is refused on the other side
            if ((& git -C $lsub rev-parse --is-shallow-repository) -eq "true") { & git -C $lsub fetch -q --unshallow origin }
            & git -C $lsub update-ref refs/aax/rel $lsha
            $bf = Join-Path $scratch "licence.bundle"
            & git -C $lsub bundle create $bf refs/aax/rel 2>$null
            if ($LASTEXITCODE) { throw "git bundle (Shared/licence) failed" }
            & scp -q $bf "${MacHost}:/tmp/rone-licence.bundle"
            $r = Mac "git -C $lmac fetch -q /tmp/rone-licence.bundle +refs/aax/rel:refs/aax/rel && rm -f /tmp/rone-licence.bundle && git -C $lmac cat-file -e $lsha^{commit}"
            if ($r.code -ne 0) { throw "the Mac could not take Shared/licence: $($r.text)" }
        }
    }
    foreach ($p in $rows) {
        $sha = $subs[$p.id]; $sub = Join-Path $Repo $p.folder
        & git -C $sub cat-file -e "$sha^{commit}" 2>$null
        if ($LASTEXITCODE) { & git -C $sub fetch -q origin; & git -C $sub cat-file -e "$sha^{commit}" 2>$null; if ($LASTEXITCODE) { throw "$($p.folder) $sha is not on this PC (git -C `"$sub`" fetch)" } }
        # where the Mac keeps this repo: its checkout, or a bare cache repo for a folder it does not check out
        # the folder in single quotes: "RONE AFTER SPACE" has spaces (a submodule since 6.12); zsh does not split $d
        $qf = "'" + $p.folder + "'"
        $where = (Mac "if [ -e $MacRepo/$qf/.git ]; then echo $MacRepo/$qf; else d=~/RONE/_build/aax/_cache/repos/$qf.git; [ -d `$d ] || git init -q --bare `$d; echo `$d; fi").text.Trim()
        # the Mac has this commit already (an earlier round): just point refs/aax/rel at it - an empty bundle is refused by git
        if ((Mac "git -C '$where' cat-file -e $sha^{commit} && git -C '$where' update-ref refs/aax/rel $sha").code -eq 0) { continue }
        $have = (Mac "git -C '$where' rev-parse -q --verify HEAD 2>/dev/null; git -C '$where' rev-parse -q --verify refs/aax/rel 2>/dev/null").text -split "\s+" | Where-Object { $_ }
        $b = @(); foreach ($h in $have) { & git -C $sub cat-file -e "$h^{commit}" 2>$null; if ($LASTEXITCODE -eq 0) { $b += "^$h" } }
        & git -C $sub update-ref refs/aax/rel $sha
        $bf = Join-Path $scratch "$($p.id).bundle"
        & git -C $sub bundle create $bf refs/aax/rel @b 2>$null
        if ($LASTEXITCODE) { throw "git bundle ($($p.id)) failed" }
        & scp -q $bf "${MacHost}:/tmp/rone-$($p.id).bundle"
        $r = Mac "git -C '$where' fetch -q /tmp/rone-$($p.id).bundle +refs/aax/rel:refs/aax/rel && git -C '$where' cat-file -e $sha^{commit}"
        if ($r.code -ne 0) { throw "the Mac could not take $($p.id): $($r.text)" }
    }
    Say "Mac: building (in the background)"
    $ids = ($rows.id -join " ")
    $macJob = Start-Job -ScriptBlock {
        param($h, $cmd) & ssh -o BatchMode=yes $h $cmd 2>&1 | Out-String
    } -ArgumentList $MacHost, ($macPath + "cd $MacRepo && REF=refs/aax/mono caffeinate -dimsu bash scripts/aax/mac/build-aax-mac.sh $ids 2>&1 | tail -20")
}

# ---- 2. Windows build (no iLok needed) ----
if ($doWin -and $NoBuild) { Say "Windows: no build (-NoBuild) - signing the bundles in _build\aax\unsigned" }
if ($doWin -and -not $NoBuild) {
    Say "Windows: building"
    & (Join-Path $here "build-aax.ps1") -Ref $monoSha -Only $Only
}
# Only what is really built from THIS ref is signed: the last build of the product must be OK and carry the version of the
# released CMakeLists (23.12.2026, RONE Wide: its build failed and the round signed the bundle of the round before).
$winOnly = @()
if ($doWin) {
    $info = @{}; $stamp = "D:\RONE PLUGINS\_build\aax\unsigned\build-info.json"
    if (Test-Path $stamp) { (Get-Content $stamp -Raw | ConvertFrom-Json).products | ForEach-Object { $info[$_.id] = $_ } }
    foreach ($p in $rows) {
        $cm = (& git -C (Join-Path $Repo $p.folder) show "$($subs[$p.id]):CMakeLists.txt" 2>$null) -join "`n"
        $want = if ($cm -match 'project\(\s*\S+\s+VERSION\s+([0-9.]+)') { $Matches[1] } else { "" }
        $i = $info[$p.id]
        $why = if (-not $i) { "never built" }
               elseif ($i.result -ne "OK") { "its last build FAILED: $($i.note)" }
               elseif (-not $want -or $i.version -ne $want) { "built $($i.version), the release is '$want'" }
               elseif ($i.commit -and $i.commit -notlike "vendored*" -and -not $subs[$p.id].StartsWith($i.commit)) { "built from $($i.commit), the release is $($subs[$p.id].Substring(0,7))" }
        if ($why) { Say "Windows: $($p.id) is NOT signed - $why" "Red"; $results += "Windows: $($p.id) NOT SIGNED ($why)" } else { $winOnly += $p.id }
    }
    if (-not $winOnly) { $doWin = $false }
}
if ($macJob) {
    $t = Receive-Job -Job $macJob -Wait -AutoRemoveJob
    Write-Host $t
    if ($t -notmatch "(?m)^\S+\s+\S+\s+\S+\s+OK" -or $t -match "FAILED") { Say "the Mac build did not finish OK - see above" "Red"; $doMac = $false; $results += "Mac: BUILD FAILED" }
}

# ---- 3. sign + upload, the side that has the iLok first ----
function SignWindows {
    Say "Windows: signing + uploading"
    $global:LASTEXITCODE = 0
    & (Join-Path $here "sign-aax.ps1") -Only $winOnly
    if ($LASTEXITCODE) { $script:results += "Windows: SIGNING FAILED for at least one product (table above)" }
    & (Join-Path $here "publish-aax.ps1") -Only $winOnly
    $script:results += "Windows: signed + uploaded $($winOnly -join ', ') (tables above)"
}
function SignMac {
    Say "Mac: signing over SSH (signing keychain)"
    $bundles = ($rows | ForEach-Object { "'" + $_.bundle + "'" }) -join " "
    $r = Mac "cd $MacRepo && RONE_SIGN_KEYCHAIN=1 bash scripts/aax/mac/sign-aax-mac.sh $bundles 2>&1 | tail -12"
    Write-Host $r.text
    if ($r.code -eq 3) { Say "the Mac has no signing keychain yet: run scripts/aax/mac/setup-remote-signing-mac.sh once in Terminal on the Mac" "Red"; $script:results += "Mac: NOT SIGNED (one-time setup missing)"; return }
    if ($r.text -notmatch "Failed/skipped: 0") { Say "Mac signing failed - see above" "Red"; $script:results += "Mac: SIGN FAILED"; return }
    $r = Mac "cd $MacRepo && DRY_RUN=1 bash scripts/aax/mac/publish-aax-mac.sh $($rows.id -join ' ') 2>&1 | tail -8"
    Write-Host $r.text
    $zips = @()
    foreach ($p in $rows) {
        $local = Join-Path $scratch "$($p.id).mac.aaxplugin.zip"; Remove-Item -Force $local -ErrorAction SilentlyContinue
        & scp -q "${MacHost}:RONE/_build/aax/publish-mac/$($p.id).mac.aaxplugin.zip" $local
        if (Test-Path $local) { $zips += $local } else { $script:results += "Mac: $($p.id) NOT ZIPPED" }
    }
    if ($zips) {
        & gh release upload AAX-signed --repo liranidan2000-max/rone-plugins --clobber @zips
        if ($LASTEXITCODE) { $script:results += "Mac: UPLOAD FAILED" } else { $script:results += ("Mac: signed + uploaded " + (($zips | ForEach-Object { Split-Path $_ -Leaf }) -join ", ")) }
    }
}

$onPC = IlokOnPC; $onMac = if ($doMac) { IlokOnMac } else { $false }
Say ("iLok: " + $(if ($onPC) { "on the PC" } elseif ($onMac) { "on the Mac" } else { "not seen anywhere" }))
if (-not $onPC -and -not $onMac) {
    $first = if ($doWin) { "PC" } else { "MAC" }
    if (-not (WaitIlok $first)) { throw "no iLok within $WaitMinutes min - nothing signed" }
    $onPC = ($first -eq "PC"); $onMac = -not $onPC
}
if ($onPC) {
    if ($doWin) { SignWindows }
    if ($doMac) { if (WaitIlok "MAC") { SignMac } else { $results += "Mac: NOT SIGNED (iLok never reached the Mac)" } }
} else {
    if ($doMac) { SignMac }
    if ($doWin) { if (WaitIlok "PC") { SignWindows } else { $results += "Windows: NOT SIGNED (iLok never reached the PC)" } }
}

$bad = @($results | Where-Object { $_ -match "NOT SIGNED|NOT ZIPPED|FAILED" })
if ($bad) { Say "AAX round NOT complete" "Red" } else { Say "AAX round done" "Green" }
$results | ForEach-Object { Write-Host "  $_" }
if ($bad) { exit 1 }
