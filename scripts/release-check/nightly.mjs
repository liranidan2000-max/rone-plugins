#!/usr/bin/env node
// What the Windows task "RONE Release Check" runs every morning (nightly.vbs), 31.12.2026.
//
// Until then it read versions.json from the shared working folder. That folder sat 115 commits behind GitHub, so the check
// looked at 23 products out of 25 and at old versions of most of them, and ended well every morning. Now:
//   1. LIVE = its own small clone of this public repo, brought to GitHub's main before every run. Nobody works in it.
//   2. A plugin commit customers have that is not on this PC yet is fetched into the plugin's own clone (fetch only,
//      no working copy is touched).
//   3. The site's pages come from the folder that IS the live site (live_site.mjs of the brain holds every file against
//      roneaudio.com), never from the shared site folder: on 31.12 that one was 91 commits away and Tonic had "no page".
//   4. release-check.mjs runs FROM the clone (its own ledger and gaps), with the plugins' clones from the shared folder.
//   5. What it saw is held against the live versions.json, and nightly-run.json is left behind: the task watch
//      (WEBSITE RONE AUDIO/scripts/task-watch/guards.mjs) reads it and tells Liran when a morning was blind.
//
//   node nightly.mjs                 the morning run
//   node nightly.mjs --baseline      save tonight's reds as known, send nothing
//   node nightly.mjs --state DIR     a try-out that leaves the real state and WhatsApp alone (use with --baseline)
//   node nightly.mjs --live DIR --no-refresh   read a clone as it is (tests)
//   node nightly.mjs --site DIR      read the site's pages from this folder (tests)
//
// Exit 0 = the check looked at everything (red stations or not). 1 = it did not, nightly-run.json says why.

import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import os from 'node:os';

const argv = process.argv.slice(2);
const val = (k, d) => { const i = argv.indexOf(k); return i >= 0 ? argv[i + 1] : d; };
const has = (k) => argv.includes(k);
const URL_REPO = 'https://github.com/liranidan2000-max/rone-plugins.git';
const URL_LIVE = 'https://raw.githubusercontent.com/liranidan2000-max/rone-plugins/main/versions.json';
const LIVE = path.resolve(val('--live', 'D:/rb/release-check-live'));
const SUBS = path.resolve(val('--subs', path.join(import.meta.dirname, '..', '..')));
const STATE = path.resolve(val('--state', path.join(process.env.LOCALAPPDATA || os.tmpdir(), 'RONE', 'release-check')));
const LIVE_SITE = path.resolve(val('--live-site', 'D:/RONE PLUGINS/rone-brain/tools/live_site.mjs'));
const startedAt = new Date().toISOString();

const git = (cwd, args, timeout = 120_000) => {
  const r = spawnSync('git', args, { cwd, encoding: 'utf8', timeout, windowsHide: true, maxBuffer: 64 << 20, env: { ...process.env, GIT_TERMINAL_PROMPT: '0' } });
  return { ok: r.status === 0, out: (r.stdout || '').trim(), err: (r.stderr || r.error?.message || '').trim().slice(0, 300) };
};

/** The clone at GitHub's main. Only ever touches a folder that IS a clone of this repo; anything else there is left alone. */
function refresh() {
  if (!fs.existsSync(path.join(LIVE, '.git'))) {
    if (fs.existsSync(LIVE) && fs.readdirSync(LIVE).length) return `${LIVE} is not a clone of ours`;
    fs.mkdirSync(path.dirname(LIVE), { recursive: true });
    const c = git(path.dirname(LIVE), ['clone', '-q', '--depth', '1', URL_REPO, LIVE]);
    return c.ok ? '' : `clone: ${c.err}`;
  }
  if (git(LIVE, ['remote', 'get-url', 'origin']).out !== URL_REPO) return `${LIVE} is a clone of something else`;
  const f = git(LIVE, ['fetch', '-q', '--depth', '1', 'origin', 'main']);
  if (!f.ok) return `fetch: ${f.err}`;
  const r = git(LIVE, ['reset', '-q', '--hard', 'FETCH_HEAD']);
  return r.ok ? '' : `reset: ${r.err}`;
}

