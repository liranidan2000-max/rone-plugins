// The shared browser (Shared/RoneWebViewPool.h) with different RONE plug-ins in one process: every window must get its page.
//   node run_pool.mjs --host <PoolEditorHost.exe> --hidden <HiddenDesktopRun.exe> --out <folder> --a <x.vst3> --b <y.vst3> --c <z.vst3> [--only many,kill] [--pictures]
import fs from 'node:fs'; import path from 'node:path'; import { spawn } from 'node:child_process';
const A = process.argv.slice(2); const opt = (n, d) => { const i = A.indexOf(n); return i >= 0 ? A[i + 1] : d; };
const out = path.resolve(opt('--out')); const P = `plugin A ${opt('--a')}\nplugin B ${opt('--b')}\nplugin C ${opt('--c')}\n`;
// each: the script, its environment, and what the report must say (n = PAINTED lines; browsers = the COUNT lines, in order)
const S = {
  many: { s: 'open A1 B1 C1\nwait 1500\nsnap many\ncount\nclose A1 B1 C1\nwait 300\ncount\nopen C1 A1 B1\nsnap again\ncount', n: 6, browsers: [1, 1, 1] },
  swap: { s: 'open A1\nbuild B1\nclose A1\nwait 400\nshow B1\nwait 2500\nbuild C1\nclose B1\nwait 400\nshow C1\nbuild A1\nclose C1\nwait 400\nshow A1', n: 4 },          // the host makes the next window, closes the last one, and only then shows it: nobody may be left with a dying browser
  hidden: { s: 'build B1\nopen A1\nbuild C1\nclose A1\nwait 900\nshow C1 B1', n: 3 },          // a window made and not shown holds no browser for the others
  third: { s: 'open A1\nbuild B1\nclose A1\nwait 300\nopen C1\nshow B1\nclose C1\nbuild A1\nclose B1\nwait 1000\nopen C1\nshow A1', n: 5 },          // only a window nobody has seen holds the browser when the next one comes
  same: { s: 'open A1 A2 A3\nwait 1200\ncount\nclose A2\nopen B1\nclose A1 A3 B1\nwait 200\nopen A2 B1', n: 6, browsers: [1] },
  quick: { s: 'open A1\nwait 2500\nclose A1\nwait 150\nopen A1\nclose A1\nopen B1\nclose B1\nwait 50\nopen A1\nclose A1\nwait 1000\nopen C1\ncount', n: 5, browsers: [1] },
  early: { s: 'open A1\nclose A1\nwait 100\nopen A1\nclose A1\nopen B1\nclose B1\nopen C1', n: 4 },          // closed before the keeper is up
  expire: { env: { RONE_WEBVIEW_KEEP_MS: '3000' }, s: 'open A1\nwait 2000\nclose A1\nwait 5600\nopen A1\nwait 1500\nclose A1\nwait 6500\nopen B1\nwait 1500\nclose B1\nwait 45000\ncount', n: 3, browsers: [0] },
  owner: { s: 'open A1\nwait 2500\nopen B1\ndrop A1\nwait 4500\nclose B1\nwait 1500\ncount\nopen B1\ncount', n: 3, browsers: [1, 1] },          // the plug-in that held the browser goes away
  kill: { s: 'open A1 B1\nwait 2500\nkillbrowser\nwait 2600\nclose A1 B1\nwait 300\nopen A1 B1\nwait 500\nsnap kill', n: 4 },
  killclosed: { s: 'open A1\nwait 2500\nclose A1\nkillbrowser\nwait 200\nopen A1\nwait 2500\nclose A1\nopen B1', n: 3 },
  zoom: { s: 'open A1 B1\nwait 1500\nsnap before\nctrlwheel A1 3\nwait 700\nsnap after\nclose A1 B1\nwait 500\nopen A1 B1\nwait 1200\nsnap again', n: 4, same: true },          // ctrl + wheel in one window: no window changes its size, now or at the next opening
  gone: { s: 'open A1\nwait 260\ndrop A1\nwait 20\nopen B1\nwait 300\ndrop B1\nunload', n: 2 },                    // the DLL's last instance goes while the keeper is being made
  old: { env: { RONE_WEBVIEW_POOL: '0' }, s: 'open A1 B1 C1\nwait 1200\ncount', n: 3, browsers: [3] },
};
// --own <n>: so many of the three keep a browser of their own on purpose (Sidechain, Hook: PluginEditor asks for ownFolder)
const own = +opt('--own', '0'); if (own) for (const c of Object.values(S)) delete c.browsers;
const only = opt('--only')?.split(',') ?? [...Object.keys(S), 'two'];
const run = (name, c, root) => new Promise((done) => {
  const dir = path.join(out, name); fs.mkdirSync(dir, { recursive: true }); fs.mkdirSync(root + '/rack', { recursive: true }); const txt = path.join(dir, 'script.txt'), log = path.join(dir, 'log.txt'); fs.writeFileSync(txt, P + c.s); fs.rmSync(log, { force: true });
  const env = { ...process.env, ...c.env, RONE_WEBVIEW_TEST_ROOT: root, RONE_CONTROL_DATA_DIR: root + '/rack' };
  const h = spawn(path.resolve(opt('--hidden')), ['110', path.resolve(opt('--host')), txt, dir], { windowsHide: true, env, stdio: ['ignore', fs.openSync(log, 'w'), 'inherit'] });
  h.on('exit', (code) => {
    const t = fs.readFileSync(log, 'utf8').split(/\r?\n/), painted = t.filter((l) => l.startsWith('PAINTED')).map((l) => +l.split(' ')[2]), white = t.filter((l) => /^WHITE|FLAT|^FAIL/.test(l)), count = t.filter((l) => l.startsWith('COUNT'));
    const br = count.map((l) => +l.split(' ')[2]), ok = code === 0 && t.includes('END') && painted.length === c.n && !white.length && (!c.browsers || String(br) === String(c.browsers));
    console.log((ok ? 'OK  ' : 'FAIL'), name.padEnd(11), 'exit', code, '| painted ms', painted.join('/'), white.length ? '| ' + white.join(' ') : '', count.length ? '| ' + count.map((l) => l.slice(6)).join(' ; ') : ''); done(ok); });
});
const stamp = Date.now(); const jobs = [];
for (const n of only.filter((n) => S[n])) jobs.push(() => run(n, S[n], path.join(out, `root-${n}-${stamp}`)));
if (only.includes('two')) jobs.push(async () => { const r = path.join(out, `root-two-${stamp}`), c = { ...S.many }; const [a, b] = await Promise.all([run('two-1', c, r), run('two-2', c, r)]); return a && b; });
let bad = 0; const par = +opt('--par', '3'); await Promise.all(Array.from({ length: par }, async () => { while (jobs.length) if (!(await jobs.shift()())) bad++; }));
console.log(bad ? `${bad} FAILED` : 'ALL OK'); process.exit(bad ? 1 : 0);
