#pragma once

// ============================================================================
// RoneFramePace - a page draws as often as it was made for, and rests when
// nothing happens.
//
// Measured 22.12.2026 on a 144 Hz monitor (Liran: "should feel light, like
// Serum"): every live display of every RONE page redrew 144 times a second
// (requestAnimationFrame follows the monitor), 2.4 times what it was designed
// for (60) and five times faster than the plug-in sends new values (30). And a
// frame costs even when the page draws nothing in it: Clipper at rest, its graph
// untouched, still took 26 % of a processor core.
//
// This runs before the page's own scripts and stands between them and
// requestAnimationFrame:
//
//   1. The pace. Every n-th frame of the monitor, n the largest whole number that
//      still gives 60 or more a second. 60 / 75 / 100 Hz: every frame, as before.
//      120 -> 60, 144 -> 72, 165 -> 82, 240 -> 60. A whole number, so motion stays
//      even. To the page it is a slower monitor: same order, one time stamp for
//      all the callbacks of a frame. In the frames in between nothing of the page runs.
//
//   2. The rest, only for a page that says so on its <html> element:
//        data-rone-rest="still"  - the picture does not move by itself. Four
//          seconds after the last thing that happened (the mouse, a key, a new
//          value from the plug-in) the page gets four frames a second, and the
//          values the plug-in repeats unchanged come four times a second too.
//        data-rone-rest="slow"   - a living picture (stars, a sun): half the frames.
//      Anything that happens brings the full pace back in the same moment.
//        data-rone-quiet="frame" - messages (names, with spaces) that carry a counter or
//          silence and so differ every time: they do not wake the page. Such a page calls
//          __ronePace.wake() itself when they bring something to draw.
//      A page is marked only after its picture at rest was compared over time
//      (_daw-lab/perf-audit/rest-check.mjs + same-picture.mjs --pace --tail).
//
// Not touched: what the browser animates by itself (CSS), timers, events.
// Plain ES5. Part of RoneUpdatePrompt::addTo.
// ============================================================================