/** Every commit the live list points at must be on this PC, or its stations read "unknown". Fetch only. */
function fetchPointers() {
  const failed = [];
  for (const l of git(LIVE, ['ls-tree', '-r', 'HEAD']).out.split('\n')) {
    const m = l.match(/^160000 commit ([0-9a-f]+)\t(.+)$/);
    if (!m) continue;
    const dir = path.join(SUBS, m[2]);
    if (!fs.existsSync(path.join(dir, '.git'))) continue;   // a private helper repo that is not cloned here
    if (git(dir, ['cat-file', '-e', `${m[1]}^{commit}`]).ok) continue;
    git(dir, ['fetch', '-q', 'origin']);
    if (!git(dir, ['cat-file', '-e', `${m[1]}^{commit}`]).ok) failed.push(m[2]);
  }
  return failed;
}

/** The folder that is the live site now. '' = it could not be made, and then the site's stations would be a guess. */
function liveSite() {
  const r = spawnSync(process.execPath, [LIVE_SITE, '--json'], { encoding: 'utf8', timeout: 5 * 60_000, windowsHide: true, maxBuffer: 16 << 20 });
  try { return JSON.parse(r.stdout); } catch { return { state: 'blind', why: String(r.stderr || r.error?.message || 'no answer').trim().slice(0, 200) }; }
}

async function liveList() {
  for (let i = 0; i < 2; i++) {
    try {
      const r = await fetch(URL_LIVE, { signal: AbortSignal.timeout(20_000), cache: 'no-store' });
      if (r.ok) return (await r.json()).plugins.map((p) => ({ id: p.id, name: p.name || p.id }));
    } catch { /* once more */ }
  }
  return null;
}

const run = { startedAt, at: null, ok: false, crash: '', stale: '', products: 0, expected: null, missing: [], notFetched: [], site: null, reds: 0 };
const leave = () => {
  run.at = new Date().toISOString();
  fs.mkdirSync(STATE, { recursive: true });
  const f = path.join(STATE, 'nightly-run.json');
  fs.writeFileSync(`${f}.tmp`, JSON.stringify(run, null, 1));
  fs.renameSync(`${f}.tmp`, f);
};

try {
  if (!has('--no-refresh')) { run.stale = refresh(); run.notFetched = fetchPointers(); }
  const web = val('--site') ? { dir: val('--site'), state: 'given' } : liveSite();
  run.site = { state: web.state, branch: web.branch || '', differs: web.differs?.length || 0, why: web.why || '' };
  const json = path.join(os.tmpdir(), `rone-release-check-${process.pid}.json`);
  const args = [path.join(LIVE, 'scripts', 'release-check', 'release-check.mjs'), '--subs', SUBS, ...(web.dir && web.state !== 'blind' ? ['--site', web.dir] : []), '--state', STATE, '--json', json, '--quiet', has('--baseline') ? '--baseline' : '--nightly'];
  // blind: the products are still counted, the message says that the site was not seen
  const r = spawnSync(process.execPath, args, { cwd: LIVE, encoding: 'utf8', timeout: 12 * 60_000, windowsHide: true, maxBuffer: 64 << 20 });
  // 1 = something is red, which is what it is for. Only 0 and 1 mean that it ran to its end.
  if (r.status !== 0 && r.status !== 1) run.crash = String(r.stderr || r.error?.message || `exit ${r.status}`).trim().slice(0, 400);
  let report = null;
  try { report = JSON.parse(fs.readFileSync(json, 'utf8')); fs.rmSync(json, { force: true }); } catch { run.crash ||= 'no report was written'; }
  const saw = new Set((report?.products || []).map((p) => p.id));
  run.products = saw.size;
  run.reds = (report?.products || []).reduce((n, p) => n + Object.values(p.stations).filter((s) => s.s === 'missing').length, 0);
  const live = await liveList();
  if (live) { run.expected = live.length; run.missing = live.filter((p) => !saw.has(p.id)).map((p) => p.name); }
  run.ok = !run.crash && !run.stale && web.state !== 'blind' && saw.size > 0 && !!live && !run.missing.length;
} catch (e) { run.crash = String(e.stack || e.message).slice(0, 400); }
leave();
if (!has('--quiet')) console.log(JSON.stringify(run, null, 1));
process.exitCode = run.ok ? 0 : 1;
