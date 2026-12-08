# release-check — "what is missing for this plugin to be out everywhere"

One read-only command over the monorepo, the site, the Center, the manuals, the test bench and the media ledger.
Born 22.11.2026 from the release-machine audit (`docs/mockups/release-machine.html`): RONE Reverb, Hook and
Listen had shipped without RONE Control and nothing noticed.

```
scripts\release-check\release-check.cmd                      all products, all 25 stations
scripts\release-check\release-check.cmd --plugin RoneListen  one product (id or folder)
scripts\release-check\release-check.cmd --plugin RonePanorama --stage build   a plugin in development
scripts\release-check\release-check.cmd --stage site|build|media --json out.json
```

Exit code 1 = something selected is red. The "משחררים" skill (`~/.claude/skills/rone-release/SKILL.md`)
ends only when this is green for the plugin.

## Stations
build: versions.json entry · RONE Control (rack.json + CMake at the SHIPPED pointer) · 2+ factory maps · crash
reporter · lock-screen words ("14-day free trial", like the site - 22.11.2026) · installer + AppId · hands block · CI paths-filter incl. `Shared/RoneControlRack/**` · Center icon +
VersionChecker row · test-bench row · factory presets (ledger).
site: manual PDF · Control chapter in the PDF · 3D unit (units.json + 4 graphics) · product page + buy button ·
Paddle price incl. `_REGULAR` · homepage card + fx.js showcase · living demo · internal lists (sitemap, llms.txt,
account.js, pricing + every list `site-counts.mjs --check` covers) · global: every count on the site.
media (ledger.json): YouTube tutorial (versions.json `video`) · preset video · Shorts · TikTok · launch reel ·
update carousel · studio trial reel · 3D launch film 16:9 + 9:16 (read from its job.json, see below).

## launch-film.mjs (22.11.2026)
The Higgsfield film where the unit builds itself from its parts (MAGI-2 from 6.12.2026 - Liran: Seedance is just expensive; 15 s, 1080p, sound, real render as
image 1), in 16:9 and 9:16, on every release. Generation goes through the Higgsfield MCP connector of Liran's PLUS
account (no API key on a consumer plan), so Claude runs it inside the `rone-release` skill; the script does the rest:
`prepare` (folder `WEBSITE RONE AUDIO\videos\ai-launch-films\<slug>\`, both prompts, job.json) · `record` (writes the
paid job down; refuses PPU's ULTRA workspace and a 3rd try without `--force`) · `finish` (download, size/length/sound
check, `check-<aspect>.jpg` with a frame per shot) · `approve` / `reject` · `status`. Per-unit colour + screen words:
`launch-film.json`. Run it with node directly; the `.cmd` breaks on quoted paths under Git Bash.

Exempt: RONEAnalyzer has no Control by design (`NO_RACK`). Free / subscription-only products need no lifetime price.
An instrument (`"category"` includes `"instrument"`, in versions.json or a dev plugin's dev-channel.json) has no rack
either: rack, maps, hands and the manual's Control chapter are "not relevant" for it (8.12.2026).

A product **sold apart** (versions.json `"sold_apart": true` + `"collection": "<label>"`, 8.12.2026) is never in
ALL ACCESS, a collection or a bundle, and lives on a mini-site of its own at its `store_url`. It is checked against
that site instead of the store template: page = the store_url's file exists in the site tree (amber when it does not
name the product id); price = its own pair `PADDLE_PRICE_<ID>` + `_REGULAR` (the key from the site's
`worker/_lib/editions.js` when it lists the product), red when the store's catalog has a row for it; lists = sitemap +
llms.txt only. products/<slug>.html, the homepage card, fx.js, pricing, account.js, demo/ and the 3D unit and its
launch film (unless units.json has a recipe for it) are "not relevant". Its lock screen must not promise a trial (it
has none), and the entry needs `collection` and must not be `free`.

## ledger.json
What no tool can see (YouTube, Instagram, TikTok, presets). Update the product's row the moment something goes up;
`release-media.mjs` opens the board cards for a new release.

## Nightly
Windows task **RONE Release Check**, 07:40 (`install-nightly.ps1`, `nightly.vbs`): WhatsApp to Liran through
`notify.mjs` = `WEBSITE RONE AUDIO/scripts/remind.mjs` (the same way as his reminders; Telegram does not reach him
since 29.11.2026), ONLY when a station turns red that was not red the run before. A long text goes in parts of at
most 850 characters (the WhatsApp template holds 900). A failed send is tried again the next morning. State in
`%LOCALAPPDATA%\RONE\release-check\` (`last.json`, `last-report.txt`, `last-notify.json` = did the last message go
out, `notify-errors.log`, `aax-cache.json`). `release-week.mjs` (the T+7 report) sends the same way.

## gaps.json (6.12.2026)
Something red ON PURPOSE for a while: `{ id, station, until, why }` (plus `match` for the nightly format contract,
station `format-contract`). Amber with its reason until `until` (Israel date, included), red again the day after.

## The AAX station (6.12.2026)
For every product whose versions.json formats say AAX: did the LIVE installer really carry it? Read from the build
log of the run that made the live version (its 4th number): "AAX packed" or "left out", Windows and Mac. Needs `gh`
signed in; each answer is kept in `aax-cache.json`, so a log is read once. CI turns the run red the same way
(main.yml, Verdict). The fix is always on the iLok machines: `scripts/aax/README.md`.

## Manuals
Read at the monorepo's docs/manuals POINTER (what the installers ship), not at the local clone's commit.
`--mono <checkout>` runs this script against another checkout (e.g. from a worktree).

## release-board.mjs (22.11.2026)
The same check drawn as one Hebrew page for Liran: a dot per station (green done, red missing - Claude completes it,
amber waits for him, grey not relevant). `node scripts/release-check/release-board.mjs [--plugin <Id>] [--out file.html]`.
Every release publishes it as an Artifact at the start and at the end (skill rone-release).
