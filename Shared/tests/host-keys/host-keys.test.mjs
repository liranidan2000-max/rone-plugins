// Shared/RoneHostKeys.h, the page half: which key the page keeps and which goes on to the DAW.
// Real keys and clicks over the debug port in a headless Edge. No packages:  node host-keys.test.mjs
import { readFileSync, writeFileSync, mkdtempSync, rmSync } from 'node:fs';
import { spawn } from 'node:child_process';
import { join, dirname } from 'node:path';
import { tmpdir } from 'node:os';
import { fileURLToPath, pathToFileURL } from 'node:url';

const here = dirname(fileURLToPath(import.meta.url));
const script = readFileSync(join(here, '../../RoneHostKeys.h'), 'utf8').match(/R"RONEKEYS\(([\s\S]*?)\)RONEKEYS"/)[1];
const edge = process.env.EDGE || 'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe';
const dir = mkdtempSync(join(tmpdir(), 'rone-host-keys-'));
writeFileSync(join(dir, 'page.html'), `<!doctype html><script>
window.sent = []; window.__JUCE__ = { backend: { emitEvent: (n, p) => sent.push(p) } };</script><script>${script}</script>
<style>*{margin:0} body>*{position:absolute;left:10px;width:120px;height:30px}</style>
<button id=btn style="top:10px">B</button><div id=knob tabindex=0 role=slider style="top:50px">K</div>
<div id=key tabindex=0 role=button style="top:90px">key</div><input id=txt style="top:130px">
<input id=rng type=range style="top:170px"><div id=plain style="top:210px">plain</div><button id=stopper style="top:250px">S</button><input id=ro readonly value=140 style="top:290px">
<script>
window.hits = []; const $ = (i) => document.getElementById(i);
for (const b of ['btn', 'stopper']) $(b).onclick = () => hits.push(b);
$('knob').addEventListener('keydown', e => { if (e.key.startsWith('Arrow')) { hits.push('knob'); e.preventDefault(); } });
$('key').addEventListener('keydown', e => { if (e.key === ' ' || e.key === 'Enter') { e.preventDefault(); hits.push('key'); } });
$('stopper').addEventListener('keydown', e => { if (e.key === 'q') { hits.push('q'); e.stopPropagation(); } });
window.addEventListener('keydown', e => { if (e.ctrlKey && e.key === 'z') { hits.push('undo'); e.preventDefault(); } });
window.ownSpace = false;
document.addEventListener('keydown', e => { if (e.key === 'm' && !e.ctrlKey) { hits.push('mono'); e.preventDefault(); } });
document.addEventListener('keydown', e => { if (ownSpace && e.code === 'Space') { hits.push('play'); e.preventDefault(); } });
</script>`);

const port = 9700 + Math.floor(Math.random() * 200);
const proc = spawn(edge, ['--headless=new', `--remote-debugging-port=${port}`, `--user-data-dir=${join(dir, 'p')}`, '--no-first-run',
  pathToFileURL(join(dir, 'page.html')).href], { stdio: 'ignore' });
process.on('exit', () => proc.kill());
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
let target; for (let i = 0; i < 80 && !target; i++) { await sleep(150);
  target = await fetch(`http://127.0.0.1:${port}/json/list`).then((r) => r.json()).then((l) => l.find((t) => t.url.startsWith('file:'))).catch(() => null); }
const ws = new WebSocket(target.webSocketDebuggerUrl); await new Promise((r) => (ws.onopen = r));
let id = 0; const waits = new Map(); ws.onmessage = (m) => { const d = JSON.parse(m.data); if (waits.has(d.id)) { waits.get(d.id)(d.result); waits.delete(d.id); } };
const cmd = (method, params = {}) => new Promise((r) => { waits.set(++id, r); ws.send(JSON.stringify({ id, method, params })); });
const ev = async (e) => (await cmd('Runtime.evaluate', { expression: e, returnByValue: true })).result.value;

for (let i = 0; i < 60 && !(await ev('document.readyState === "complete" && window.ownSpace === false')); i++) await sleep(100);

const VK = { Space: [' ', 32], Enter: ['Enter', 13], NumpadEnter: ['Enter', 13], ArrowUp: ['ArrowUp', 38], Home: ['Home', 36], Escape: ['Escape', 27],
  Tab: ['Tab', 9], KeyA: ['a', 65], KeyQ: ['q', 81], KeyZ: ['z', 90], KeyS: ['s', 83], KeyM: ['m', 77], KeyV: ['v', 86], Numpad0: ['0', 96], Delete: ['Delete', 46],
  Backspace: ['Backspace', 8], F5: ['F5', 116], ControlLeft: ['Control', 17] };
const press = async (code, modifiers = 0, up = true) => { const [key, vk] = VK[code];
  await cmd('Input.dispatchKeyEvent', { type: 'rawKeyDown', code, key, windowsVirtualKeyCode: vk, modifiers, location: code.startsWith('Numpad') ? 3 : 0 });
  if (key.length === 1 && !modifiers) await cmd('Input.dispatchKeyEvent', { type: 'char', text: key, key, code, modifiers });
  if (up) await cmd('Input.dispatchKeyEvent', { type: 'keyUp', code, key, windowsVirtualKeyCode: vk, modifiers }); };
