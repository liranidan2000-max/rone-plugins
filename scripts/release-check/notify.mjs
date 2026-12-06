// notify.mjs - the release machine's messages to Liran go to WhatsApp, the same way as his reminders
// (WEBSITE RONE AUDIO/scripts/remind.mjs -> the roneaudio.com server, which sends them; WhatsApp first, the
// console's phone push if WhatsApp fails). Liran 29.11.2026: Telegram does not reach him any more; the 6.12.2026
// business audit (P3) moved the release check and the T+7 week report here.
//
//   import { sendWhatsApp } from './notify.mjs';
//   const r = sendWhatsApp(text);   // { ok, sent, errors }
//
// A message the business starts is the approved template, one variable of at most 900 characters with the new lines
// folded into " · " (worker/_lib/whatsapp.js). So a long text goes out in parts of at most 850 characters, cut at
// line ends, each "(1/3)" and so on, at most 4 parts; what is left after that is replaced by a pointer to the full
// report. The admin token is read by remind.mjs from rone-secrets and never passes through here.

import { spawnSync } from 'node:child_process';
import path from 'node:path';

const SITE = 'D:/RONE PLUGINS/WEBSITE RONE AUDIO';
export const REMIND = path.join(SITE, 'scripts', 'remind.mjs');
const PART = 850;
const MAX_PARTS = 4;

/** Cut a text into WhatsApp-sized parts at line ends (a single over-long line is cut hard). */
export function splitForWhatsApp(text, { part = PART, maxParts = MAX_PARTS, tail = 'הפירוט המלא במחשב.' } = {}) {
  const lines = String(text || '').split('\n').map((l) => l.trimEnd()).filter((l, i, a) => l || (i > 0 && a[i - 1]));
  const room = part - 8;   // "(1/4) " in front
  const parts = [];
  let cur = '';
  for (let line of lines) {
    while (line.length > room) {   // a line longer than a whole part
      if (cur) { parts.push(cur); cur = ''; }
      parts.push(line.slice(0, room));
      line = line.slice(room);
    }
    const next = cur ? `${cur}\n${line}` : line;
    if (next.length > room) { parts.push(cur); cur = line; } else cur = next;
  }
  if (cur.trim()) parts.push(cur);
  if (parts.length > maxParts) {
    parts.length = maxParts;
    const last = parts[maxParts - 1];
    parts[maxParts - 1] = `${last.slice(0, room - tail.length - 4)}\n... ${tail}`;
  }
  return parts.length > 1 ? parts.map((p, i) => `(${i + 1}/${parts.length}) ${p}`) : parts;
}

/** Send through remind.mjs ("add", due now): returns { ok, sent, errors }. Never throws. */
export function sendWhatsApp(text, { node = process.execPath, remind = REMIND } = {}) {
  const parts = splitForWhatsApp(text);
  const errors = [];
  let sent = 0;
  parts.forEach((p, i) => {
    // due now; a tenth of a minute apart so the server's minute cron sends them in order
    const r = spawnSync(node, [remind, 'add', '--in', String(i / 10), '--text', p], { encoding: 'utf8', timeout: 90_000, windowsHide: true });
    if (r.status === 0) sent++;
    else errors.push(`part ${i + 1}: ${(r.stderr || r.stdout || r.error?.message || `exit ${r.status}`).trim().slice(0, 200)}`);
  });
  return { ok: sent === parts.length && sent > 0, sent, errors };
}
