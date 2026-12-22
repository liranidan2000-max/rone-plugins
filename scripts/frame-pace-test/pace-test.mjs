// RoneFramePace on made-up monitors: the rate, evenness, order, cancel, errors, rest and wake. node scripts/frame-pace-test/pace-test.mjs (a second)
import fs from 'node:fs';
const src = fs.readFileSync(new URL('../../Shared/RoneFramePace.h', import.meta.url), 'utf8').split('RONEPACE(')[1].split(')RONEPACE')[0];
let bad = 0; const ok = (c, m) => { if (!c) { bad++; console.log('  FAIL', m); } };
function world(hz, rest, how = {}) {   // how.begun: the frame right after the last one stays ready and comes whenever it is asked for (Chromium, measured 22.12.2026); how.busy: every second frame is lost for so many ms
  // a virtual clock: vsyncs at k/hz, timers with 1 ms grain
  const W = { t: 5, timers: [], raf: [], id: 1, attr: rest, listeners: {}, errors: 0 }; let per = 1000 / hz; W.monitor = (h) => { per = 1000 / h; W.served = Math.floor(W.t / per); };
  const window = { addEventListener: (n, f) => (W.listeners[n] = f), requestAnimationFrame: (cb) => { W.raf.push(cb); return W.id++; }, __JUCE__: { backend: { got: [], emitByBackend(id, d) { this.got.push([W.t, id, d]); } } } };
  const g = { window, location: { protocol: 'https:' }, performance: { now: () => W.t }, document: { get hidden() { return !!W.hidden; }, documentElement: { getAttribute: (n) => (n === 'data-rone-quiet' ? W.quiet : W.attr) }, addEventListener: () => {} },
    setTimeout: (f, ms) => { const id = W.id++; W.timers.push({ id, at: W.t + Math.max(ms, 0) + 0.4, f }); return id; }, clearTimeout: (id) => { W.timers = W.timers.filter((x) => x.id !== id); } };
  new Function(...Object.keys(g), src)(...Object.values(g));
  W.window = window; W.nativeFrames = 0;
  W.run = (ms) => { const end = W.t + ms; while (true) { const k = Math.floor(W.t / per + 1e-6), step = W.t < (how.busy ?? 0) ? 2 : 1; const begun = how.begun && k === (W.served ?? -1) + 1 && k % step === 0;
      const at = begun ? k * per : (Math.floor(k / step) + 1) * step * per, vs = !W.raf.length || W.hidden ? Infinity : begun ? W.t + 0.1 : at; W.timers.sort((a, b) => a.at - b.at); const tm = W.timers[0]?.at ?? Infinity; const nx = Math.min(vs, tm);
      if (nx > end) { W.t = end; return; } W.t = nx; if (tm <= vs) { const x = W.timers.shift(); try { x.f(); } catch { W.errors++; } } else { const l = W.raf; W.raf = []; W.nativeFrames++; W.served = Math.round(at / per); for (const cb of l) cb(at); } } };
  return W;
}
for (const how of [{}, { begun: true }, { begun: true, busy: 3000 }]) for (const [hz, want] of [[60, 60], [59.94, 59.94], [75, 75], [100, 100], [120, 60], [144, 72], [165, 82.5], [180, 60], [240, 60], [360, 60]]) {
  const w = world(hz, undefined, how); if (how.busy) w.run(how.busy + 1500); const ts = []; const loop = (t) => { ts.push(t); w.window.requestAnimationFrame(loop); }; w.window.requestAnimationFrame(loop); w.run(1000); ts.length = 0; const n0 = w.nativeFrames; w.run(5000);
  const fps = ts.length / 5, gaps = ts.slice(1).map((t, i) => t - ts[i]), lo = Math.min(...gaps), hi = Math.max(...gaps);
  console.log(Object.keys(how).join('+').padEnd(10), String(hz).padStart(6), 'Hz ->', fps.toFixed(1), 'fps, gaps', lo.toFixed(2), '-', hi.toFixed(2), 'browser frames', ((w.nativeFrames - n0) / 5).toFixed(1)); ok(Math.abs(fps - want) < 1.5, 'rate ' + hz); ok((w.nativeFrames - n0) / 5 < want * 2.05, 'hardly a browser frame for nothing ' + hz); ok(hi - lo < 0.05, 'even ' + hz);
}
{ const w = world(144, 'still'); let n = 0; const loop = () => { n++; w.window.requestAnimationFrame(loop); }; loop(); w.run(3000); let a = n; ok(a > 200, 'awake'); w.run(3000); a = n; w.run(4000); console.log('still at rest', (n - a) / 4, 'fps'); ok((n - a) / 4 <= 4.2, 'rest');
  const nf = w.nativeFrames; w.run(1000); ok(w.nativeFrames === nf, 'no browser frames at rest'); a = n; w.listeners.pointermove(); w.run(20); ok(n - a >= 1, 'wakes within a frame or two'); w.run(1000); ok(n - a > 60, 'full pace after a move');
  w.run(6000); const b = w.window.__JUCE__.backend; b.got.length = 0; for (let i = 0; i < 200; i++) { b.emitByBackend('frame', '{"a":1}'); w.run(33); } const got = b.got.length; console.log('200 equal values at rest ->', got); 
  w.run(5000); b.got.length = 0; a = n; b.emitByBackend('frame', '{"a":2}'); ok(b.got.length === 1, 'a new value always arrives'); w.run(1000); ok(n - a > 60, 'and wakes'); b.got.length = 0; for (let i = 0; i < 20; i++) b.emitByBackend('flash', '{}'); ok(b.got.length === 20, 'short repeats all arrive'); }
{ const w = world(144, 'still'); let n = 0, last = 0, back = 0; const loop = (t) => { n++; if (t < last) back++; last = t ?? 0; w.window.requestAnimationFrame(loop); }; loop(); w.run(8000); w.hidden = true; w.run(1000); let a = n; w.run(5000); ok(n - a === 0, 'a hidden page at rest draws nothing: ' + (n - a)); w.hidden = false; w.listeners.focus(); w.run(1000); ok(n - a > 60, 'and is back when it shows');
  for (let i = 0; i < 40; i++) { w.run(4300 + i * 7); w.listeners.pointermove(); w.run(30); } ok(back === 0, 'time never goes back'); }
{ const w = world(144, 'slow'); let n = 0; const loop = () => { n++; w.window.requestAnimationFrame(loop); }; loop(); w.run(8000); const a = n; w.run(4000); console.log('slow at rest', (n - a) / 4, 'fps'); ok(Math.abs((n - a) / 4 - 36) < 2, 'slow'); }
{ const w = world(144, null); let n = 0; const loop = () => { n++; w.window.requestAnimationFrame(loop); }; loop(); w.run(8000); const a = n; w.run(4000); ok(Math.abs((n - a) / 4 - 72) < 2, 'an unmarked page never rests'); }
{ const w = world(60); const log = []; const R = w.window.requestAnimationFrame, C = w.window.cancelAnimationFrame; let idb; R(() => { log.push('a'); C(idb); }); idb = R(() => log.push('b')); const idc = R(() => log.push('c')); C(idc); R(() => { log.push('d'); throw new Error('x'); }); R((t) => { log.push('e'); R((t2) => { log.push(t2 > t ? 'next' : 'same'); }); }); w.run(100); ok(log.join() === 'a,d,e,next', 'order/cancel/error: ' + log); ok(w.errors === 1, 'the error is reported'); }
{ // a message that differs every time (a counter, silence) does not wake a page that calls it quiet; the page itself and any other message do
  const w = world(144, 'still'); w.quiet = 'frame stats'; let n = 0; const loop = () => { n++; w.window.requestAnimationFrame(loop); }; loop(); const b = w.window.__JUCE__.backend; let c = 0;
  const go = (ms, id) => { for (let t = 0; t < ms; t += 20) { b.emitByBackend(id, '{"count":' + c++ + '}'); w.run(20); } };
  go(8000, 'frame'); let a = n; b.got.length = 0; go(2000, 'frame'); console.log('quiet messages', (n - a) / 2, 'fps,', b.got.length, 'of 100 arrived'); ok((n - a) / 2 < 6, 'quiet messages leave the page at rest'); ok(b.got.length === 100, 'and all of them arrive');
  a = n; w.window.__ronePace.wake(); w.run(1000); ok(n - a > 60, 'the page wakes itself'); w.run(6000); a = n; go(1000, 'other'); ok(n - a > 60, 'another message wakes it'); }
for (const how of [{}, { begun: true }]) for (const [a, b, want] of [[144, 60, 60], [60, 144, 72], [144, 240, 60], [240, 75, 75], [360, 144, 72], [60, 60, 60], [120, 144, 72], [144, 165, 82.5], [165, 100, 100]]) {   // the window is dragged to another monitor
  const w = world(a, undefined, how); let n = 0; const loop = () => { n++; w.window.requestAnimationFrame(loop); }; loop(); w.run(4000); w.monitor(b); w.run(1500); n = 0; w.run(4000); ok(Math.abs(n / 4 - want) < 2, `from ${a} to ${b} Hz: ${n / 4} fps, not ${want}`); }
console.log(bad ? `${bad} FAILED` : 'ALL OK'); process.exit(bad ? 1 : 0);