const click = async (el) => { const [x, y] = await ev(`(r => [r.x + r.width / 2, r.y + r.height / 2])(document.getElementById('${el}').getBoundingClientRect())`);
  for (const type of ['mousePressed', 'mouseReleased']) await cmd('Input.dispatchMouseEvent', { type, x, y, button: 'left', clickCount: 1 }); };

let bad = 0;
const check = async (name, sent, hits) => {
  const s = (await ev('sent')).map((k) => `${k.vk}${k.far ? 'far' : ''}${k.down ? '+' : '-'}`).join(' '), h = (await ev('hits')).join(' ');
  const ok = s === sent && h === hits; if (!ok) bad++;
  console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : `\n       to the DAW: "${s}" wanted "${sent}"\n       in the page: "${h}" wanted "${hits}"`}`);
  await ev('sent.length = 0; hits.length = 0; 1'); };

await click('plain');  await press('Space');               await check('space over an empty spot goes to the DAW', '32+ 32-', '');
await click('knob');   await press('Space');               await check('space after a knob goes to the DAW', '32+ 32-', '');
                       await press('ArrowUp');             await check('an arrow on that knob stays with the knob', '', 'knob');
                       await press('Home');                await check('Home goes to the DAW, as a far key', '36far+ 36far-', '');
                       await press('Numpad0');             await check('the number pad goes to the DAW', '96+ 96-', '');
                       await press('NumpadEnter');         await check('Enter of the number pad is a far key', '13far+ 13far-', '');
                       await press('KeyA');                await check('a letter goes to the DAW', '65+ 65-', '');
                       await press('KeyS', 2);             await check('Ctrl+S goes to the DAW', '83+ 83-', '');
                       await press('F5');                  await check('F5 goes to the DAW and the page is not loaded again', '116+ 116-', '');
                       await press('KeyZ', 2);             await check("Ctrl+Z stays with a page that has an undo (a listener on window)", '', 'undo');
await click('btn');    await ev('hits.length = 0; 1');
                       await press('Space');               await check('space does not press a clicked button again', '32+ 32-', '');
                       await press('Enter');               await check('nor does Enter', '13+ 13-', '');
await click('key');    await press('Space');               await check('nor a clicked key of ours', '32+ 32-', '');
await click('stopper');await ev('hits.length = 0; 1');
                       await press('KeyQ');                await check('a key the page stopped stays in the page', '', 'q');
                       await press('KeyA');                await check('and the next one goes out once', '65+ 65-', '');
await ev('ownSpace = true'); await click('btn'); await ev('hits.length = 0; 1');
                       await press('Space');               await check('a page with its own space keeps it', '', 'play');
await ev('ownSpace = false');
await click('plain');  for (const k of ['Escape', 'Delete', 'Backspace', 'ControlLeft']) await press(k);
                       await press('KeyV', 2); await press('KeyA', 1);
                                                           await check('Esc, Delete, Backspace, Ctrl alone, Ctrl+V, Alt+A stay', '', '');
await click('rng');    await press('Home');                await check('Home on a slider stays', '', '');
                       await press('Space');               await check('space on a slider goes to the DAW', '32+ 32-', '');
await click('plain');  await press('KeyM');                await check("a letter of the page's own (M = mono) does not reach the DAW as well", '', 'mono');
                       await press('KeyM', 2);             await check('and with Ctrl it is the DAW\'s', '77+ 77-', '');
                       await press('KeyS', 2); const c = await ev('sent[0].ctrl === true && sent[0].shift === false'); if (!c) bad++; console.log(c ? 'ok   Ctrl is told along with the key' : 'FAIL Ctrl is not told along'); await ev('sent.length = 0; 1');
await click('ro');     await press('Space');               await check('a field that only shows a number keeps nothing', '32+ 32-', '');
await click('txt');    await press('Space'); await press('KeyA'); await press('Enter');
                                                           await check('a text field keeps everything', '', '');
console.log(await ev('document.getElementById("txt").value') === ' a' ? 'ok   and the text is there' : (bad++, 'FAIL the text is missing'));
await ev('document.getElementById("txt").blur()');
await click('plain');  await press('Tab'); await press('Space'); await check('a button reached with Tab still answers to space', '', 'stopper');
await click('plain');  await press('Space', 0, false); await press('Space', 0, false); await ev('window.dispatchEvent(new Event("blur")); 1');
                                                           await check('the keyboard leaves with a key down: the DAW gets the release', '32+ 32+ 32-', '');
ws.close(); proc.kill(); await sleep(500); try { rmSync(dir, { recursive: true, force: true }); } catch {}
console.log(bad ? `${bad} FAILED` : 'PASS'); process.exit(bad ? 1 : 0);