namespace RoneFramePace
{
    inline const char* script()
    {
        return R"RONEPACE(
(function () {
  if (window.__ronePace || location.protocol === 'about:' || !window.requestAnimationFrame) return;
  var raf = window.requestAnimationFrame;
  var LONGEST = 17.2;                 // ms from frame to frame: 60 a second and a little slack
  var REST_AFTER = 4000, REST_STEP = 250;
  var P = window.__ronePace = { frames: 0, period: 0, resting: false };     // read by the tests
  var queue = [], running = null, nextId = 1;
  var asked = false, timer = 0;       // a frame is on its way: from the browser / from a clock
  var kept = 0;                       // the last frame the page got
  var learn = [], odd = 0;            // the monitor's own frame, measured on a few frames in a row; frames that do not fit it
  var want = 0;                       // the time of the frame we want (0: any)
  var lastInput = performance.now();

  function quiet(id) { var r = document.documentElement, q = r && r.getAttribute('data-rone-quiet'); return !!q && (' ' + q + ' ').indexOf(' ' + id + ' ') >= 0; }
  function restKind() { var r = document.documentElement; return (r && r.getAttribute('data-rone-rest')) || ''; }

  // ---- the page's frames ------------------------------------------------------
  function ask() { timer = 0; if (!asked) { asked = true; raf.call(window, onFrame); } }
  function arm() {
    if (asked || timer || !queue.length) return;
    var now = performance.now(), kind = '';
    P.resting = now - lastInput > REST_AFTER && (kind = restKind()) !== '';
    if (P.resting && kind === 'still' && !document.hidden) { timer = setTimeout(function () { timer = 0; run(performance.now()); }, REST_STEP); return; }
    var n = P.period && learn.length > 7 ? Math.max(1, Math.floor(LONGEST / P.period)) : 1;
    if (n < 2 && learn.length > 7) learn = [];                              // every frame is ours: keep measuring, it costs nothing
    if (P.resting) n *= 2;
    want = n < 2 ? 0 : kept + n * P.period;
    // Chromium always keeps the frame right after the last one ready, and hands it out whenever it is asked
    // for: every second frame = take that one empty (onFrame). Further away: ask just before it, nothing runs between.
    var early = n < 3 ? 0 : want - 0.6 * P.period - now;
    if (early > 1) timer = setTimeout(ask, early); else ask();
  }
  function onFrame(t) {
    asked = false;
    if (want) {
      if (t < want - 0.5 * P.period) { asked = true; raf.call(window, onFrame); return; }   // too early: the next one is ours
      var gone = (t - kept) / P.period;                                      // the window went to another monitor: measure again
      odd = Math.abs(gone - Math.round(gone)) > 0.12 ? odd + 1 : 0;
      if (odd > 5) { odd = 0; learn = []; }
    }
    if (learn.length < 8) { learn.push(t); if (learn.length > 7) measure(); }
    run(t);
  }
  function measure() {
    var d = [], i, p, alike, times;
    for (i = 1; i < learn.length; i++) d.push(learn[i] - learn[i - 1]);
    d.sort(function (a, b) { return a - b; });
    p = Math.min(40, Math.max(2, d[2])); alike = d[3] - d[0] < 0.25 * p;     // a late frame counts double: the lower middle
    if (P.period && p > 1.2 * P.period) {                                    // slower than before: a busy computer (2, 3 times
      times = p / P.period;                                                  // the monitor's frame) or another monitor?
      if (!alike || Math.abs(times - Math.round(times)) < 0.12) return;
    }
    if (P.period && p < 0.8 * P.period && !alike) return;
    P.period = p;
  }
  function run(t) {
    if (t < kept) t = kept;                                                  // out of a rest: time never goes back
    kept = t; P.frames++;
    var list = running = queue; queue = [];
    for (var i = 0; i < list.length; i++) {
      var cb = list[i].cb; list[i].cb = null;
      if (cb) try { cb.call(window, t); } catch (e) { fail(e); }
    }
    running = null;
    arm();
  }
  function fail(e) { setTimeout(function () { throw e; }, 0); }
  function drop(list, id) { for (var i = 0; list && i < list.length; i++) if (list[i].id === id) list[i].cb = null; }

  window.requestAnimationFrame = function (cb) {
    if (typeof cb !== 'function') return raf.call(window, cb);               // the browser's own error
    var q = { id: nextId++, cb: cb }; queue.push(q); if (!running) arm(); return q.id;
  };
  window.cancelAnimationFrame = function (id) { drop(queue, id); drop(running, id); };

  // ---- what counts as "something happened" --------------------------------------
  function input() {
    lastInput = performance.now();
    if (P.resting) { P.resting = false; if (timer) { clearTimeout(timer); timer = 0; } arm(); }
  }
  ['pointermove', 'pointerdown', 'pointerup', 'mousemove', 'mousedown', 'wheel', 'keydown', 'keyup', 'touchstart', 'touchmove',
   'dragover', 'drop', 'focus', 'blur', 'resize', 'input', 'change'].forEach(function (n) { window.addEventListener(n, input, { capture: true, passive: true }); });
  document.addEventListener('visibilitychange', input);
  P.wake = input;

  // Values from the plug-in: a new one wakes the page; the same one again and again, while it rests, four times a second.
  function watch(b) {
    var real = b.emitByBackend, seen = {};
    if (typeof real !== 'function') return;
    b.emitByBackend = function (id, data) {
      var s = seen[id] || (seen[id] = { data: null, same: 0, at: 0 }), now = performance.now();
      if (s.data !== data) { s.data = data; s.same = 0; if (!quiet(id)) input(); }
      else if (++s.same > 30 && P.resting && now - s.at < REST_STEP && restKind() === 'still') return;
      s.at = now;
      return real.apply(b, arguments);
    };
  }
  function find() { var j = window.__JUCE__; if (j && j.backend) { watch(j.backend); return true; } }
  if (!find()) document.addEventListener('DOMContentLoaded', find);
})();
)RONEPACE";
    }
}
